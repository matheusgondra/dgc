#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "commands/run.h"
#include "helpers/test_helpers.h"
#include "suites.h"
#include "unity.h"

#ifndef DGC_TEST_RUN_PROGRAM
#error DGC_TEST_RUN_PROGRAM must point to the fake run executable
#endif

#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir(path, 0700)
#define TEST_RMDIR(path) rmdir(path)
#endif

static char generated_project_name[64];

static bool install_test_executable(void) {
  char build_directory[128];
  char executable_path[256];
  int build_path_length = snprintf(
    build_directory, sizeof(build_directory), "%s/build", generated_project_name
  );
  int executable_path_length = snprintf(
#ifdef _WIN32
    executable_path, sizeof(executable_path), "%s/%s.exe", build_directory, generated_project_name
#else
    executable_path, sizeof(executable_path), "%s/%s", build_directory, generated_project_name
#endif
  );
  if (build_path_length < 0 || (size_t)build_path_length >= sizeof(build_directory) ||
      executable_path_length < 0 || (size_t)executable_path_length >= sizeof(executable_path) ||
      TEST_MKDIR(build_directory) != 0) {
    return false;
  }

  FILE *source = fopen(DGC_TEST_RUN_PROGRAM, "rb");
  FILE *destination = source ? fopen(executable_path, "wb") : nullptr;
  if (!source || !destination) {
    if (source) {
      fclose(source);
    }
    if (destination) {
      fclose(destination);
    }
    return false;
  }

  unsigned char buffer[4096];
  size_t bytes_read = 0;
  bool copied = true;
  while ((bytes_read = fread(buffer, 1, sizeof(buffer), source)) > 0) {
    if (fwrite(buffer, 1, bytes_read, destination) != bytes_read) {
      copied = false;
      break;
    }
  }

  if (ferror(source)) {
    copied = false;
  }
  bool source_closed = fclose(source) == 0;
  bool destination_closed = fclose(destination) == 0;
  if (!source_closed || !destination_closed) {
    copied = false;
  }

#ifndef _WIN32
  if (copied && chmod(executable_path, 0700) != 0) {
    copied = false;
  }
#endif

  return copied;
}

static bool remove_test_executable(void) {
  char build_directory[128];
  char executable_path[256];
  int build_path_length = snprintf(
    build_directory, sizeof(build_directory), "%s/build", generated_project_name
  );
  int executable_path_length = snprintf(
#ifdef _WIN32
    executable_path, sizeof(executable_path), "%s/%s.exe", build_directory, generated_project_name
#else
    executable_path, sizeof(executable_path), "%s/%s", build_directory, generated_project_name
#endif
  );
  if (build_path_length < 0 || (size_t)build_path_length >= sizeof(build_directory) ||
      executable_path_length < 0 || (size_t)executable_path_length >= sizeof(executable_path)) {
    return false;
  }

  bool executable_removed = remove(executable_path) == 0 || errno == ENOENT;
  bool directory_removed = TEST_RMDIR(build_directory) == 0 || errno == ENOENT;
  return executable_removed && directory_removed;
}

static bool invoke_run_in_project(int argc, char *argv[], int *status) {
  char original_directory[1024];
  if (!status || !test_current_directory(original_directory, sizeof(original_directory))) {
    return false;
  }

  if (!test_change_directory(generated_project_name)) {
    return false;
  }

  *status = handle_run_command(argc, argv);
  return test_change_directory(original_directory);
}

static void test_run_command_help_option(void) {
  char *long_argv[] = { "run", "--help", nullptr };
  char *short_argv[] = { "run", "-h", nullptr };

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, handle_run_command(2, long_argv));
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, handle_run_command(2, short_argv));
}

static void test_run_command_reports_missing_executable(void) {
  char *argv[] = { "run", nullptr };
  int status = EXIT_SUCCESS;

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);

  bool invoked = invoke_run_in_project(1, argv, &status);

  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, status);
}

static void test_run_command_executes_project_and_returns_its_status(void) {
  char *argv[] = { "run", nullptr };
  int status = EXIT_FAILURE;

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(install_test_executable());

  bool invoked = invoke_run_in_project(1, argv, &status);

  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(23, status);
}

static void test_run_command_forwards_arguments_to_project(void) {
  char *arguments_argv[] = { "run", "first argument", "second", nullptr };
  char *options_argv[] = { "run", "--", "--literal", "argument with spaces", nullptr };
  int status = EXIT_FAILURE;

  bool generated = test_create_test_project(generated_project_name);
  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(install_test_executable());

  bool invoked = invoke_run_in_project(3, arguments_argv, &status);

  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(43, status);

  invoked = invoke_run_in_project(4, options_argv, &status);

  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(42, status);
}

static void test_run_command_rejects_invalid_arguments(void) {
  char *unknown_option_argv[] = { "run", "--unknown", nullptr };

  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, handle_run_command(2, unknown_option_argv));
}

void cleanup_run_command_test_files(void) {
  if (!test_project_name_init(generated_project_name, sizeof(generated_project_name), "dgc_run_command_test")) {
    TEST_FAIL_MESSAGE("Could not create the run-command test project name");
  }

  TEST_ASSERT_TRUE_MESSAGE(
    remove_test_executable(), "Could not remove run-command test executable"
  );
  TEST_ASSERT_TRUE_MESSAGE(
    test_project_cleanup(generated_project_name), "Could not remove run-command test project files"
  );
}

void run_run_command_tests(void) {
  RUN_TEST(test_run_command_help_option);
  RUN_TEST(test_run_command_reports_missing_executable);
  RUN_TEST(test_run_command_executes_project_and_returns_its_status);
  RUN_TEST(test_run_command_forwards_arguments_to_project);
  RUN_TEST(test_run_command_rejects_invalid_arguments);
}
