#include <immintrin.h>

void* cd_memory_memset(void* dst, u8 byte, usize n) {
    if (!dst || n == 0)
        return NULL;
    u8* p = (u8*)dst;

    while (n--) {
        *p++ = byte;
    }

    return dst;
}

void* cd_memory_memcpy(void* dst, const void* src, usize n) {
    if (dst == src || n == 0)
        return dst;
    if (!dst || !src)
        return NULL;
    u8* d = (u8*)dst;
    const u8* s = (const u8*)src;

    while (n--) {
        *d++ = *s++;
    }

    return dst;
}

i32 cd_memory_memcmp(const void* a, const void* b, usize n) {
    if (!a || !b || n == 0)
        return 0;
    if (a == b)
        return 0;

    const u8* p = (const u8*)a;
    const u8* q = (const u8*)b;

    while (n--) {
        if (*p != *q)
            return (i32)*p - (i32)*q;
        ++p;
        ++q;
    }

    return 0;
}

void* cd_memory_memmove(void* dst, const void* src, usize n) {
    if (dst == src || n == 0)
        return dst;
    if (!dst || !src)
        return NULL;

    /* TODO: Should probably get an allocation context instead */
    void* tmp = cd_heap_thread_alloc(n);
    if (!tmp)
        return NULL;

    if (cd_memory_memcpy(tmp, src, n) == NULL)
        return NULL;
    if (cd_memory_memcpy(dst, tmp, n) == NULL)
        return NULL;
    cd_heap_thread_free(tmp);

    return dst;
}

static inline void* cd_memory_memchr_tail(const u8* p, const u8* end,
                                          u8 needle) {
    for (; p < end; p++)
        if (*p == needle)
            return (void*)p;
    return NULL;
}

static void* cd_memory_memchr_scalar(const u8* haystack, u8 needle, usize n) {
    if (!haystack)
        return NULL;
    const u8* end = haystack + n;

    while (n >= sizeof(uptr)) {
        uptr word;
        cd_memory_memcpy(&word, haystack,
                         sizeof word); /* no unaligned deref UB */
        uptr found = cd_bithacks_word_find_byte(word, needle);
        if (found)
            return (void*)(haystack +
                           cd_bithacks_word_find_match_offset(found));
        haystack += sizeof(uptr);
        n -= sizeof(uptr);
    }
    return cd_memory_memchr_tail(haystack, end, needle);
}

