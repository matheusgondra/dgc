#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
  const char *phase = nullptr;
  const char *preset = nullptr;
  const char *failure_marker = nullptr;

  if (argc == 3 && strcmp(argv[1], "--preset") == 0) {
    phase = "configure";
    preset = argv[2];
    failure_marker = "dgc-build-fail-configure";
  } else if (argc == 4 && strcmp(argv[1], "--build") == 0 && strcmp(argv[2], "--preset") == 0) {
    phase = "build";
    preset = argv[3];
    failure_marker = "dgc-build-fail-build";
  } else {
    return EXIT_FAILURE;
  }

  FILE *log = fopen("dgc-build-test.log", "a");
  if (!log) {
    return EXIT_FAILURE;
  }

  bool write_failed = fprintf(log, "%s %s\n", phase, preset) < 0;
  bool close_failed = fclose(log) != 0;
  if (write_failed || close_failed) {
    return EXIT_FAILURE;
  }

  FILE *marker = fopen(failure_marker, "rb");
  if (marker) {
    bool close_marker_failed = fclose(marker) != 0;
    return close_marker_failed ? EXIT_FAILURE : EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
