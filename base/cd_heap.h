#ifndef CD_HEAP_H_
#define CD_HEAP_H_

#define CD_HEAP_CLASS_COUNT (72)

typedef struct cd_heap_free_s cd_heap_free_t;

/* Zero initialize */
typedef struct cd_heap_s {
    cd_heap_free_t* free_list[CD_HEAP_CLASS_COUNT];
    u8* bump[CD_HEAP_CLASS_COUNT]; /* next never used block per class */
    u8* end[CD_HEAP_CLASS_COUNT];  /* end of the classes current chunk */
} cd_heap_t;

/* Returns 16-byte aligned memory, or 0 on failure */
void* cd_heap_alloc(cd_heap_t* heap, usize size);

/* ptr must come from cd_heap_alloc/realloc or be 0 */
void cd_heap_free(cd_heap_t* heap, void* ptr);

/* ptr == 0 acts as alloc, size == 0 acts as free and returns 0
 * On failure returns 0 and ptr stays valid */
void* cd_heap_realloc(cd_heap_t* heap, void* ptr, usize size);

/* Same as above using a thread local global heap from the thread context */
void* cd_heap_thread_alloc(usize size);
void cd_heap_thread_free(void* ptr);
void* cd_heap_thread_realloc(void* ptr, usize size);

#endif /* CD_HEAP_H_ */
