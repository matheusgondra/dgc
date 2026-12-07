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

static void run_string_from_tests() {
  RUN_TEST(test_string_from_valid_cstr);
  RUN_TEST(test_string_from_empty_cstr);
  RUN_TEST(test_string_from_null_cstr);
}

void test_string_from_n_valid_cstr(void) {
  string_t s = string_from_n("dgc", 2);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(2u, s.length);
  TEST_ASSERT_EQUAL_STRING("dg", s.chars);

  string_free(&s);
}

void test_string_from_n_empty_cstr(void) {
  string_t s = string_from_n("", 0);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
  TEST_ASSERT_EQUAL_STRING("", s.chars);

  string_free(&s);
}

void test_string_from_n_empty_cstr_with_nonzero_length(void) {
  string_t s = string_from_n("", 5);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
  TEST_ASSERT_EQUAL_STRING("", s.chars);

  string_free(&s);
}

void test_string_from_n_null_cstr(void) {
  string_t s = string_from_n(nullptr, 5);
  string_t s2 = string_from_n(NULL, 5);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_NOT_NULL(s2.chars);

  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
  TEST_ASSERT_EQUAL_UINT32(0u, s2.length);

  TEST_ASSERT_EQUAL_STRING("", s.chars);
  TEST_ASSERT_EQUAL_STRING("", s2.chars);

  string_free(&s);
  string_free(&s2);
}

void test_string_from_n_length_exceeds_cstr(void) {
  string_t s = string_from_n("dgc", 5);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(3u, s.length);
  TEST_ASSERT_EQUAL_STRING("dgc", s.chars);

  string_free(&s);
}

void test_string_from_n_length_exceeds_uint32_max(void) {
  string_t s = string_from_n("dgc", UINT32_MAX);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(3u, s.length);
  TEST_ASSERT_EQUAL_STRING("dgc", s.chars);

  string_free(&s);
}

void test_string_from_n_length_cstr_wrong_termination(void) {
  const char chars[] = {'d', 'g', 'c', '\0', 'x', 'y', 'z'};
  string_t s = string_from_n(chars, 7);

  TEST_ASSERT_NOT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(3u, s.length);
  TEST_ASSERT_EQUAL_MEMORY(chars, s.chars, 3);

  string_free(&s);
}

static void run_string_from_n_tests() {
  RUN_TEST(test_string_from_n_valid_cstr);
  RUN_TEST(test_string_from_n_empty_cstr);
  RUN_TEST(test_string_from_n_empty_cstr_with_nonzero_length);
  RUN_TEST(test_string_from_n_null_cstr);
  RUN_TEST(test_string_from_n_length_exceeds_cstr);
  RUN_TEST(test_string_from_n_length_exceeds_uint32_max);
  RUN_TEST(test_string_from_n_length_cstr_wrong_termination);
}

void run_string_tests(void) {
  run_string_from_tests();
  run_string_from_n_tests();
}