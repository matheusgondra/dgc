#include "suites.h"
#include "unity.h"

void setUp(void) {}

void tearDown(void) {}

int main(void) {
  UNITY_BEGIN();

  run_cli_tests();

  return UNITY_END();
}