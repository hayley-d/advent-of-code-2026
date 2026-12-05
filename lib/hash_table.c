#include "hash_table.h"
#include "bump.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 64
#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL
#define MIN_CAPACITY 8
#define MAX_POW2_SIZE_T ((SIZE_MAX >> 1) + 1)

typedef struct {
  const char *key;
  void *value;
  uint64_t hash;
} hash_table_entry;

struct hash_table {
  hash_table_entry *entries;
  arena *allocator;
  size_t capacity;
  size_t length;
};

static bool round_up_pow2(size_t requested, size_t *out_capacity) {
  size_t clamped_capacity = requested < MIN_CAPACITY ? MIN_CAPACITY : requested;

  if (clamped_capacity > MAX_POW2_SIZE_T) {
    return false;
  }

  // subtract 1 so that if it is an exact power of 2 it stays unchanged instread
  // of doubling
  clamped_capacity -= 1;

  // clamped_capacity = clamped_capacity | (clamped_capacity >> 1)
  // >> shifts the bits of the number right
  // | ORs the numbers
  clamped_capacity |= clamped_capacity >> 1;
  clamped_capacity |= clamped_capacity >> 2;
  clamped_capacity |= clamped_capacity >> 4;
  clamped_capacity |= clamped_capacity >> 8;
  clamped_capacity |= clamped_capacity >> 16;
#if SIZE_MAX > 0xffffffffULL
  clamped_capacity |= clamped_capacity >> 32;
#endif

  // if we add 1 here it turns the numer to the next power of 2
  *out_capacity = clamped_capacity + 1;
  return true;
}

hash_table *hash_table_create(size_t *initial_capacity) {
  // Allocate space for the struct
  hash_table *table = malloc(sizeof(hash_table));
  if (table == NULL) {
    perror("Error allocating hash table");
    return NULL;
  }

  table->length = 0;
  size_t requested_capacity =
      initial_capacity != NULL ? *initial_capacity : INITIAL_CAPACITY;

  if (!round_up_pow2(requested_capacity, &table->capacity)) {
    perror("Requested capacity is too large");
    free(table);
    return NULL;
  }

  table->entries = calloc(table->capacity, sizeof(hash_table_entry));
  if (table->entries == NULL) {
    free(table);
    return NULL;
  }

  table->allocator = create_alloc();

  if (table->allocator == NULL) {
    free(table->entries);
    free(table);
    return NULL;
  }

  return table;
}

void hash_table_destroy(hash_table *table) {
  destroy_alloc(table->allocator);
  free(table->entries);
  free(table);
}

static uint64_t hash_key(const char *key) {
  uint64_t hash = FNV_OFFSET;
  for (const char *position = key; *position; position++) {
    hash ^= (uint64_t)(unsigned char)(*position);
    hash *= FNV_PRIME;
  }
  return hash;
}

void *hash_table_get(hash_table *table, const char *key) {
  uint64_t hashed_key = hash_key(key);
  // AND hash with capacity - 1 to ensure its within the entries array
  size_t mask = table->capacity - 1;
  size_t index = (size_t)(hashed_key & (uint64_t)mask);

  while (table->entries[index].key != NULL) {
    if (hashed_key == table->entries[index].hash &&
        strcmp(key, table->entries[index].key) == 0) {
      return table->entries[index].value;
    }

    index = (index + 1) & mask;
  }

  return NULL;
}

static const char *hash_table_set_entry(hash_table_entry *entries,
                                        arena *allocator, size_t capacity,
                                        const char *key, void *value,
                                        uint64_t hash, size_t *plength) {
  size_t mask = capacity - 1;
  size_t index = (size_t)(hash & (uint64_t)mask);

  while (entries[index].key != NULL) {
    index = (index + 1) & mask;
  }

  if (plength != NULL) {
    size_t key_length = strlen(key) + 1;
    char *ptr = bump_alloc(allocator, key_length);
    if (ptr == NULL) {
      return NULL;
    }
    memcpy(ptr, key, key_length);
    (*plength)++;
    entries[index].key = (char *)ptr;
    entries[index].value = value;
    entries[index].hash = hash;
    return ptr;
  }
  return NULL;
}

