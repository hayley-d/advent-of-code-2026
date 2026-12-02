#include "load_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *load_env(const char *filename, size_t *out_length) {
  FILE *file = fopen(filename, "r");

  if (!file) {
    perror("Error opening .env file");
    return NULL;
  }

  char line[512];
  while (fgets(line, sizeof(line), file)) {
    line[strcspn(line, "\n")] = '\0';

    if (line[0] == '\0') {
      continue;
    }

    char *tokens[2] = {NULL, NULL};

    char *equals = strchr(line, '=');

    if (equals != NULL) {
      *equals = '\0';
      tokens[0] = line;
      tokens[1] = equals + 1;
    }

    printf("key=%s, value=%s\n", tokens[0], tokens[1]);

    if (strcmp(tokens[0], "FILE_PATH") == 0) {
      return load_input(tokens[1], out_length);
    }
  }

  return NULL;
}
