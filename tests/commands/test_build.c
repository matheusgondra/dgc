#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands/build.h"
#include "helpers/test_helpers.h"
#include "suites.h"
#include "unity.h"

#ifndef DGC_TEST_CMAKE_DIR
#error DGC_TEST_CMAKE_DIR must point to the fake CMake executable directory
#endif

static char generated_project_name[64];

static bool invoke_build_in_project(int argc, char *argv[], int *status) {
  char original_directory[1024];
  if (!status || !test_current_directory(original_directory, sizeof(original_directory))) {
    return false;
  }

  if (!test_change_directory(generated_project_name)) {
    return false;
  }

  *status = handle_build_command(argc, argv);
  return test_change_directory(original_directory);
}

static bool set_path(const char *path) {
#ifdef _WIN32
  return _putenv_s("PATH", path) == 0;
#else
  return setenv("PATH", path, 1) == 0;
#endif
}

static bool restore_path(bool path_was_set, const char *original_path) {
  if (path_was_set) {
    return set_path(original_path);
  }

#ifdef _WIN32
  return _putenv_s("PATH", "") == 0;
#else
  return unsetenv("PATH") == 0;
#endif
}

static bool invoke_build_with_fake_cmake(int argc, char *argv[], int *status) {
  const char *current_path = getenv("PATH");
  bool path_was_set = current_path != nullptr;
  size_t original_path_length = path_was_set ? strlen(current_path) : 0;
  char *original_path = nullptr;

  if (path_was_set) {
    original_path = malloc(original_path_length + 1);
    if (!original_path) {
      return false;
    }
    memcpy(original_path, current_path, original_path_length + 1);
  }

  size_t fake_directory_length = strlen(DGC_TEST_CMAKE_DIR);
  if (fake_directory_length > SIZE_MAX - original_path_length - 2) {
    free(original_path);
    return false;
  }

  size_t new_path_size = fake_directory_length + original_path_length + 2;
  char *new_path = malloc(new_path_size);
  if (!new_path) {
    free(original_path);
    return false;
  }

#ifdef _WIN32
  const char path_separator = ';';
#else
  const char path_separator = ':';
#endif

  int path_length = snprintf(
    new_path,
    new_path_size,
    path_was_set ? "%s%c%s" : "%s",
    DGC_TEST_CMAKE_DIR,
    path_separator,
    path_was_set ? original_path : ""
  );
  bool path_valid = path_length >= 0 && (size_t)path_length < new_path_size;
  bool path_updated = path_valid && set_path(new_path);
  free(new_path);

  bool invoked = path_updated && invoke_build_in_project(argc, argv, status);
  bool path_restored = restore_path(path_was_set, original_path);
  free(original_path);
  return invoked && path_restored;
}

static bool command_log_matches(const char *const expected_commands[], size_t expected_count) {
  char log_path[128];
  int path_length = snprintf(log_path, sizeof(log_path), "%s/dgc-build-test.log", generated_project_name);
  if (path_length < 0 || (size_t)path_length >= sizeof(log_path)) {
    return false;
  }

  FILE *log = fopen(log_path, "r");
  if (!log) {
    return false;
  }

  bool matches = true;
  char line[64];
  for (size_t i = 0; i < expected_count; ++i) {
    if (!fgets(line, sizeof(line), log) || strcmp(line, expected_commands[i]) != 0) {
      matches = false;
      break;
    }
  }

  if (matches && fgets(line, sizeof(line), log)) {
    matches = false;
  }

  bool read_failed = ferror(log) != 0;
  bool close_failed = fclose(log) != 0;
  return matches && !read_failed && !close_failed;
}

static bool remove_build_test_file(const char *filename) {
  char path[128];
  int path_length = snprintf(path, sizeof(path), "%s/%s", generated_project_name, filename);
  if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
    return false;
  }

  return remove(path) == 0 || errno == ENOENT;
}

static void test_build_command_help_option(void) {
  char *long_argv[] = { "build", "--help", nullptr };
  char *short_argv[] = { "build", "-h", nullptr };

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, handle_build_command(2, long_argv));
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, handle_build_command(2, short_argv));
}

