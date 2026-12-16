#include "commands/add.h"
#include "helpers/test_helpers.h"
#include "project_generator.h"
#include "suites.h"
#include "unity.h"
#include <stdlib.h>

static char generated_project_name[64];

static bool create_test_project(void) {
  string_t name = string_from(generated_project_name);
  ProjectOptions options = {.force = false, .with_string_api = false};
  bool generated = generate_project(&name, options);
  string_free(&name);
  return generated;
}

static bool invoke_add_in_project(int argc, char *argv[], int *status) {
  char original_directory[1024];
  if (!status ||
      !test_current_directory(original_directory, sizeof(original_directory))) {
    return false;
  }

  if (!test_change_directory(generated_project_name)) {
    return false;
  }

  *status = handle_add_command(argc, argv);
  return test_change_directory(original_directory);
}

static void test_add_curl_updates_project_and_is_idempotent(void) {
  char *argv[] = {"add", "curl", nullptr};
  int first_status = EXIT_FAILURE;
  int second_status = EXIT_FAILURE;
  bool generated = create_test_project();
  bool first_invoked =
      generated && invoke_add_in_project(2, argv, &first_status);
  bool second_invoked =
      first_invoked && invoke_add_in_project(2, argv, &second_status);
  size_t package_line_count = 0;
  size_t link_line_count = 0;
  size_t curl_dependency_count = 0;
  bool package_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt", "find_package(CURL REQUIRED)",
      &package_line_count);
  bool link_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "target_link_libraries(${PROJECT_NAME} PRIVATE CURL::libcurl)",
      &link_line_count);
  bool dependency_count_read = test_project_file_count_occurrences(
      generated_project_name, "vcpkg.json", "\"curl\"", &curl_dependency_count);

  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(first_invoked);
  TEST_ASSERT_TRUE(second_invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, first_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, second_status);
  TEST_ASSERT_TRUE(package_count_read);
  TEST_ASSERT_TRUE(link_count_read);
  TEST_ASSERT_TRUE(dependency_count_read);
  TEST_ASSERT_EQUAL_size_t(1u, package_line_count);
  TEST_ASSERT_EQUAL_size_t(1u, link_line_count);
  TEST_ASSERT_EQUAL_size_t(1u, curl_dependency_count);
}

static void test_add_rejects_unsupported_dependency(void) {
  char *argv[] = {"add", "openssl", nullptr};
  int status = EXIT_SUCCESS;
  bool generated = create_test_project();
  bool invoked = generated && invoke_add_in_project(2, argv, &status);

  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, status);
  TEST_ASSERT_FALSE(test_project_file_contains(
      generated_project_name, "CMakeLists.txt", "find_package(CURL REQUIRED)"));
  TEST_ASSERT_FALSE(test_project_file_contains(generated_project_name,
                                               "vcpkg.json", "\"curl\""));
}

static void test_add_curl_preserves_existing_vcpkg_dependencies(void) {
  char *argv[] = {"add", "curl", nullptr};
  int status = EXIT_FAILURE;
  bool generated = create_test_project();
  bool manifest_written =
      generated &&
      test_project_file_write(generated_project_name, "vcpkg.json",
                              "{\n    \"dependencies\": [\"fmt\"]\n}\n");
  bool invoked = manifest_written && invoke_add_in_project(2, argv, &status);

  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(manifest_written);
  TEST_ASSERT_TRUE(invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, status);
  TEST_ASSERT_TRUE(test_project_file_contains(generated_project_name,
                                              "vcpkg.json", "\"fmt\""));
  TEST_ASSERT_TRUE(test_project_file_contains(generated_project_name,
                                              "vcpkg.json", "\"curl\""));
}

