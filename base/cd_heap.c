/* TODO: Currently memory can drift to other threads contexts, good enough for
 * now but fix it, otherwise in a producer/consumer type alloc/free it's
 * horrible. */
#define CD_HEAP_ALIGNMENT ((usize)16)
#define CD_HEAP_CHUNK_SIZE                                                     \
    ((usize)CD_KIBIBYTES(256)) /* 256 KB, chunks are aligned to this */
#define CD_HEAP_SMALL_MAX                                                      \
    ((usize)CD_KIBIBYTES(64)) /* above this: direct mapping */
#define CD_HEAP_MAX_ALLOC                                                      \
    (((usize) - 1) / 4) /* keeps size computations from overflowing */
#define CD_HEAP_CLASS_LARGE ((usize) - 1)

/* Size classes: 16..128 in steps of 16 (8 classes),
 * then 8 steps per power of two up to CD_HEAP_SMALL_MAX (8 doublings * 8 = 64
 * classes). 72 in total */
#define CD_HEAP_LINEAR_MAX ((usize)128)
#define CD_HEAP_LINEAR_CLASSES ((usize)8)
#define CD_HEAP_LINEAR_BITS ((usize)7) /* math.log2(CD_HEAP_LINEAR_MAX) */
#define CD_HEAP_STEP_BITS ((usize)3)   /* math.log2(steps per power of two) */
#define CD_HEAP_STEPS ((usize)1 << CD_HEAP_STEP_BITS)

typedef struct cd_heap_chunk_s {
    usize size_class;  /* CD_HEAP_CLASS_LARGE for direct mappings */
    usize usable_size; /* small: block size, large: bytes available to the
                          caller */
    usize map_size;    /* bytes mapped, needed to unmap large allocations */
} cd_heap_chunk_t;

#define CD_HEAP_HEADER_SIZE                                                    \
    (CD_ALIGN_UP(sizeof(cd_heap_chunk_t), CD_HEAP_ALIGNMENT))

struct cd_heap_free_s {
    struct cd_heap_free_s* next;
};

/* Maps size bytes (multiple of the page size) aligned to CD_HEAP_CHUNK_SIZE. */
static void* cd_heap_map_aligned(usize size) {
    usize total = size + CD_HEAP_CHUNK_SIZE;
    u8* base = (u8*)cd_platform_map_memory(total);
    u8* chunk;
    usize head;
    usize tail;

    if (!base)
        return 0;

    chunk = (u8*)CD_ALIGN_UP(base, CD_HEAP_CHUNK_SIZE);
    head = (usize)(chunk - base);
    tail = total - head - size;

    if (head)
        cd_platform_unmap_memory(base, head);
    if (tail)
        cd_platform_unmap_memory(chunk + size, tail);
    return chunk;
}

/* Index of the highest set bit, v != 0. */
static usize cd_heap_fls(usize v) {
    return (usize)(63 - cd_bithacks_count_leading_zeros_u64(v));
}

/* 1 <= size <= CD_HEAP_SMALL_MAX */
static usize cd_heap_class_from_size(usize size) {
    usize s1;
    usize k;

    if (size <= CD_HEAP_LINEAR_MAX)
        return (size + CD_HEAP_ALIGNMENT - 1) / CD_HEAP_ALIGNMENT - 1;

    s1 = size - 1;
    k = cd_heap_fls(s1);
    return CD_HEAP_LINEAR_CLASSES + (k - CD_HEAP_LINEAR_BITS) * CD_HEAP_STEPS +
           ((s1 >> (k - CD_HEAP_STEP_BITS)) & (CD_HEAP_STEPS - 1));
}

static usize cd_heap_class_size(usize cls) {
    usize k;
    usize sub;

    if (cls < CD_HEAP_LINEAR_CLASSES)
        return (cls + 1) * CD_HEAP_ALIGNMENT;

    k = CD_HEAP_LINEAR_BITS + (cls - CD_HEAP_LINEAR_CLASSES) / CD_HEAP_STEPS;
    sub = (cls - CD_HEAP_LINEAR_CLASSES) % CD_HEAP_STEPS;
    return ((usize)1 << k) + (sub + 1) * ((usize)1 << (k - CD_HEAP_STEP_BITS));
}