static void test_build_command_reports_missing_presets_file(void) {
  char preset_path[128];
  int path_length = snprintf(preset_path, sizeof(preset_path), "%s/CMakePresets.json", generated_project_name);

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool path_valid = path_length >= 0 && (size_t)path_length < sizeof(preset_path);
  TEST_ASSERT_TRUE(path_valid);

  bool preset_removed = generated && path_valid && remove(preset_path) == 0;
  TEST_ASSERT_TRUE(preset_removed);

  char *argv[] = { "build", nullptr };
  int status = EXIT_SUCCESS;
  bool invoked = preset_removed && invoke_build_in_project(1, argv, &status);

  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, status);
}

static void test_build_command_runs_default_gcc_preset(void) {
  char *argv[] = { "build", nullptr };
  const char *expected_commands[] = { "configure gcc\n", "build gcc\n" };
  int status = EXIT_FAILURE;

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool invoked = invoke_build_with_fake_cmake(1, argv, &status);
  TEST_ASSERT_TRUE(invoked);

  bool commands_match = command_log_matches(expected_commands, 2);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, status);
  TEST_ASSERT_TRUE(commands_match);
}

static void test_build_command_runs_clang_preset(void) {
  char *argv[] = { "build", "--preset", "clang", nullptr };
  const char *expected_commands[] = { "configure clang\n", "build clang\n" };
  int status = EXIT_FAILURE;

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool invoked = invoke_build_with_fake_cmake(3, argv, &status);
  TEST_ASSERT_TRUE(invoked);

  bool commands_match = command_log_matches(expected_commands, 2);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, status);
  TEST_ASSERT_TRUE(commands_match);
}

static void test_build_command_stops_after_configure_failure(void) {
  char *argv[] = { "build", nullptr };
  const char *expected_commands[] = { "configure gcc\n" };
  int status = EXIT_SUCCESS;
  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool marker_written = test_project_file_write(generated_project_name, "dgc-build-fail-configure", "fail");
  TEST_ASSERT_TRUE(marker_written);
  bool invoked = invoke_build_with_fake_cmake(1, argv, &status);
  TEST_ASSERT_TRUE(invoked);

  bool commands_match = command_log_matches(expected_commands, 1);

  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, status);
  TEST_ASSERT_TRUE(commands_match);
}

static void test_build_command_reports_build_failure(void) {
  char *argv[] = { "build", "--preset", "clang", nullptr };
  const char *expected_commands[] = { "configure clang\n", "build clang\n" };
  int status = EXIT_SUCCESS;
  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool marker_written = test_project_file_write(generated_project_name, "dgc-build-fail-build", "fail");
  TEST_ASSERT_TRUE(marker_written);

  bool invoked = invoke_build_with_fake_cmake(3, argv, &status);
  TEST_ASSERT_TRUE(invoked);

  bool commands_match = command_log_matches(expected_commands, 2);

  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, status);
  TEST_ASSERT_TRUE(commands_match);
}

static void test_build_command_rejects_invalid_arguments(void) {
  char *unsupported_preset_argv[] = { "build", "--preset", "ninja", nullptr };
  char *missing_preset_argv[] = { "build", "--preset", nullptr };
  char *unknown_option_argv[] = { "build", "--unknown", nullptr };
  char *unexpected_argument_argv[] = { "build", "gcc", nullptr };

  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, handle_build_command(3, unsupported_preset_argv));
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, handle_build_command(2, missing_preset_argv));
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, handle_build_command(2, unknown_option_argv));
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, handle_build_command(2, unexpected_argument_argv));
}

void cleanup_build_command_test_files(void) {
  if (!test_project_name_init(generated_project_name, sizeof(generated_project_name), "dgc_build_command_test")) {
    TEST_FAIL_MESSAGE("Could not create the build-command test project name");
  }

  TEST_ASSERT_TRUE_MESSAGE(
    remove_build_test_file("dgc-build-test.log") && remove_build_test_file("dgc-build-fail-configure") &&
      remove_build_test_file("dgc-build-fail-build"),
    "Could not remove build-command test log or failure markers"
  );
  TEST_ASSERT_TRUE_MESSAGE(
    test_project_cleanup(generated_project_name), "Could not remove build-command test project files"
  );
}

void run_build_command_tests(void) {
  RUN_TEST(test_build_command_help_option);
  RUN_TEST(test_build_command_reports_missing_presets_file);
  RUN_TEST(test_build_command_runs_default_gcc_preset);
  RUN_TEST(test_build_command_runs_clang_preset);
  RUN_TEST(test_build_command_stops_after_configure_failure);
  RUN_TEST(test_build_command_reports_build_failure);
  RUN_TEST(test_build_command_rejects_invalid_arguments);
}
