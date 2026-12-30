#include "command.h"
#include "suites.h"
#include "unity.h"

static void test_command_find_returns_new_command(void) {
  string_t name = string_from("new");
  const Command *command = command_find(&name);
  string_free(&name);

  TEST_ASSERT_NOT_NULL(command);
  TEST_ASSERT_EQUAL_STRING("new", command->name.chars);
  TEST_ASSERT_EQUAL_STRING("Create a new C23 project", command->description.chars);
  TEST_ASSERT_EQUAL_STRING("[options] <project_name>", command->usage.chars);
  TEST_ASSERT_TRUE(command->handler != nullptr);
  TEST_ASSERT_TRUE(command->help_handler != nullptr);
}

static void test_command_find_returns_add_command(void) {
  string_t name = string_from("add");
  const Command *command = command_find(&name);
  string_free(&name);

  TEST_ASSERT_NOT_NULL(command);
  TEST_ASSERT_EQUAL_STRING("add", command->name.chars);
  TEST_ASSERT_EQUAL_STRING("Add a dependency to the project", command->description.chars);
  TEST_ASSERT_EQUAL_STRING("[options] <dependency>", command->usage.chars);
  TEST_ASSERT_TRUE(command->handler != nullptr);
  TEST_ASSERT_TRUE(command->help_handler != nullptr);
}

static void test_command_find_returns_build_command(void) {
  string_t name = string_from("build");
  const Command *command = command_find(&name);
  string_free(&name);

  TEST_ASSERT_NOT_NULL(command);
  TEST_ASSERT_EQUAL_STRING("build", command->name.chars);
  TEST_ASSERT_EQUAL_STRING("Build the project using CMake", command->description.chars);
  TEST_ASSERT_EQUAL_STRING("[--preset gcc|clang]", command->usage.chars);
  TEST_ASSERT_TRUE(command->handler != nullptr);
  TEST_ASSERT_TRUE(command->help_handler != nullptr);
}

static void test_command_find_returns_run_command(void) {
  string_t name = string_from("run");
  const Command *command = command_find(&name);
  string_free(&name);

  TEST_ASSERT_NOT_NULL(command);
  TEST_ASSERT_EQUAL_STRING("run", command->name.chars);
  TEST_ASSERT_EQUAL_STRING("Run the compiled project executable", command->description.chars);
  TEST_ASSERT_EQUAL_STRING("[options] [--] [<args>...]", command->usage.chars);
  TEST_ASSERT_TRUE(command->handler != nullptr);
  TEST_ASSERT_TRUE(command->help_handler != nullptr);
}

static void test_command_find_returns_completion_command(void) {
  string_t name = string_from("completion");
  const Command *command = command_find(&name);
  string_free(&name);

  TEST_ASSERT_NOT_NULL(command);
  TEST_ASSERT_EQUAL_STRING("completion", command->name.chars);
  TEST_ASSERT_EQUAL_STRING("Generate shell completion scripts", command->description.chars);
  TEST_ASSERT_EQUAL_STRING("bash", command->usage.chars);
  TEST_ASSERT_TRUE(command->handler != nullptr);
  TEST_ASSERT_TRUE(command->help_handler != nullptr);
}

static void test_command_find_rejects_empty_or_unknown_names(void) {
  string_t unknown_name = string_from("missing");
  string_t empty_name = string_from("");

  const Command *unknown_command = command_find(&unknown_name);
  const Command *empty_command = command_find(&empty_name);
  const Command *null_command = command_find(nullptr);

  string_free(&unknown_name);
  string_free(&empty_name);

  TEST_ASSERT_NULL(unknown_command);
  TEST_ASSERT_NULL(empty_command);
  TEST_ASSERT_NULL(null_command);
}

static void test_command_all_returns_registry(void) {
  size_t count = 0;
  const Command *commands = command_all(&count);
  const Command *commands_without_count = command_all(nullptr);

  TEST_ASSERT_NOT_NULL(commands);
  TEST_ASSERT_EQUAL_size_t(5u, count);

  TEST_ASSERT_EQUAL_STRING("new", commands[0].name.chars);
  TEST_ASSERT_EQUAL_STRING("add", commands[1].name.chars);
  TEST_ASSERT_EQUAL_STRING("build", commands[2].name.chars);
  TEST_ASSERT_EQUAL_STRING("run", commands[3].name.chars);
  TEST_ASSERT_EQUAL_STRING("completion", commands[4].name.chars);

  for (size_t i = 0; i < count; i++) {
    TEST_ASSERT_TRUE(commands[i].handler != nullptr);
    TEST_ASSERT_TRUE(commands[i].help_handler != nullptr);
  }

  TEST_ASSERT_EQUAL_PTR(commands, commands_without_count);
}

static void test_command_shutdown_is_idempotent_and_reinitializes(void) {
  string_t name = string_from("new");
  const Command *before_shutdown = command_find(&name);
  bool found_before_shutdown = before_shutdown != nullptr;

  command_shutdown();
  command_shutdown();

  const Command *after_shutdown = command_find(&name);
  bool reinitialized = after_shutdown && string_equals_cstr(&after_shutdown->name, "new");
  string_free(&name);

  TEST_ASSERT_TRUE(found_before_shutdown);
  TEST_ASSERT_TRUE(reinitialized);
}

void run_command_tests(void) {
  RUN_TEST(test_command_find_returns_new_command);
  RUN_TEST(test_command_find_returns_add_command);
  RUN_TEST(test_command_find_returns_build_command);
  RUN_TEST(test_command_find_returns_run_command);
  RUN_TEST(test_command_find_returns_completion_command);
  RUN_TEST(test_command_find_rejects_empty_or_unknown_names);
  RUN_TEST(test_command_all_returns_registry);
  RUN_TEST(test_command_shutdown_is_idempotent_and_reinitializes);
  command_shutdown();
}
