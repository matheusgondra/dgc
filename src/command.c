#include "command.h"
#include <string.h>
#include "commands/add.h"
#include "commands/build.h"
#include "commands/completion.h"
#include "commands/new.h"
#include "commands/run.h"
#include "dgc/string.h"

constexpr size_t COMMAND_COUNT = 5;
static Command commands[COMMAND_COUNT];
static bool commands_initialized = false;

static void ensure_commands_initialized() {
  if (commands_initialized) {
    return;
  }

  commands[0] = (Command){
    .name = string_from("new"),
    .description = string_from("Create a new C23 project"),
    .usage = string_from("[options] <project_name>"),
    .handler = handle_new_command,
    .help_handler = print_new_command_help,
  };
  commands[1] = (Command){
    .name = string_from("add"),
    .description = string_from("Add a dependency to the project"),
    .usage = string_from("[options] <dependency>"),
    .handler = handle_add_command,
    .help_handler = print_add_command_help,
  };
  commands[2] = (Command){
    .name = string_from("build"),
    .description = string_from("Build the project using CMake"),
    .usage = string_from("[--preset gcc|clang]"),
    .handler = handle_build_command,
    .help_handler = print_build_command_help,
  };
  commands[3] = (Command){
    .name = string_from("run"),
    .description = string_from("Run the compiled project executable"),
    .usage = string_from("[options] [--] [<args>...]"),
    .handler = handle_run_command,
    .help_handler = print_run_command_help,
  };
  commands[4] = (Command){
    .name = string_from("completion"),
    .description = string_from("Generate shell completion scripts"),
    .usage = string_from("bash"),
    .handler = handle_completion_command,
    .help_handler = print_completion_command_help,
  };

  commands_initialized = true;
}

void command_shutdown() {
  if (!commands_initialized) {
    return;
  }

  for (size_t i = 0; i < COMMAND_COUNT; ++i) {
    Command *command = &commands[i];
    string_free(&command->name);
    string_free(&command->description);
    string_free(&command->usage);
  }

  commands_initialized = false;
}

const Command *command_find(const string_t *name) {
  if (string_is_empty(name)) {
    return nullptr;
  }

  ensure_commands_initialized();

  for (size_t i = 0; i < COMMAND_COUNT; ++i) {
    if (string_equals(name, &commands[i].name)) {
      return &commands[i];
    }
  }

  return nullptr;
}

const Command *command_all(size_t *out_count) {
  ensure_commands_initialized();

  if (out_count) {
    *out_count = COMMAND_COUNT;
  }

  return commands;
}