static bool hash_table_expand(hash_table *table) {
  size_t new_capacity = table->capacity * 2;

  if (new_capacity < table->capacity) {
    return false;
  }

  hash_table_entry *new_entries =
      calloc(new_capacity, sizeof(hash_table_entry));
  if (new_entries == NULL) {
    perror("Unable to allocate new entries");
    return false;
  }

  for (size_t index = 0; index < table->capacity; index++) {
    if (table->entries[index].key != NULL) {
      size_t mask = new_capacity - 1;
      size_t new_index = (size_t)(table->entries[index].hash & (uint64_t)mask);
      while (new_entries[new_index].key != NULL) {
        new_index = (new_index + 1) & mask;
      }
      new_entries[new_index].key = table->entries[index].key;
      new_entries[new_index].value = table->entries[index].value;
      new_entries[new_index].hash = table->entries[index].hash;
    }
  }

  free(table->entries);
  table->entries = new_entries;
  table->capacity = new_capacity;
  return true;
}

const char *hash_table_set(hash_table *table, const char *key, void *value) {
  if (value == NULL || key == NULL) {
    perror("Value or key is null");
    return NULL;
  }

  uint64_t computed_hash = hash_key(key);
  size_t mask = table->capacity - 1;
  size_t index = (size_t)(computed_hash & (uint64_t)mask);

  while (table->entries[index].key != NULL) {
    if (computed_hash == table->entries[index].hash &&
        strcmp(key, table->entries[index].key) == 0) {
      table->entries[index].value = value;
      return table->entries[index].key;
    }

    index = (index + 1) & mask;
  }

  if (table->length >= table->capacity / 2) {
    if (!hash_table_expand(table)) {
      return NULL;
    }
  }

  return hash_table_set_entry(table->entries, table->allocator, table->capacity,
                              key, value, computed_hash, &table->length);
}

bool hash_table_remove(hash_table *table, const char *key) {
  if (table == NULL || key == NULL || table->length == 0) {
    return false;
  }

  uint64_t hash = hash_key(key);
  size_t mask = table->capacity - 1;
  size_t index = (size_t)(hash & (uint64_t)mask);

  while (table->entries[index].key != NULL) {
    if (table->entries[index].hash == hash &&
        strcmp(table->entries[index].key, key) == 0) {
      size_t empty_slot = index;
      size_t scan = (empty_slot + 1) & mask;

      while (table->entries[scan].key != NULL) {
        size_t initial_index =
            (size_t)(table->entries[scan].hash & (uint64_t)mask);

        bool should_shift = ((empty_slot - initial_index) & mask) <
                            ((scan - initial_index) & mask);

        if (should_shift) {
          table->entries[empty_slot] = table->entries[scan];
          empty_slot = scan;
        }

        scan = (scan + 1) & mask;
      }

      table->entries[empty_slot].key = NULL;
      table->entries[empty_slot].value = NULL;
      table->entries[empty_slot].hash = 0;
      table->length--;
      return true;
    }

    index = (index + 1) & mask;
  }

  return false;
}

size_t hash_table_length(hash_table *table) { return table->length; }

hash_table_iterator hash_table_iterator_create(hash_table *table) {
  hash_table_iterator iterator;
  iterator._hash_table = table;
  iterator._index = 0;
  return iterator;
}

bool hash_table_next(hash_table_iterator *iterator) {
  hash_table *table = iterator->_hash_table;
  while (iterator->_index < table->capacity) {
    size_t index = iterator->_index;
    iterator->_index++;
    if (table->entries[index].key != NULL) {
      hash_table_entry entry = table->entries[index];
      iterator->key = entry.key;
      iterator->value = entry.value;
      iterator->hash = entry.hash;
      return true;
    }
  }
  return false;
}
