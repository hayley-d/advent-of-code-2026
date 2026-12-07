#ifndef DAY_1_BUMP_H_
#define DAY_1_BUMP_H_

#include <stdlib.h>

#define POOL_SIZE 1024 * 64
#define ALLOC_UNIT 8

typedef struct {
    _Alignas(ALLOC_UNIT) unsigned char pool[POOL_SIZE];
    size_t offset;
} arena;

arena *create_alloc(void);
void *bump_alloc(arena *allocator, size_t size);
void destroy_alloc(arena *allocator);
void bump_reset(arena *allocator);
size_t bump_remaining(arena *allocator);

#endif // DAY_1_BUMP_H_