static void test_add_sqlite_updates_project_and_is_idempotent(void) {
  char *curl_argv[] = {"add", "curl", nullptr};
  char *sqlite_argv[] = {"add", "sqlite", nullptr};
  int curl_status = EXIT_FAILURE;
  int first_sqlite_status = EXIT_FAILURE;
  int second_sqlite_status = EXIT_FAILURE;
  bool generated = create_test_project();
  bool curl_invoked =
      generated && invoke_add_in_project(2, curl_argv, &curl_status);
  bool first_sqlite_invoked =
      curl_invoked &&
      invoke_add_in_project(2, sqlite_argv, &first_sqlite_status);
  bool second_sqlite_invoked =
      first_sqlite_invoked &&
      invoke_add_in_project(2, sqlite_argv, &second_sqlite_status);
  size_t sqlite_package_count = 0;
  size_t sqlite_link_count = 0;
  size_t sqlite_dependency_count = 0;
  size_t curl_dependency_count = 0;
  bool sqlite_package_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "find_package(unofficial-sqlite3 CONFIG REQUIRED)",
      &sqlite_package_count);
  bool sqlite_link_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "target_link_libraries(${PROJECT_NAME} PRIVATE "
      "unofficial::sqlite3::sqlite3)",
      &sqlite_link_count);
  bool sqlite_dependency_count_read = test_project_file_count_occurrences(
      generated_project_name, "vcpkg.json", "\"sqlite3\"",
      &sqlite_dependency_count);
  bool curl_dependency_count_read = test_project_file_count_occurrences(
      generated_project_name, "vcpkg.json", "\"curl\"", &curl_dependency_count);

  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(curl_invoked);
  TEST_ASSERT_TRUE(first_sqlite_invoked);
  TEST_ASSERT_TRUE(second_sqlite_invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, curl_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, first_sqlite_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, second_sqlite_status);
  TEST_ASSERT_TRUE(sqlite_package_count_read);
  TEST_ASSERT_TRUE(sqlite_link_count_read);
  TEST_ASSERT_TRUE(sqlite_dependency_count_read);
  TEST_ASSERT_TRUE(curl_dependency_count_read);
  TEST_ASSERT_EQUAL_size_t(1u, sqlite_package_count);
  TEST_ASSERT_EQUAL_size_t(1u, sqlite_link_count);
  TEST_ASSERT_EQUAL_size_t(1u, sqlite_dependency_count);
  TEST_ASSERT_EQUAL_size_t(1u, curl_dependency_count);
}

static void test_add_postgres_updates_project_and_is_idempotent(void) {
  char *argv[] = {"add", "postgres", nullptr};

  int first_status = EXIT_FAILURE;
  int second_status = EXIT_FAILURE;

  bool generated = create_test_project();
  bool first_invoked =
      generated && invoke_add_in_project(2, argv, &first_status);
  bool second_invoked =
      first_invoked && invoke_add_in_project(2, argv, &second_status);

  size_t package_count = 0;
  size_t link_count = 0;
  size_t dependency_count = 0;
  bool package_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "find_package(PostgreSQL REQUIRED)", &package_count);
  bool link_count_read = test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "target_link_libraries(${PROJECT_NAME} PRIVATE PostgreSQL::PostgreSQL)",
      &link_count);
  bool dependency_count_read = test_project_file_count_occurrences(
      generated_project_name, "vcpkg.json", "\"libpq\"", &dependency_count);

  TEST_ASSERT_TRUE(generated);
  TEST_ASSERT_TRUE(first_invoked);
  TEST_ASSERT_TRUE(second_invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, first_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, second_status);
  TEST_ASSERT_TRUE(package_count_read);
  TEST_ASSERT_TRUE(link_count_read);
  TEST_ASSERT_TRUE(dependency_count_read);
  TEST_ASSERT_EQUAL_size_t(1u, package_count);
  TEST_ASSERT_EQUAL_size_t(1u, link_count);
  TEST_ASSERT_EQUAL_size_t(1u, dependency_count);
}

