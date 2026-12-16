#include "suites.h"
#include "unity.h"

void test_example(void) {
  TEST_ASSERT_EQUAL_INT(1, 1);
}

void run_cli_tests(void) {
  RUN_TEST(test_example);
}