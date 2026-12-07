#include "dgc/string.h"
#include "suites.h"
#include "unity.h"

void test_string_from_valid_cstr(void) {
  string_t s = string_from("dgc");

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(3u, s.length);
  TEST_ASSERT_EQUAL_STRING("dgc", s.chars);

  string_free(&s);
}

void test_string_from_empty_cstr(void) {
  string_t s = string_from("");

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
  TEST_ASSERT_EQUAL_STRING("", s.chars);

  string_free(&s);
}

void test_string_from_null_cstr(void) {
  string_t s = string_from(nullptr);
  string_t s2 = string_from(NULL);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
  TEST_ASSERT_EQUAL_STRING("", s.chars);

  TEST_ASSERT_NOT_NULL(s2.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s2.length);
  TEST_ASSERT_EQUAL_STRING("", s2.chars);

  string_free(&s);
  string_free(&s2);
}

void run_string_tests() {
  RUN_TEST(test_string_from_valid_cstr);
  RUN_TEST(test_string_from_empty_cstr);
  RUN_TEST(test_string_from_null_cstr);
}