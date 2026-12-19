#include <string.h>

int main(int argc, char *argv[]) {
  if (argc == 3 &&
      strcmp(argv[1], "--literal") == 0 &&
      strcmp(argv[2], "argument with spaces") == 0) {
    return 42;
  }

  if (argc == 3 &&
      strcmp(argv[1], "first argument") == 0 &&
      strcmp(argv[2], "second") == 0) {
    return 43;
  }

  return 23;
}
