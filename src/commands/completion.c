#include "commands/completion.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include "colors.h"
#include "command.h"
#include "dgc/string.h"
#include "utils.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

typedef struct {
  bool help_requested;
  string_t shell;
} CompletionOptions;

static constexpr char template_bash_completion[] = {
#embed "../templates/scripts/completion-bash.template"
  ,
  0
};

static void completion_options_free(CompletionOptions *opts) {
  if (opts) {
    string_free(&opts->shell);
    *opts = (CompletionOptions){};
  }
}

static bool parse_completion_options(int argc, char *argv[], CompletionOptions *opts) {
  static const struct option long_opts[] = {
    { "help",  no_argument, nullptr, 'h' },
    { nullptr, 0,           nullptr, 0   },
  };
  *opts = (CompletionOptions){ .help_requested = false, .shell = STRING_EMPTY };

  optind = 1;
  opterr = 0;

  int opt = -1;
  while ((opt = getopt_long(argc, argv, "+h", long_opts, nullptr)) != -1) {
    switch (opt) {
      case 'h':
        opts->help_requested = true;
        return true;
      default:
        fprintf(stderr, "Error: Unknown option in completion command.\n");
        return false;
    }
  }

  if (argc - optind != 1) {
    fprintf(stderr, "Error: Missing or unexpected <shell> argument.\n");
    return false;
  }

  opts->shell = string_from(argv[optind]);

  return true;
}

static bool is_valid_shell(const string_t *shell) {
  return string_equals_cstr(shell, "bash");
}

int handle_completion_command(int argc, char *argv[]) {
  if (!argv || argc < 1) {
    return EXIT_FAILURE;
  }

  CompletionOptions opts = {};

  bool result = parse_completion_options(argc, argv, &opts);
  if (!result) {
    completion_options_free(&opts);
    return EXIT_FAILURE;
  }

  if (opts.help_requested) {
    print_completion_command_help();
    completion_options_free(&opts);
    return EXIT_SUCCESS;
  }

  if (!is_valid_shell(&opts.shell)) {
    fprintf(stderr, "Error: Unsupported shell '%s'. Only 'bash' is supported.\n", opts.shell.chars);
    completion_options_free(&opts);
    return EXIT_FAILURE;
  }

#ifdef _WIN32
  if (_setmode(_fileno(stdout), _O_BINARY) == -1) {
    fprintf(stderr, "Error: Could not configure stdout for shell script output.\n");
    completion_options_free(&opts);
    return EXIT_FAILURE;
  }
#endif

  size_t script_size = sizeof(template_bash_completion) - 1;
  size_t bytes_written = fwrite(template_bash_completion, 1, script_size, stdout);
  int flush_status = fflush(stdout);

  if (bytes_written != script_size || flush_status != 0) {
    fprintf(stderr, "Error: Could not write the Bash completion script.\n");
    completion_options_free(&opts);
    return EXIT_FAILURE;
  }

  completion_options_free(&opts);
  return EXIT_SUCCESS;
}

void print_completion_command_help() {
  string_t cmd_name = string_from("completion");
  const Command *cmd = command_find(&cmd_name);
  string_free(&cmd_name);

  const char *usage = cmd ? cmd->usage.chars : "";
  const char *description = cmd ? cmd->description.chars : "";

  println(BOLD("Usage:") " %s completion %s", PROJECT_NAME, usage);
  println("");
  println(BOLD("Description:"));
  println("  %s", description);
  println("");
  println(BOLD("Options:"));
  println(COLORIZE(COLOR_CYAN, "  -h, --help") "  Display this help message and exit");
  println("");
  println(BOLD("Examples:"));
  println("  %s completion bash", PROJECT_NAME);
}