/* __attribute__((target("sse2"))) */
static void* cd_memory_memchr_sse2(const u8* haystack, u8 needle, usize n) {
    if (!haystack)
        return NULL;
    const u8* end = haystack + n;

    if (n >= 16) {
        __m128i nv = _mm_set1_epi8((char)needle);

        int mask = _mm_movemask_epi8(
            _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)haystack), nv));
        if (mask)
            return (void*)(haystack +
                           cd_bithacks_count_trailing_zeros_u32((u32)mask));

        const u8* aligned = (const u8*)CD_ALIGN_UP(haystack, 16);
        n -= (usize)(aligned - haystack);
        /* branch leads to worse performance overall */
        /* haystack = aligned == haystack ? aligned + 16 : aligned; */
        haystack = aligned;

        while (n >= 64) {
            __m128i c0 = _mm_cmpeq_epi8(
                _mm_load_si128((const __m128i*)(haystack + 0)), nv);
            __m128i c1 = _mm_cmpeq_epi8(
                _mm_load_si128((const __m128i*)(haystack + 16)), nv);
            __m128i c2 = _mm_cmpeq_epi8(
                _mm_load_si128((const __m128i*)(haystack + 32)), nv);
            __m128i c3 = _mm_cmpeq_epi8(
                _mm_load_si128((const __m128i*)(haystack + 48)), nv);

            /* is there any matches */
            __m128i any =
                _mm_or_si128(_mm_or_si128(c0, c1), _mm_or_si128(c2, c3));
            /* No testz for SSE2, compare with 0 and check mask */
            __m128i is_zero = _mm_cmpeq_epi8(any, _mm_setzero_si128());
            i32 match = _mm_movemask_epi8(is_zero) != 0xffff;
            if (match) {
                int m;
                if ((m = _mm_movemask_epi8(c0)))
                    return (
                        void*)(haystack +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                if ((m = _mm_movemask_epi8(c1)))
                    return (
                        void*)(haystack + 16 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                if ((m = _mm_movemask_epi8(c2)))
                    return (
                        void*)(haystack + 32 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                m = _mm_movemask_epi8(c3);
                return (void*)(haystack + 48 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
            }
            haystack += 64;
            n -= 64;
        }

        while (n >= 16) {
            int m = _mm_movemask_epi8(
                _mm_cmpeq_epi8(_mm_load_si128((const __m128i*)haystack), nv));
            if (m)
                return (void*)(haystack +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
            haystack += 16;
            n -= 16;
        }
    }
    return cd_memory_memchr_tail(haystack, end, needle);
}

/* __attribute__((target("avx2"))) */
static void* cd_memory_memchr_avx2(const u8* haystack, u8 needle, usize n) {
    if (!haystack)
        return NULL;
    const u8* end = haystack + n;

    if (n >= 32) {
        __m256i nv = _mm256_set1_epi8((char)needle);

        int mask = _mm256_movemask_epi8(_mm256_cmpeq_epi8(
            _mm256_loadu_si256((const __m256i*)haystack), nv));
        if (mask)
            return (void*)(haystack +
                           cd_bithacks_count_trailing_zeros_u32((u32)mask));

        const u8* aligned = (const u8*)CD_ALIGN_UP(haystack, 32);
        n -= (usize)(aligned - haystack);
        /* branch leads to worse performance overall */
        /* haystack = aligned == haystack ? aligned + 32 : aligned; */
        haystack = aligned;

        while (n >= 128) {
            __m256i c0 = _mm256_cmpeq_epi8(
                _mm256_load_si256((const __m256i*)(haystack + 0)), nv);
            __m256i c1 = _mm256_cmpeq_epi8(
                _mm256_load_si256((const __m256i*)(haystack + 32)), nv);
            __m256i c2 = _mm256_cmpeq_epi8(
                _mm256_load_si256((const __m256i*)(haystack + 64)), nv);
            __m256i c3 = _mm256_cmpeq_epi8(
                _mm256_load_si256((const __m256i*)(haystack + 96)), nv);

            /* is there any matches */
            __m256i any = _mm256_or_si256(_mm256_or_si256(c0, c1),
                                          _mm256_or_si256(c2, c3));
            if (!_mm256_testz_si256(any, any)) {
                int m;
                if ((m = _mm256_movemask_epi8(c0)))
                    return (
                        void*)(haystack +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                if ((m = _mm256_movemask_epi8(c1)))
                    return (
                        void*)(haystack + 32 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                if ((m = _mm256_movemask_epi8(c2)))
                    return (
                        void*)(haystack + 64 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
                m = _mm256_movemask_epi8(c3);
                return (void*)(haystack + 96 +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
            }
            haystack += 128;
            n -= 128;
        }

        while (n >= 32) {
            int m = _mm256_movemask_epi8(_mm256_cmpeq_epi8(
                _mm256_load_si256((const __m256i*)haystack), nv));
            if (m)
                return (void*)(haystack +
                               cd_bithacks_count_trailing_zeros_u32((u32)m));
            haystack += 32;
            n -= 32;
        }
    }
    return cd_memory_memchr_tail(haystack, end, needle);
}

/*
//static void *(*cd_memory_memchr_resolve(void))(const u8 *, u8, usize) {
typedef void *(*cd_memory_memchr_fn)(const u8 *, u8, usize);
static cd_memory_memchr_fn cd_memory_memchr_resolve(void) {
    __builtin_cpu_init();
    if (__builtin_cpu_supports("avx2"))
        return cd_memory_memchr_avx2;
    if (__builtin_cpu_supports("sse2"))
        return cd_memory_memchr_sse2;
    return cd_memory_memchr_scalar;
}
*/

void* cd_memory_memchr(const u8* haystack, u8 needle, usize size) {
    return cd_memory_memchr_avx2(haystack, needle, size);
}
/*    __attribute__((ifunc("cd_memory_memchr_resolve"))); */

char* cd_memory_strdup(const cd_allocator_t* allocator, const char* str) {
    if (!str || !allocator)
        return NULL;

    usize len = cd_cstring_strlen(str);
    char* dst = allocator->alloc(allocator->context, len + 1);
    if (!dst)
        return NULL;

    cd_memory_memcpy(dst, str, len);
    dst[len] = '\0';
    return dst;
}

char* cd_memory_strndup(const cd_allocator_t* allocator, const char* str,
                        usize n) {
    if (!str || !allocator)
        return NULL;

    usize len = cd_cstring_strnlen(str, n);
    char* dst = allocator->alloc(allocator->context, len + 1);
    if (!dst)
        return NULL;

    cd_memory_memcpy(dst, str, len);
    dst[len] = '\0';
    return dst;
}

void* cd_memory_memdup(const cd_allocator_t* allocator, const void* data,
                       usize size) {
    if (!data || size == 0 || !allocator)
        return NULL;

    void* dst = allocator->alloc(allocator->context, size);
    if (!dst)
        return NULL;

    cd_memory_memcpy(dst, data, size);
    return dst;
}

/* TODO: scan word by word instead of byte by byte
 * Maybe make mask a bitmask? */
static u8 hexbyte(const char hex[2]) {
    u8 res = 0;
    for (u8 i = 0; i < 2; ++i) {
        char c = hex[i];
        if (!cd_cstring_isxdigit(c))
            break;
        char cur = 0;
        if (cd_cstring_isdigit(c))
            cur = c - '0';
        else {
            cur = cd_cstring_tolower(c) - 'a' + 10;
        }
        res = (u8)(res << 4);
        res |= (u8)cur;
    }

    return res;
}

void cd_memory_scan_ida_to_code(const char* ida_pattern, u8* code, char* mask) {
    usize i;
    for (i = 0; *ida_pattern; i++) {
        if (cd_cstring_isspace(*ida_pattern))
            ida_pattern++;
        if (*ida_pattern == '?') {
            code[i] = 0;
            mask[i] = '?';
#ifdef CD_MEMORY_IDA_PATTERN_VARIABLE_WILDCARD
            while (*ida_pattern == '?')
                ida_pattern++;
#elif defined(CD_MEMORY_IDA_PATTERN_SINGLE_WILDCARD)
            ida_pattern += 1;
#else
            ida_pattern += 2;
#endif
        } else {
            code[i] = hexbyte(ida_pattern);
            mask[i] = 'x';
            ida_pattern += 2;
        }
    }

    mask[i] = '\0';
}

void* cd_memory_scan_code(const u8* code, const char* mask,
                          const void* start_address, const void* end_address) {
    void* res = NULL;
    if (!code || !mask || !start_address || !end_address)
        return NULL;

    /* Skip initial wildcards */
    const u8* start = start_address;
    while (*mask) {
        if (*mask == 'x')
            break;
        ++mask;
        ++start;
        ++code;
    }
    usize diff = (usize)(start - (u8*)start_address);

    for (const u8* p = start; (void*)p < end_address; ++p) {
        if (*code == *p) {
            /* First byte match test the entire pattern */
            usize i;
            for (i = 1; mask[i]; ++i) {
                if (mask[i] == '?')
                    continue;
                if (p[i] != code[i])
                    break;
            }
            if (!mask[i]) {
                res = (void*)p;
                break;
            }
        }
    }

    return ((u8*)res) - diff;
}

static usize count_spaces(const char* cstr) {
    usize res = 0;
    if (!cstr)
        return 0;
    while (*cstr) {
        if (cd_cstring_isspace(*cstr))
            res++;
        cstr++;
    }

    return res;
}

void* cd_memory_scan_ida(const char* ida_pattern, const void* start_address,
                         const void* end_address) {
    u8* code;
    char* mask;
    usize len = count_spaces(ida_pattern) + 1;
    /* TODO: Should probably get an allocation context instead */
    code = cd_heap_thread_alloc(len);
    mask = cd_heap_thread_alloc(len + 1);
    if (!code || !mask)
        return NULL;
    cd_memory_scan_ida_to_code(ida_pattern, code, mask);
    void* res = cd_memory_scan_code(code, mask, start_address, end_address);
    cd_heap_thread_free(code);
    cd_heap_thread_free(mask);
    return res;
}
