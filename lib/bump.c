#include "bump.h"
#include <stdint.h>
#include <stdio.h>

static size_t align(size_t size) {
  return (size + (ALLOC_UNIT - 1)) & ~(size_t)(ALLOC_UNIT - 1);
}

arena *create_alloc(void) {
  arena *allocator = malloc(sizeof(arena));
  if (allocator == NULL) {
    perror("Error allocating the pool");
    return NULL;
  }

  allocator->offset = 0;

  return allocator;
}

void *bump_alloc(arena *allocator, size_t size) {
  if (allocator == NULL || size > SIZE_MAX - (ALLOC_UNIT - 1) ||
      allocator->offset > SIZE_MAX - (ALLOC_UNIT - 1)) {
    perror("Allocator is full");
    return NULL;
  }

  size_t aligned_size = align(size);

  size_t current_offset = align(allocator->offset);

  if (aligned_size > POOL_SIZE - current_offset || aligned_size == 0) {
    return NULL;
  }

  void *ptr = &allocator->pool[current_offset];
  allocator->offset = current_offset + aligned_size;
  return ptr;
}

void destroy_alloc(arena *allocator) {
  if (allocator != NULL) {
    free(allocator);
  }
}

void bump_reset(arena *allocator) {
  if (allocator != NULL) {
    allocator->offset = 0;
  }
}

size_t bump_remaining(arena *allocator) {
  if (allocator != NULL) {
    size_t current_offset = align(allocator->offset);
    return POOL_SIZE - current_offset;
  }
  return 0;
}
