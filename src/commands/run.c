#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "commands/run.h"
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors.h"
#include "command.h"
#include "dgc/string.h"
#include "utils.h"

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define RUN_PATH_BUFFER_SIZE 4096

#ifdef _WIN32
typedef const char *run_argument_t;
#else
typedef char *run_argument_t;
#endif

static bool is_path_separator(char character) {
#ifdef _WIN32
  return character == '/' || character == '\\';
#else
  return character == '/';
#endif
}

static bool get_project_name(char *project_name, size_t buffer_size) {
  char current_directory[RUN_PATH_BUFFER_SIZE];
#ifdef _WIN32
  if (!_getcwd(current_directory, (int)sizeof(current_directory))) {
#else
  if (!getcwd(current_directory, sizeof(current_directory))) {
#endif
    perror("Error: Could not determine the current project directory");
    return false;
  }

  size_t directory_length = strlen(current_directory);
  while (directory_length > 0 && is_path_separator(current_directory[directory_length - 1])) {
    current_directory[--directory_length] = '\0';
  }

  size_t name_start = directory_length;
  while (name_start > 0 && !is_path_separator(current_directory[name_start - 1])) {
    name_start--;
  }

  const char *name = current_directory + name_start;
  size_t name_length = directory_length - name_start;
  if (name_length == 0 || name_length >= buffer_size) {
    fprintf(stderr, "Error: Could not determine the project name from the current directory.\n");
    return false;
  }

  memcpy(project_name, name, name_length + 1);
  return true;
}

#ifdef _WIN32
static char *quote_windows_argument(const char *argument) {
  size_t argument_length = strlen(argument);
  if (argument_length > (SIZE_MAX - 3) / 2) {
    return nullptr;
  }

  char *quoted_argument = malloc(argument_length * 2 + 3);
  if (!quoted_argument) {
    return nullptr;
  }

  char *output = quoted_argument;
  *output++ = '"';
  size_t backslash_count = 0;
  for (const char *character = argument; *character != '\0'; ++character) {
    if (*character == '\\') {
      ++backslash_count;
      continue;
    }

    size_t escaped_backslashes = *character == '"' ? backslash_count * 2 + 1 : backslash_count;
    for (size_t i = 0; i < escaped_backslashes; ++i) {
      *output++ = '\\';
    }
    *output++ = *character;
    backslash_count = 0;
  }

  for (size_t i = 0; i < backslash_count * 2; ++i) {
    *output++ = '\\';
  }
  *output++ = '"';
  *output = '\0';
  return quoted_argument;
}
#endif

static int execute_program(char *path, run_argument_t *arguments) {
#ifdef _WIN32
  size_t argument_count = 0;
  while (arguments[argument_count]) {
    ++argument_count;
  }

  run_argument_t *quoted_arguments = calloc(argument_count + 1, sizeof(*quoted_arguments));
  if (!quoted_arguments) {
    fprintf(stderr, "Error: Could not allocate arguments for the compiled program.\n");
    return EXIT_FAILURE;
  }

  for (size_t i = 0; i < argument_count; ++i) {
    quoted_arguments[i] = quote_windows_argument(arguments[i]);
    if (!quoted_arguments[i]) {
      for (size_t j = 0; j < i; ++j) {
        free((void *)quoted_arguments[j]);
      }
      free(quoted_arguments);
      fprintf(stderr, "Error: Could not prepare arguments for the compiled program.\n");
      return EXIT_FAILURE;
    }
  }

  intptr_t status = _spawnv(_P_WAIT, path, quoted_arguments);
  int spawn_error = errno;
  for (size_t i = 0; i < argument_count; ++i) {
    free((void *)quoted_arguments[i]);
  }
  free(quoted_arguments);

  if (status == -1) {
    errno = spawn_error;
    perror("Error: Could not execute the compiled program");
    return EXIT_FAILURE;
  }

  if (status > INT_MAX) {
    fprintf(stderr, "Error: Program returned an exit status too large to represent.\n");
    return EXIT_FAILURE;
  }

  return (int)status;
#else
  pid_t child = fork();
  if (child == -1) {
    perror("Error: Could not start the compiled program");
    return EXIT_FAILURE;
  }

  if (child == 0) {
    execv(path, arguments);
    perror("Error: Could not execute the compiled program");
    _exit(EXIT_FAILURE);
  }

  int child_status = 0;
  pid_t waited;
  do {
    waited = waitpid(child, &child_status, 0);
  } while (waited == -1 && errno == EINTR);

  if (waited == -1) {
    perror("Error: Could not wait for the compiled program");
    return EXIT_FAILURE;
  }

  if (WIFEXITED(child_status)) {
    return WEXITSTATUS(child_status);
  }

  if (WIFSIGNALED(child_status)) {
    fprintf(stderr, "Error: Program terminated by signal %d.\n", WTERMSIG(child_status));
    return EXIT_FAILURE;
  }

  return EXIT_FAILURE;
#endif
}

static bool parse_run_options(int argc, char *argv[], bool *help_requested) {
  static const struct option long_opts[] = {
    { "help",  no_argument, nullptr, 'h' },
    { nullptr, 0,           nullptr, 0   }
  };

  *help_requested = false;
  optind = 1;
  opterr = 0;

  int opt = -1;
  while ((opt = getopt_long(argc, argv, "+h", long_opts, nullptr)) != -1) {
    switch (opt) {
      case 'h':
        *help_requested = true;
        return true;

      default:
        fprintf(stderr, "Error: Unknown option in run command.\n");
        return false;
    }
  }

  return true;
}

int handle_run_command(int argc, char *argv[]) {
  bool help_requested = false;
  if (!argv || argc < 1 || !parse_run_options(argc, argv, &help_requested)) {
    return EXIT_FAILURE;
  }

  if (help_requested) {
    print_run_command_help();
    return EXIT_SUCCESS;
  }

  char project_name[RUN_PATH_BUFFER_SIZE];
  if (!get_project_name(project_name, sizeof(project_name))) {
    return EXIT_FAILURE;
  }

  char executable_path[RUN_PATH_BUFFER_SIZE];
#ifdef _WIN32
  int path_length = snprintf(executable_path, sizeof(executable_path), "build\\%s.exe", project_name);
#else
  int path_length = snprintf(executable_path, sizeof(executable_path), "./build/%s", project_name);
#endif
  if (path_length < 0 || (size_t)path_length >= sizeof(executable_path)) {
    fprintf(stderr, "Error: Compiled executable path is too long.\n");
    return EXIT_FAILURE;
  }

  FILE *executable = fopen(executable_path, "rb");
  if (!executable) {
    fprintf(stderr, "Error: Compiled executable %s was not found. Run dgc build first.\n", executable_path);
    return EXIT_FAILURE;
  }

  if (fclose(executable) != 0) {
    fprintf(stderr, "Error: Could not verify the compiled executable.\n");
    return EXIT_FAILURE;
  }

  println("Running %s...", project_name);
  if (fflush(stdout) != 0) {
    fprintf(stderr, "Error: Could not flush output before running the program.\n");
    return EXIT_FAILURE;
  }

  size_t argument_count = (size_t)(argc - optind);
  run_argument_t *program_arguments = calloc(argument_count + 2, sizeof(*program_arguments));
  if (!program_arguments) {
    fprintf(stderr, "Error: Could not allocate arguments for the compiled program.\n");
    return EXIT_FAILURE;
  }

  program_arguments[0] = executable_path;
  for (size_t i = 0; i < argument_count; ++i) {
    program_arguments[i + 1] = argv[(size_t)optind + i];
  }

  int status = execute_program(executable_path, program_arguments);
  free(program_arguments);
  return status;
}

void print_run_command_help() {
  string_t cmd_name = string_from("run");
  const Command *cmd = command_find(&cmd_name);
  string_free(&cmd_name);

  const char *usage = cmd ? string_to_cstr(&cmd->usage) : "";
  const char *description = cmd ? string_to_cstr(&cmd->description) : "";

  println(BOLD("Usage:") " %s run %s", PROJECT_NAME, usage);
  println("");
  println(BOLD("Description:"));
  println("  %s", description);
  println("");
  println(BOLD("Options:"));
  println("  " COLOR_CYAN "-h, --help" COLOR_RESET "  Display this help message and exit");
  println("");
  println(BOLD("Examples:"));
  println("  %s run", PROJECT_NAME);
  println("  %s run -- argument1 argument2", PROJECT_NAME);
}
