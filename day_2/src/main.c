#include "read_file.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int get_char_value(char character) {
  switch (character) {
  case 'r':
    return 0;
    break;
  case 'o':
    return 1;
    break;
  case 'y':
    return 2;
    break;
  case 'g':
    return 3;
    break;
  case 'b':
    return 4;
    break;
  default:
    return 5;
    break;
  }
}

int get_distance(int start, int destination) {
  int difference =
      start > destination ? 6 - (start - destination) : destination - start;

  int remainder = difference % 6;
  return remainder == 0 ? 6 : remainder;
}

void get_largest_distance(char *current, char *remaining) {
  size_t length = strlen(remaining);
  size_t max_index = 0;
  for (int index = 0; index < length; index++) {
    if (get_distance(get_char_value(*current),
                     get_char_value(remaining[max_index])) <
        get_distance(get_char_value(*current),
                     get_char_value(remaining[index]))) {
      max_index = index;
    }
  }
  char temp = remaining[0];
  remaining[0] = remaining[max_index];
  remaining[max_index] = temp;
}

int main() {
  size_t content_length = 0;
  char *file_content = read_file("./assets/input.txt", &content_length);
  if (file_content == NULL) {
    perror("Failed to read file (main:9)");
  } else {
    printf("Successfully read %zu bytes\n", content_length);
  }

  if (content_length <= 0) {
    perror("Content length is 0");
    return 0;
  }

  for (int index = 0; index < content_length - 2; index++) {
    get_largest_distance(&file_content[index], &file_content[index + 1]);
  }

  printf("%s", file_content);

  size_t index = 0;
  size_t total = 0;
  while (index < content_length - 2) {
    if (file_content[index] != '\0') {
      int start = get_char_value(file_content[index]);
      int destination = get_char_value(file_content[index + 1]);
      int distance = get_distance(start, destination);

      total += distance;
    }

    index++;
  }

  printf("Total: %zu\n", total);

  return 0;
}
