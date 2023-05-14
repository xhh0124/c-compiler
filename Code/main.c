#include "inter.h"

int error = 0;

int main(int argc, char **argv) {
  FILE *input = fopen(argv[1], "r");
  FILE *output = fopen(argv[2], "w");
  if (!input || !output) {
    perror(argv[2]);
    return 1;
  }
  char *buffer = (char *) malloc(64);
  while (fgets(buffer, sizeof(buffer), input)) {
    while (*buffer == ' ') buffer++;
    printf("%s", buffer);

  }
  return 0;
}


