#include "commands/new.h"
#include "suites.h"
#include "helpers/test_helpers.h"
#include "unity.h"
#include <stdlib.h>

static char generated_project_name[64];

static void test_new_command_generates_project(void) {
  char *argv[] = {"new", generated_project_name, nullptr};

  int status = handle_new_command(2, argv);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, status);
  TEST_ASSERT_TRUE(test_project_file_exists(generated_project_name,
                                            "CMakeLists.txt"));
  TEST_ASSERT_TRUE(
      test_project_file_exists(generated_project_name, "src/main.c"));
}

static void test_new_command_generates_string_api(void) {
  char *argv[] = {"new", "--string", generated_project_name, nullptr};

  int status = handle_new_command(3, argv);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, status);
  TEST_ASSERT_TRUE(test_project_file_exists(generated_project_name,
                                            "include/dgc/string.h"));
  TEST_ASSERT_TRUE(
      test_project_file_exists(generated_project_name, "src/dgc/string.c"));
  TEST_ASSERT_TRUE(test_project_file_contains(
      generated_project_name, "CMakeLists.txt", "src/dgc/string.c"));
}

static void test_new_command_force_option(void) {
  char *initial_argv[] = {"new", generated_project_name, nullptr};
  char *repeated_argv[] = {"new", generated_project_name, nullptr};
  char *force_argv[] = {"new", "--force", generated_project_name, nullptr};
  char *short_force_argv[] = {"new", "-f", generated_project_name, nullptr};

  int initial_status = handle_new_command(2, initial_argv);
  int repeated_status = handle_new_command(2, repeated_argv);
  int force_status = handle_new_command(3, force_argv);
  int short_force_status = handle_new_command(3, short_force_argv);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, initial_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, repeated_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, force_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, short_force_status);
}

static void test_new_command_help_option(void) {
  char *long_argv[] = {"new", "--help", nullptr};
  char *short_argv[] = {"new", "-h", nullptr};

  int long_status = handle_new_command(2, long_argv);
  int short_status = handle_new_command(2, short_argv);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, long_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, short_status);
  TEST_ASSERT_FALSE(
      test_project_file_exists(generated_project_name, "CMakeLists.txt"));
}

static void test_new_command_rejects_invalid_arguments(void) {
  char *unknown_option_argv[] = {"new", "--unknown", generated_project_name,
                                 nullptr};
  char *missing_name_argv[] = {"new", nullptr};
  char *extra_names_argv[] = {"new", "first_project", "second_project",
                              nullptr};

  int unknown_option_status = handle_new_command(3, unknown_option_argv);
  int missing_name_status = handle_new_command(1, missing_name_argv);
  int extra_names_status = handle_new_command(3, extra_names_argv);

  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, unknown_option_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, missing_name_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, extra_names_status);
  TEST_ASSERT_FALSE(
      test_project_file_exists(generated_project_name, "CMakeLists.txt"));
}

void cleanup_new_command_test_files(void) {
  if (!test_project_name_init(generated_project_name,
                              sizeof(generated_project_name),
                              "dgc_new_command_test")) {
    TEST_FAIL_MESSAGE("Could not create the new-command test project name");
  }

  TEST_ASSERT_TRUE_MESSAGE(test_project_cleanup(generated_project_name),
                           "Could not remove new-command test project files");
}

void run_new_command_tests(void) {
  RUN_TEST(test_new_command_generates_project);
  RUN_TEST(test_new_command_generates_string_api);
  RUN_TEST(test_new_command_force_option);
  RUN_TEST(test_new_command_help_option);
  RUN_TEST(test_new_command_rejects_invalid_arguments);
}
