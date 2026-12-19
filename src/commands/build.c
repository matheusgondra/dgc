#include "commands/build.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors.h"
#include "command.h"
#include "dgc/string.h"
#include "utils.h"

typedef struct {
  const char *preset;
  bool help_requested;
} BuildOptions;

static bool parse_build_options(int argc, char *argv[], BuildOptions *opts) {
  constexpr int OPTION_PRESET = 1000;

  static const struct option long_opts[] = {
    { "help",   no_argument,       nullptr, 'h'           },
    { "preset", required_argument, nullptr, OPTION_PRESET },
    { nullptr,  0,                 nullptr, 0             }
  };

  *opts = (BuildOptions){ .preset = "gcc", .help_requested = false };

  optind = 1;
  opterr = 0;

  int opt = -1;
  while ((opt = getopt_long(argc, argv, "+h", long_opts, nullptr)) != -1) {
    switch (opt) {
      case 'h':
        opts->help_requested = true;
        return true;

      case OPTION_PRESET:
        bool is_gcc = strcmp(optarg, "gcc") == 0;
        bool is_clang = strcmp(optarg, "clang") == 0;
        bool is_valid_preset = is_gcc || is_clang;
        if (!is_valid_preset) {
          fprintf(stderr, "Error: Unsupported build preset \"%s\". Use gcc or clang.\n", optarg);
          return false;
        }

        opts->preset = optarg;
        break;

      default:
        fprintf(stderr, "Error: Unknown option in build command.\n");
        return false;
    }
  }

  if (optind != argc) {
    fprintf(stderr, "Error: Unexpected argument for build command.\n");
    return false;
  }

  return true;
}

static bool validate_project_directory(void) {
  static const char *required_files[] = { "CMakePresets.json", "CMakeLists.txt" };
  size_t required_file_count = countof(required_files);

  for (size_t i = 0; i < required_file_count; i++) {
    FILE *file = fopen(required_files[i], "rb");
    if (!file) {
      fprintf(
        stderr,
        "Error: Required file %s is missing or inaccessible. Run this command from the root of a generated project.\n",
        required_files[i]
      );
      return false;
    }

    if (fclose(file) != 0) {
      fprintf(stderr, "Error: Could not verify %s in the current directory.\n", required_files[i]);
      return false;
    }
  }

  return true;
}

static bool run_cmake_configure(const BuildOptions *opts) {
  char command[64];
  int command_length = snprintf(command, sizeof(command), "cmake --preset %s", opts->preset);
  if (command_length < 0 || (size_t)command_length >= sizeof(command)) {
    fprintf(stderr, "Error: Could not prepare CMake commands.\n");
    return false;
  }

  println("Configuring with the %s preset...", opts->preset);
  if (fflush(stdout) != 0) {
    fprintf(stderr, "Error: Could not flush output before CMake configuration.\n");
    return false;
  }

  int status = system(command);
  if (status != 0) {
    fprintf(stderr, "Error: CMake configuration failed (status %d).\n", status);
    return false;
  }

  return true;
}

static bool run_cmake_build(const BuildOptions *opts) {
  char command[64];
  int command_length = snprintf(command, sizeof(command), "cmake --build --preset %s", opts->preset);
  if (command_length < 0 || (size_t)command_length >= sizeof(command)) {
    fprintf(stderr, "Error: Could not prepare CMake commands.\n");
    return false;
  }

  println("Building with the %s preset...", opts->preset);
  if (fflush(stdout) != 0) {
    fprintf(stderr, "Error: Could not flush output before CMake build.\n");
    return false;
  }

  int status = system(command);
  if (status != 0) {
    fprintf(stderr, "Error: CMake build failed (status %d).\n", status);
    return false;
  }

  return true;
}

int handle_build_command(int argc, char *argv[]) {
  BuildOptions opts = { .preset = "gcc", .help_requested = false };

  if (!argv || argc < 1 || !parse_build_options(argc, argv, &opts)) {
    return EXIT_FAILURE;
  }

  if (opts.help_requested) {
    print_build_command_help();
    return EXIT_SUCCESS;
  }

  if (!validate_project_directory()) {
    return EXIT_FAILURE;
  }

  if (!run_cmake_configure(&opts)) {
    return EXIT_FAILURE;
  }

  if (!run_cmake_build(&opts)) {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

void print_build_command_help() {
  string_t cmd_name = string_from("build");
  const Command *cmd = command_find(&cmd_name);
  string_free(&cmd_name);

  const char *usage = cmd ? string_to_cstr(&cmd->usage) : "";
  const char *description = cmd ? string_to_cstr(&cmd->description) : "";

  println(BOLD("Usage:") " %s build %s", PROJECT_NAME, usage);
  println("");
  println(BOLD("Description:"));
  println("  %s", description);
  println("");
  println(BOLD("Options:"));
  println("  " COLOR_CYAN "--preset <gcc|clang>" COLOR_RESET " Select the CMake preset (default: gcc)");
  println("  " COLOR_CYAN "-h, --help" COLOR_RESET "           Display this help message and exit");
  println("");
  println(BOLD("Examples:"));
  println("  %s build", PROJECT_NAME);
  println("  %s build --preset clang", PROJECT_NAME);
}
