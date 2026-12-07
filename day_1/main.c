#include "../lib/hash_table.h"
#include "load_env.h"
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

int main() {
  size_t content_length = 0;
  char *container_ids = load_env("./.env", &content_length);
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
      size_t len = (size_t)(found - start);
      char *line = str_slice(start, len);
      if (!line) {
        fprintf(stderr, "Out of memory\n");
        break;
      }

      size_t *value = hash_table_get(table, line);
      if (value == NULL) {
        size_t *count = malloc(sizeof(size_t));
        *count = 1;
        hash_table_set(table, line, count);
      } else {
        *value += 1;
      }
    }
    start = found + 1;
  }

  size_t index = 0;

  struct id array[table->length];
  size_t array_index = 0;

  while (index < table->capacity) {
    if (table->entries[index].key != NULL) {
      size_t *count = table->entries[index].value;
      if (array_index < table->length) {
        array[array_index].key = table->entries[index].key;
        array[array_index].count = *count;
        array_index++;
      }
      printf("%s: %zu\n", table->entries[index].key, *count);
    }
    index++;
  }

  array_index = 0;

  for (array_index = 1; array_index < table->length; array_index++) {
    const char *key = array[array_index].key;
    size_t count = array[array_index].count;

    int j = array_index - 1;

    while (j >= 0 && array[j].count < count) {
      array[j + 1].key = array[j].key;
      array[j + 1].count = array[j].count;

      j = j - 1;
    }

    array[j + 1].key = key;
    array[j + 1].count = count;
  }

  printf("TOP 3:\n");
  for (array_index = 0; array_index < 3; array_index++) {
    printf("%s: %zu\n", array[array_index].key, array[array_index].count);
  }

  hash_table_destroy(table);
  free(container_ids);
  return 0;
}
