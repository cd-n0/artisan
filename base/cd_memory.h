#ifndef CD_MEMORY_H_
#define CD_MEMORY_H_

CD_API void* cd_memory_memset(void* dst, u8 byte, usize n);
CD_API void* cd_memory_memcpy(void* dst, const void* src,
                              usize n); /* Use memmove for overlapping memory */
CD_API i32 cd_memory_memcmp(const void* a, const void* b, usize n);
CD_API void* cd_memory_memmove(void* dst, const void* src, usize n);

CD_API void* cd_memory_memchr(const u8* haystack, u8 needle, usize n);
CD_API char* cd_memory_strdup(const cd_allocator_t* allocator, const char* str);
CD_API char* cd_memory_strndup(const cd_allocator_t* allocator, const char* str,
                               usize n);
CD_API void* cd_memory_memdup(const cd_allocator_t* allocator, const void* data,
                              usize size);

CD_API void* cd_memory_scan_code(const u8* code, const char* mask,
                                 const void* start_address,
                                 const void* end_address);
CD_API void* cd_memory_scan_ida(const char* ida_pattern,
                                const void* start_address,
                                const void* end_address);
CD_API void cd_memory_scan_ida_to_code(const char* ida_pattern, u8* code,
                                       char* mask);

#endif /* CD_MEMORY_H_ */
