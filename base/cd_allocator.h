#ifndef ALLOCATOR_H_
#define ALLOCATOR_H_

/* https://nullprogram.com/blog/2023/12/17/ */

typedef struct cd_allocator_s {
    void* context;
    void* (*alloc)(void* context, usize size);
    void (*free)(void* context, void* ptr, usize size);
    void* (*realloc)(void* context, void* ptr, usize old_size, usize new_size);
} cd_allocator_t;

#endif /* ALLOCATOR_H_ */
