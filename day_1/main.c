#include "../lib/hash_table.h"
#include "load_env.h"
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *str_slice(const char *start, size_t len) {
  char *sub = malloc(len + 1);
  if (!sub) {
    return NULL;
  }
  memcpy(sub, start, len);
  sub[len] = '\0';
  return sub;
}

struct id {
  const char *key;
  size_t count;
};

static void record_id(hash_table *table, const char *start, size_t length) {
  if (length > 0 && start[length - 1] == '\r') {
    length--;
  }

  if (length == 0) {
    return;
  }

  char *line = str_slice(start, length);
  if (!line) {
    fprintf(stderr, "out of memory\n");
    return;
  }

  size_t *value = hash_table_get(table, line);
  if (value == NULL) {
    size_t *count = malloc(sizeof(size_t));
    if (!count) {
      perror("Faild to allocate count");
      free(line);
      return;
    }
    *count = 1;
    if (hash_table_set(table, line, count) == NULL) {
      free(count);
    }
  } else {
    *value += 1;
  }
  free(line);
}

int main() {
  size_t content_length = 0;
  const char *container_ids = load_env("./.env", &content_length);
  if (!container_ids) {
    perror("Error loading container IDs");
  } else {
    printf("Loaded container IDs\n");
  }

  const char *start = container_ids;
  const char *found = NULL;

  size_t initial_capacity = 100;
  hash_table *table = hash_table_create(&initial_capacity);

  while (start != NULL && (found = strchr(start, '\n')) != NULL) {
    if (strlen(start) > 0) {
      record_id(table, start, (size_t)(found - start));
    }
    start = found + 1;
  }

  if (start != NULL && *start != '\0') {
    record_id(table, start, strlen(start));
  }

  struct id array[hash_table_length(table)];
  size_t array_index = 0;
  hash_table_iterator iterator = hash_table_iterator_create(table);

  while (hash_table_next(&iterator)) {
    if (iterator.key != NULL) {
      size_t *count = iterator.value;
      array[array_index].key = iterator.key;
      array[array_index].count = *count;
      array_index++;
    }
  }

  array_index = 0;

  for (array_index = 1; array_index < table->length; array_index++) {
    const char *key = array[array_index].key;
    size_t count = array[array_index].count;

    int j = array_index - 1;

    while (j >= 0 && array[j].count > count) {
      array[j + 1].key = array[j].key;
      array[j + 1].count = array[j].count;

      j = j - 1;
    }

    array[j + 1].key = key;
    array[j + 1].count = count;
  }

  printf("Hash table length: %zu\n", hash_table_length(table));
  size_t *count = hash_table_get(table, "626");
  if (count != NULL) {
    printf("The count for 626 is %zu\n", *count);
  } else {
    printf("626 is not in the hash table\n");
  }
  printf("TOP 3:\n");
  size_t answer = 1;
  for (array_index = 0; array_index < 3; array_index++) {
    size_t key_number = (size_t)strtoull(array[array_index].key, NULL, 10);
    answer *= key_number;
    printf("%zu: %zu\n", key_number, array[array_index].count);
  }
  printf("%zu\n", answer);

  hash_table_destroy(table);
  free(container_ids);
  return 0;
}
