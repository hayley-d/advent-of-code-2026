#include "read_file.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *read_file(const char *file_name, size_t *out_length) {
  FILE *file = fopen(file_name, "r");

  if (!file) {
    perror("Error opening file");
    return NULL;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    perror("Failed to support fseek");
    fclose(file);
    return NULL;
  }

  int64_t file_size = ftell(file);
  if (file_size < 0) {
    perror("Issue reading file size");
    fclose(file);
    return NULL;
  }

  rewind(file);

  size_t unsigned_size = (size_t)file_size;
  char *buffer = malloc(unsigned_size + 2);

  if (!buffer) {
    perror("Failed to allocate buffer for file");
    fclose(file);
    return NULL;
  }

  buffer[0] = 'r';
  char *start = &buffer[1];
  size_t number_of_bytes = fread(start, 1, unsigned_size, file);
  if (out_length != NULL) {
    *out_length = number_of_bytes + 1;
  }

  if (ferror(file)) {
    perror("Error reading file");
    free(buffer);
    fclose(file);
    return NULL;
  }

  buffer[number_of_bytes] = '\0';

  fclose(file);
  return buffer;
}
