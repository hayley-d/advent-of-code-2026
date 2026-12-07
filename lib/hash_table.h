#ifndef DAY_1_HASH_TABLE_H_
#define DAY_1_HASH_TABLE_H_

#include "bump.h"
#include <stdbool.h>
#include <stdlib.h>

typedef struct {
    const char *key;
    void *value;
    uint64_t hash;
} hash_table_entry;

typedef struct {
    hash_table_entry *entries;
    arena *allocator;
    size_t capacity;
    size_t length;
} hash_table;

hash_table *hash_table_create(size_t *initial_capacity);

void hash_table_destroy(hash_table *table);

void *hash_table_get(hash_table *table, const char *key);

const char *hash_table_set(hash_table *table, const char *key, void *value);

bool hash_table_remove(hash_table *table, const char *key);

size_t hash_table_length(hash_table *table);

typedef struct {
    const char *key;
    void *value;
    uint64_t hash;
    hash_table *_hash_table;
    size_t _index;
} hash_table_iterator;

hash_table_iterator hash_table_iterator_create(hash_table *table);

bool hash_table_next(hash_table_iterator *iterator);

#endif // DAY_1_HASH_TABLE_H_
