#include "hash_table.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 64
#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL

typedef struct {
  const char *key;
  void *value;
} hash_table_entry;

struct hash_table {
  hash_table_entry *entries;
  size_t capacity;
  size_t length;
};

hash_table *hash_table_create(size_t *initial_capacity) {
  // Allocate space for the struct
  hash_table *table = malloc(sizeof(hash_table));
  if (table == NULL) {
    perror("Error allocating hash table");
    return NULL;
  }

  table->length = 0;
  table->capacity =
      initial_capacity != NULL ? *initial_capacity : INITIAL_CAPACITY;

  // Allocate the space for the entries
  table->entries = calloc(table->capacity, sizeof(hash_table_entry));
  if (table->entries == NULL) {
    free(table);
    return NULL;
  }

  return table;
}

void hash_table_destroy(hash_table *table) {
  // free the allocated keys
  for (size_t index = 0; index < table->capacity; index++) {
    free((void *)table->entries[index].key);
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
    if (strcmp(key, table->entries[index].key) == 0) {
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
                                        void *value, size_t *plength) {
  uint64_t hash = hash_key(key);
  size_t index = (size_t)(hash & (uint64_t)(capacity - 1));

  while (entries[index].key != NULL) {
    if (strcmp(key, entries[index].key) == 0) {
      entries[index].value = value;
      return entries[index].key;
    }
    index++;
    if (index >= capacity) {
      index = 0;
    }
  }

  // if it didn't find a key it needs to first allocate
  if (plength != NULL) {
    key = strdup(key);
    if (key == NULL) {
      return NULL;
    }
    (*plength)++;
  }
  entries[index].key = (char *)key;
  entries[index].value = value;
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
    hash_table_entry new_entry = table->entries[index];
    if (new_entry.key != NULL) {
      hash_table_set_entry(new_entries, new_capacity, new_entry.key,
                           new_entry.value, NULL);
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

  // if the length will exceed half of the current capacity expand it
  if (table->length >= table->capacity / 2) {
    if (!hash_table_expand(table)) {
      return NULL;
    }
  }

  // set the entry and update the length
  return hash_table_set_entry(table->entries, table->capacity, key, value,
                              &table->length);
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
      return true;
    }
  }
  return false;
}
