#include "load_env.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
  size_t content_length = 0;
  char *content = load_env("./.env", &content_length);
  if (!content) {
    perror("Error loading file content");
  } else {
    printf("Loaded file content\n");
  }

  free(content);
  return 0;
}
