#include "hash_table.h"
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

  // Allocate the space for the entries
  table->entries = calloc(table->capacity, sizeof(hash_table_entry));
  if (table->entries == NULL) {
    free(table);
    return NULL;
  }

  return table;
}

void hash_table_destroy(hash_table *table) {
  uint64_t count = 0;
  for (size_t index = 0; index < table->capacity; index++) {
    if (table->entries[index].key != NULL) {
      free((void *)table->entries[index].key);
      count++;
    }
    if (count == table->length) {
      break;
    }
  }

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
  size_t index = (size_t)(hashed_key & (uint64_t)(table->capacity - 1));

  while (table->entries[index].key != NULL) {
    if (hashed_key == table->entries[index].hash &&
        strcmp(key, table->entries[index].key) == 0) {
      return table->entries[index].value;
    }

    index++;
    if (index >= table->capacity) {
      index = 0;
    }
  }

  return NULL;
}

static const char *hash_table_set_entry(hash_table_entry *entries,
                                        size_t capacity, const char *key,
                                        void *value, uint64_t hash,
                                        size_t *plength) {
  size_t index = (size_t)(hash & (uint64_t)(capacity - 1));

  while (entries[index].key != NULL) {
    index++;
    if (index >= capacity) {
      index = 0;
    }
  }

  if (plength != NULL) {
    // create a copy of the key on the heap
    key = strdup(key);
    if (key == NULL) {
      return NULL;
    }
    (*plength)++;
  }

  entries[index].key = (char *)key;
  entries[index].value = value;
  entries[index].hash = hash;
  return key;
}

static bool hash_table_expand(hash_table *table) {
  // allocate a new entries array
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
      size_t new_index =
          (size_t)(table->entries[index].hash & (uint64_t)(new_capacity - 1));
      while (new_entries[new_index].key != NULL) {
        new_index++;
        if (new_index >= new_capacity) {
          new_index = 0;
        }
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
  size_t index = (size_t)(computed_hash & (uint64_t)(table->capacity - 1));

  while (table->entries[index].key != NULL) {
    if (computed_hash == table->entries[index].hash &&
        strcmp(key, table->entries[index].key) == 0) {
      table->entries[index].value = value;
      return table->entries[index].key;
    }

    index++;
    if (index >= table->capacity) {
      index = 0;
    }
  }

  // if the length will exceed half of the current capacity expand it
  if (table->length >= table->capacity / 2) {
    if (!hash_table_expand(table)) {
      return NULL;
    }
  }

  return hash_table_set_entry(table->entries, table->capacity, key, value,
                              computed_hash, &table->length);
}

bool hash_table_remove(hash_table *table, const char *key);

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
