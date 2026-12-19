#include "suites.h"
#include "unity.h"

void cleanup_project_generator_test_files(void);
void cleanup_new_command_test_files(void);
void cleanup_add_command_test_files(void);
void cleanup_build_command_test_files(void);
void cleanup_run_command_test_files(void);

void setUp(void) {
  cleanup_project_generator_test_files();
  cleanup_new_command_test_files();
  cleanup_add_command_test_files();
  cleanup_build_command_test_files();
  cleanup_run_command_test_files();
}

void tearDown(void) {
  cleanup_project_generator_test_files();
  cleanup_new_command_test_files();
  cleanup_add_command_test_files();
  cleanup_build_command_test_files();
  cleanup_run_command_test_files();
}

int main(void) {
  UNITY_BEGIN();

  run_cli_tests();
  run_new_command_tests();
  run_add_command_tests();
  run_build_command_tests();
  run_run_command_tests();
  run_command_tests();
  run_string_tests();
  run_project_generator_tests();

  return UNITY_END();
}