static b8 cd_heap_new_chunk(cd_heap_t* heap, usize cls, usize block_size) {
    cd_heap_chunk_t* chunk =
        (cd_heap_chunk_t*)cd_heap_map_aligned(CD_HEAP_CHUNK_SIZE);
    if (!chunk)
        return CD_FALSE;

    chunk->size_class = cls;
    chunk->usable_size = block_size;
    chunk->map_size = CD_HEAP_CHUNK_SIZE;

    /* whatever is left of the previous chunk (< block_size) is abandoned */
    heap->bump[cls] = (u8*)chunk + CD_HEAP_HEADER_SIZE;
    heap->end[cls] = (u8*)chunk + CD_HEAP_CHUNK_SIZE;
    return CD_TRUE;
}

static void* cd_heap_alloc_large(usize size) {
    usize page_size = g_platform_info.page_size;
    usize map_size;
    cd_heap_chunk_t* chunk;

    if (page_size == 0)
        return NULL; /* g_platform_info not initialized */

    map_size = CD_ALIGN_UP(size + CD_HEAP_HEADER_SIZE, page_size);
    chunk = (cd_heap_chunk_t*)cd_heap_map_aligned(map_size);
    if (!chunk)
        return NULL;

    chunk->size_class = CD_HEAP_CLASS_LARGE;
    chunk->usable_size = map_size - CD_HEAP_HEADER_SIZE;
    chunk->map_size = map_size;
    return (u8*)chunk + CD_HEAP_HEADER_SIZE;
}

static cd_heap_chunk_t* cd_heap_chunk_of(void* ptr) {
    return (cd_heap_chunk_t*)CD_ALIGN_DOWN(ptr, CD_HEAP_CHUNK_SIZE);
}

void* cd_heap_alloc(cd_heap_t* heap, usize size) {
    usize cls;
    usize block_size;
    cd_heap_free_t* recycled;
    u8* block;

    if (!heap || size == 0 || size > CD_HEAP_MAX_ALLOC)
        return NULL;
    if (size > CD_HEAP_SMALL_MAX)
        return cd_heap_alloc_large(size);

    cls = cd_heap_class_from_size(size);

    recycled = heap->free_list[cls];
    if (recycled) {
        heap->free_list[cls] = recycled->next;
        return recycled;
    }

    block_size = cd_heap_class_size(cls);
    if (!heap->bump[cls] ||
        (usize)(heap->end[cls] - heap->bump[cls]) < block_size) {
        if (!cd_heap_new_chunk(heap, cls, block_size))
            return NULL;
    }

    block = heap->bump[cls];
    heap->bump[cls] += block_size;
    return block;
}

void cd_heap_free(cd_heap_t* heap, void* ptr) {
    cd_heap_chunk_t* chunk;
    cd_heap_free_t* block;

    if (!ptr)
        return;

    chunk = cd_heap_chunk_of(ptr);
    if (chunk->size_class == CD_HEAP_CLASS_LARGE) {
        cd_platform_unmap_memory(chunk, chunk->map_size);
        return;
    }

    if (!heap)
        return;
    block = (cd_heap_free_t*)ptr;
    block->next = heap->free_list[chunk->size_class];
    heap->free_list[chunk->size_class] = block;
}

void* cd_heap_realloc(cd_heap_t* heap, void* ptr, usize size) {
    cd_heap_chunk_t* chunk;
    u8* new_ptr;
    usize copy;

    if (!ptr)
        return cd_heap_alloc(heap, size);
    if (size == 0) {
        cd_heap_free(heap, ptr);
        return NULL;
    }

    chunk = cd_heap_chunk_of(ptr);

    /* still fits; a large block that shrank into the small range is moved
     * instead */
    if (size <= chunk->usable_size &&
        (chunk->size_class != CD_HEAP_CLASS_LARGE || size > CD_HEAP_SMALL_MAX))
        return ptr;

    new_ptr = (u8*)cd_heap_alloc(heap, size);
    if (!new_ptr)
        return NULL;

    copy = (size < chunk->usable_size) ? size : chunk->usable_size;
    for (usize i = 0; i < copy; ++i)
        new_ptr[i] = ((u8*)ptr)[i];

    cd_heap_free(heap, ptr);
    return new_ptr;
}

void* cd_heap_thread_alloc(usize size) {
    return cd_heap_alloc(&g_cd_thread_context.heap, size);
}

void cd_heap_thread_free(void* ptr) {
    cd_heap_free(&g_cd_thread_context.heap, ptr);
}

void* cd_heap_thread_realloc(void* ptr, usize size) {
    return cd_heap_realloc(&g_cd_thread_context.heap, ptr, size);
}
