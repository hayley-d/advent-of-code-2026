#include "load_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Read a file at `file_path`, into a heap allocated string
// Writes the number of bytes into `out_length` if it is not NULL
const char *load_input(const char *file_path, size_t *out_length) {
  FILE *file = fopen(file_path, "r");

  if (!file) {
    printf("Error opening %s", file_path);
    return NULL;
  }

  // move the file pos to the end of the file to measure size
  if (fseek(file, 0, SEEK_END) != 0) {
    perror("Error with fseek");
    fclose(file);
    return NULL;
  }

  int64_t signed_size = ftell(file);
  if (signed_size < 0) {
    // ftell failed
    perror("Error with ftell");
    fclose(file);
    return NULL;
  }

  // set the file pos indicator to the beginning of the file stream
  rewind(file);

  // Convert the non-negative signed int to an unsigned int
  size_t u_size = (size_t)signed_size;

  // Allocate room for all the file bytes and one extra byte of the string
  // terminator /0
  char *buffer = malloc(u_size + 1);

  if (!buffer) {
    perror("Error allocating buffer");
    fclose(file);
    return NULL;
  }

  // fread copies bytes from the file into the buffer
  // 1 since each char is 1 byte so we read 1 byte at a time
  size_t number_of_bytes = fread(buffer, 1, u_size, file);

  if (ferror(file)) {
    perror("Error reading file");
    free(buffer);
    fclose(file);
    return NULL;
  }

  // terminate the string
  buffer[number_of_bytes] = '\0';
  if (out_length) {
    *out_length = number_of_bytes;
  }

  fclose(file);
  return buffer;
}
