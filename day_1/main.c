#include "load_env.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
  size_t content_length = 0;
  char *container_ids = load_env("./.env", &content_length);
  if (!container_ids) {
    perror("Error loading container IDs");
  } else {
    printf("Loaded container IDs\n");
  }

  free(container_ids);
  return 0;
}