static void test_add_sdl_updates_project_and_is_idempotent(void) {
  char *argv[] = {"add", "sdl", nullptr};

  int first_status = EXIT_FAILURE;
  int second_status = EXIT_FAILURE;

  bool generated = create_test_project();

  TEST_ASSERT_TRUE(generated);

  bool first_invoked =
      generated && invoke_add_in_project(2, argv, &first_status);
  bool second_invoked =
      first_invoked && invoke_add_in_project(2, argv, &second_status);

  TEST_ASSERT_TRUE(first_invoked);
  TEST_ASSERT_TRUE(second_invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, first_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, second_status);

  size_t package_count = 0;
  size_t link_count = 0;
  size_t dependency_count = 0;

  test_project_file_count_occurrences(generated_project_name, "CMakeLists.txt",
                                      "find_package(SDL3 CONFIG REQUIRED)",
                                      &package_count);
  test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "target_link_libraries(${PROJECT_NAME} PRIVATE SDL3::SDL3)", &link_count);
  test_project_file_count_occurrences(generated_project_name, "vcpkg.json",
                                      "\"sdl3\"", &dependency_count);

  TEST_ASSERT_EQUAL_size_t(1u, package_count);
  TEST_ASSERT_EQUAL_size_t(1u, link_count);
  TEST_ASSERT_EQUAL_size_t(1u, dependency_count);
}

static void test_add_cjson_updates_project_and_is_idempotent(void) {
  char *argv[] = {"add", "cjson", nullptr};

  int first_status = EXIT_FAILURE;
  int second_status = EXIT_FAILURE;

  bool generated = create_test_project();

  TEST_ASSERT_TRUE(generated);

  bool first_invoked =
      generated && invoke_add_in_project(2, argv, &first_status);
  bool second_invoked =
      first_invoked && invoke_add_in_project(2, argv, &second_status);

  TEST_ASSERT_TRUE(first_invoked);
  TEST_ASSERT_TRUE(second_invoked);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, first_status);
  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, second_status);

  size_t package_count = 0;
  size_t link_count = 0;
  size_t dependency_count = 0;

  test_project_file_count_occurrences(generated_project_name, "CMakeLists.txt",
                                      "find_package(cJSON CONFIG REQUIRED)",
                                      &package_count);
  test_project_file_count_occurrences(
      generated_project_name, "CMakeLists.txt",
      "target_link_libraries(${PROJECT_NAME} PRIVATE cjson)", &link_count);
  test_project_file_count_occurrences(generated_project_name, "vcpkg.json",
                                      "\"cjson\"", &dependency_count);

  TEST_ASSERT_EQUAL_size_t(1u, package_count);
  TEST_ASSERT_EQUAL_size_t(1u, link_count);
  TEST_ASSERT_EQUAL_size_t(1u, dependency_count);
}

static void test_add_help_and_invalid_arguments(void) {
  char *help_argv[] = {"add", "--help", nullptr};
  char *unknown_argv[] = {"add", "unknown", nullptr};
  char *missing_argv[] = {"add", nullptr};
  char *extra_argv[] = {"add", "curl", "openssl", nullptr};
  int help_status = handle_add_command(2, help_argv);
  int unknown_status = handle_add_command(2, unknown_argv);
  int missing_status = handle_add_command(1, missing_argv);
  int extra_status = handle_add_command(3, extra_argv);

  TEST_ASSERT_EQUAL_INT(EXIT_SUCCESS, help_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, unknown_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, missing_status);
  TEST_ASSERT_EQUAL_INT(EXIT_FAILURE, extra_status);
}

void cleanup_add_command_test_files(void) {
  if (!test_project_name_init(generated_project_name,
                              sizeof(generated_project_name),
                              "dgc_add_command_test")) {
    TEST_FAIL_MESSAGE("Could not create the add-command test project name");
  }

  TEST_ASSERT_TRUE_MESSAGE(test_project_cleanup(generated_project_name),
                           "Could not remove add-command test project files");
}

void run_add_command_tests(void) {
  RUN_TEST(test_add_curl_updates_project_and_is_idempotent);
  RUN_TEST(test_add_curl_preserves_existing_vcpkg_dependencies);
  RUN_TEST(test_add_sqlite_updates_project_and_is_idempotent);
  RUN_TEST(test_add_postgres_updates_project_and_is_idempotent);
  RUN_TEST(test_add_cjson_updates_project_and_is_idempotent);
  RUN_TEST(test_add_rejects_unsupported_dependency);
  RUN_TEST(test_add_sdl_updates_project_and_is_idempotent);
  RUN_TEST(test_add_help_and_invalid_arguments);
}
