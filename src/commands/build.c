#include "commands/build.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors.h"
#include "command.h"
#include "dgc/string.h"
#include "utils.h"

typedef enum { BUILD_PRESET_GCC, BUILD_PRESET_CLANG, BUILD_PRESET_UNKNOWN } BuildPreset;

typedef struct {
  BuildPreset preset;
  bool help_requested;
} BuildOptions;

static BuildPreset build_preset(const char *preset_name) {
  if (strcmp(preset_name, "gcc") == 0) {
    return BUILD_PRESET_GCC;
  } else if (strcmp(preset_name, "clang") == 0) {
    return BUILD_PRESET_CLANG;
  } else {
    return BUILD_PRESET_UNKNOWN;
  }
}

static const char *build_preset_name(BuildPreset preset) {
  switch (preset) {
    case BUILD_PRESET_GCC:
      return "gcc";
    case BUILD_PRESET_CLANG:
      return "clang";
    default:
      return "unknown";
  }
}

static bool parse_build_options(int argc, char *argv[], BuildOptions *opts) {
  constexpr int OPTION_PRESET = 1000;

  static const struct option long_opts[] = {
    { "help",   no_argument,       nullptr, 'h'           },
    { "preset", required_argument, nullptr, OPTION_PRESET },
    { nullptr,  0,                 nullptr, 0             }
  };

  *opts = (BuildOptions){
    .preset = BUILD_PRESET_GCC,
    .help_requested = false,
  };

  optind = 1;
  opterr = 0;

  int opt = -1;
  while ((opt = getopt_long(argc, argv, "+h", long_opts, nullptr)) != -1) {
    switch (opt) {
      case 'h':
        opts->help_requested = true;
        return true;

      case OPTION_PRESET:
        opts->preset = build_preset(optarg);
        if (opts->preset == BUILD_PRESET_UNKNOWN) {
          fprintf(stderr, "Error: Unsupported build preset \"%s\". Use gcc or clang.\n", optarg);
          return false;
        }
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
  const char *preset_name = build_preset_name(opts->preset);
  int command_length = snprintf(command, sizeof(command), "cmake --preset %s", preset_name);
  if (command_length < 0 || (size_t)command_length >= sizeof(command)) {
    fprintf(stderr, "Error: Could not prepare CMake commands.\n");
    return false;
  }

  println("Configuring with the %s preset...", preset_name);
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
  const char *preset_name = build_preset_name(opts->preset);
  int command_length = snprintf(command, sizeof(command), "cmake --build --preset %s", preset_name);
  if (command_length < 0 || (size_t)command_length >= sizeof(command)) {
    fprintf(stderr, "Error: Could not prepare CMake commands.\n");
    return false;
  }

  println("Building with the %s preset...", preset_name);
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
  BuildOptions opts = {
    .preset = BUILD_PRESET_GCC,
    .help_requested = false,
  };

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

  const char *usage = cmd ? cmd->usage.chars : "";
  const char *description = cmd ? cmd->description.chars : "";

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
