#include <stdlib.h>
#include <string.h>
#include "dgc/string.h"
#include "suites.h"
#include "unity.h"

// -- string_from() tests --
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

// -- string_from_n() tests --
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
  const char chars[] = { 'd', 'g', 'c', '\0', 'x', 'y', 'z' };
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

// -- string_clone() tests --
void test_string_clone_valid_string(void) {
  string_t original = string_from("dgc");
  string_t clone = string_clone(&original);

  TEST_ASSERT_NOT_NULL(clone.chars);
  TEST_ASSERT_EQUAL_UINT32(original.length, clone.length);
  TEST_ASSERT_EQUAL_STRING(original.chars, clone.chars);
  TEST_ASSERT_NOT_EQUAL(original.chars, clone.chars);
  TEST_ASSERT_NOT_EQUAL_PTR(&original, &clone);

  string_free(&original);
  string_free(&clone);
}

void test_string_clone_empty_string(void) {
  string_t original = string_from("");
  string_t clone = string_clone(&original);

  TEST_ASSERT_NOT_NULL(clone.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, clone.length);
  TEST_ASSERT_EQUAL_STRING(STRING_EMPTY.chars, clone.chars);
  TEST_ASSERT_EQUAL_PTR(STRING_EMPTY.chars, clone.chars);

  string_free(&original);
  string_free(&clone);
}

void test_string_clone_null_string(void) {
  string_t clone = string_clone(nullptr);
  string_t clone2 = string_clone(NULL);

  TEST_ASSERT_NOT_NULL(&clone);
  TEST_ASSERT_NOT_NULL(&clone2);
  TEST_ASSERT_NOT_NULL(clone.chars);
  TEST_ASSERT_NOT_NULL(clone2.chars);

  TEST_ASSERT_EQUAL_UINT32(0u, clone.length);
  TEST_ASSERT_EQUAL_UINT32(0u, clone2.length);

  TEST_ASSERT_EQUAL_STRING(STRING_EMPTY.chars, clone.chars);
  TEST_ASSERT_EQUAL_STRING(STRING_EMPTY.chars, clone2.chars);

  TEST_ASSERT_EQUAL_PTR(STRING_EMPTY.chars, clone.chars);
  TEST_ASSERT_EQUAL_PTR(STRING_EMPTY.chars, clone2.chars);

  string_free(&clone);
  string_free(&clone2);
}

static void run_string_clone_tests() {
  RUN_TEST(test_string_clone_valid_string);
  RUN_TEST(test_string_clone_empty_string);
  RUN_TEST(test_string_clone_null_string);
}

// -- string_length() tests --
void test_string_length_valid_string(void) {
  string_t s = string_from("dgc");

  size_t length = string_length(&s);

  TEST_ASSERT_EQUAL_size_t(3u, length);

  string_free(&s);
}

void test_string_length_empty_string(void) {
  string_t s = string_from("");

  size_t length = string_length(&s);

  TEST_ASSERT_EQUAL_size_t(0u, length);

  string_free(&s);
}

void test_string_length_null_string(void) {
  size_t length = string_length(nullptr);
  size_t length2 = string_length(NULL);

  TEST_ASSERT_EQUAL_size_t(0u, length);
  TEST_ASSERT_EQUAL_size_t(0u, length2);
}

void test_string_length_null_chars(void) {
  string_t s = { .chars = nullptr, .length = 5 };

  size_t length = string_length(&s);

  TEST_ASSERT_EQUAL_size_t(0u, length);
}

static void run_string_length_tests() {
  RUN_TEST(test_string_length_valid_string);
  RUN_TEST(test_string_length_empty_string);
  RUN_TEST(test_string_length_null_string);
  RUN_TEST(test_string_length_null_chars);
}

// -- string_is_empty() tests --
void test_string_is_empty_valid_string(void) {
  string_t s = string_from("dgc");

  bool is_empty = string_is_empty(&s);

  TEST_ASSERT_FALSE(is_empty);

  string_free(&s);
}

void test_string_is_empty_empty_string(void) {
  string_t s = string_from("");

  bool is_empty = string_is_empty(&s);

  TEST_ASSERT_TRUE(is_empty);

  string_free(&s);
}

void test_string_is_empty_null_string(void) {
  bool is_empty = string_is_empty(nullptr);
  bool is_empty2 = string_is_empty(NULL);

  TEST_ASSERT_TRUE(is_empty);
  TEST_ASSERT_TRUE(is_empty2);
}

void test_string_is_empty_null_chars(void) {
  string_t s = { .chars = nullptr, .length = 5 };

  bool is_empty = string_is_empty(&s);

  TEST_ASSERT_TRUE(is_empty);
}

void test_string_is_empty_zero_length_non_null_chars(void) {
  string_t s = { .chars = "dgc", .length = 0 };

  bool is_empty = string_is_empty(&s);

  TEST_ASSERT_TRUE(is_empty);
}

static void run_string_is_empty_tests() {
  RUN_TEST(test_string_is_empty_valid_string);
  RUN_TEST(test_string_is_empty_empty_string);
  RUN_TEST(test_string_is_empty_null_string);
  RUN_TEST(test_string_is_empty_null_chars);
  RUN_TEST(test_string_is_empty_zero_length_non_null_chars);
}

// -- string_to_cstr() tests --
void test_string_to_cstr_valid_string(void) {
  string_t s = string_from("dgc");
  const char *cstr = string_to_cstr(&s);

  TEST_ASSERT_NOT_NULL(cstr);
  TEST_ASSERT_EQUAL_STRING("dgc", cstr);
  TEST_ASSERT_EQUAL_size_t(string_length(&s), strlen(cstr));
  TEST_ASSERT_EQUAL_MEMORY(s.chars, cstr, s.length);
  TEST_ASSERT_EQUAL_PTR(s.chars, cstr);

  string_free(&s);
}

void test_string_to_cstr_empty_string(void) {
  string_t s = string_from("");
  const char *cstr = string_to_cstr(&s);

  TEST_ASSERT_NOT_NULL(cstr);
  TEST_ASSERT_EQUAL_STRING("", cstr);
  TEST_ASSERT_EQUAL_size_t(0u, strlen(cstr));
  TEST_ASSERT_EQUAL_PTR(s.chars, cstr);

  string_free(&s);
}

void test_string_to_cstr_null_string(void) {
  const char *cstr = string_to_cstr(nullptr);
  const char *cstr2 = string_to_cstr(NULL);

  TEST_ASSERT_NOT_NULL(cstr);
  TEST_ASSERT_NOT_NULL(cstr2);
  TEST_ASSERT_EQUAL_STRING("", cstr);
  TEST_ASSERT_EQUAL_STRING("", cstr2);
  TEST_ASSERT_EQUAL_size_t(0u, strlen(cstr));
  TEST_ASSERT_EQUAL_size_t(0u, strlen(cstr2));
}

static void run_string_to_cstr_tests() {
  RUN_TEST(test_string_to_cstr_valid_string);
  RUN_TEST(test_string_to_cstr_empty_string);
  RUN_TEST(test_string_to_cstr_null_string);
}

// -- string_equals() tests --
void test_string_equals_equal_strings(void) {
  string_t s1 = string_from("dgc");
  string_t s2 = string_from("dgc");

  bool are_equal = string_equals(&s1, &s2);

  TEST_ASSERT_TRUE(are_equal);

  string_free(&s1);
  string_free(&s2);
}

void test_string_equals_different_strings(void) {
  string_t s1 = string_from("dgc");
  string_t s2 = string_from("abc");

  bool are_equal = string_equals(&s1, &s2);

  TEST_ASSERT_FALSE(are_equal);

  string_free(&s1);
  string_free(&s2);
}

void test_string_equals_null_strings(void) {
  string_t s1 = string_from("dgc");

  bool are_equal = string_equals(nullptr, &s1);
  TEST_ASSERT_FALSE(are_equal);

  are_equal = string_equals(&s1, nullptr);
  TEST_ASSERT_FALSE(are_equal);

  are_equal = string_equals(nullptr, nullptr);
  TEST_ASSERT_TRUE(are_equal);

  are_equal = string_equals(NULL, &s1);
  TEST_ASSERT_FALSE(are_equal);

  are_equal = string_equals(&s1, NULL);
  TEST_ASSERT_FALSE(are_equal);

  are_equal = string_equals(NULL, NULL);
  TEST_ASSERT_TRUE(are_equal);

  string_free(&s1);
}

void test_string_equals_freed_string_and_empty_string(void) {
  string_t s1 = string_from("dgc");
  string_free(&s1);

  bool are_equal = string_equals(&s1, &STRING_EMPTY);
  TEST_ASSERT_TRUE(are_equal);

  are_equal = string_equals(&STRING_EMPTY, &s1);
  TEST_ASSERT_TRUE(are_equal);
}

void test_string_equals_null_chars(void) {
  string_t s1 = { .chars = nullptr, .length = 5 };
  string_t s2 = { .chars = nullptr, .length = 5 };

  bool are_equal = string_equals(&s1, &s2);
  TEST_ASSERT_FALSE(are_equal);

  s2.length = 3;
  are_equal = string_equals(&s1, &s2);
  TEST_ASSERT_FALSE(are_equal);
}

static void run_string_equals_tests() {
  RUN_TEST(test_string_equals_equal_strings);
  RUN_TEST(test_string_equals_different_strings);
  RUN_TEST(test_string_equals_null_strings);
  RUN_TEST(test_string_equals_freed_string_and_empty_string);
  RUN_TEST(test_string_equals_null_chars);
}

// -- string_equals_cstr() tests --
void test_string_equals_cstr_equal_string_and_cstr(void) {
  string_t s = string_from("dgc");
  const char *cstr = "dgc";

  bool are_equal = string_equals_cstr(&s, cstr);

  TEST_ASSERT_TRUE(are_equal);

  string_free(&s);
}

void test_string_equals_cstr_equal_string_and_array(void) {
  string_t s = string_from("dgc");
  const char cstr[] = { 'd', 'g', 'c', '\0' };

  bool are_equal = string_equals_cstr(&s, cstr);

  TEST_ASSERT_TRUE(are_equal);

  string_free(&s);
}

void test_string_equals_cstr_different_string_and_cstr(void) {
  string_t s = string_from("dgc");
  const char *cstr = "abc";

  bool are_equal = string_equals_cstr(&s, cstr);

  TEST_ASSERT_FALSE(are_equal);

  string_free(&s);
}

void test_string_equals_cstr_different_string_and_array(void) {
  string_t s = string_from("dgc");
  const char cstr[] = { 'a', 'b', 'c', '\0' };

  bool are_equal = string_equals_cstr(&s, cstr);

  TEST_ASSERT_FALSE(are_equal);

  string_free(&s);
}

void test_string_equals_cstr_null_string(void) {
  const char *cstr = "dgc";

  bool are_equal = string_equals_cstr(nullptr, cstr);
  TEST_ASSERT_FALSE(are_equal);

  are_equal = string_equals_cstr(NULL, cstr);
  TEST_ASSERT_FALSE(are_equal);
}

static void run_string_equals_cstr_tests() {
  RUN_TEST(test_string_equals_cstr_equal_string_and_cstr);
  RUN_TEST(test_string_equals_cstr_equal_string_and_array);
  RUN_TEST(test_string_equals_cstr_different_string_and_cstr);
  RUN_TEST(test_string_equals_cstr_different_string_and_array);
  RUN_TEST(test_string_equals_cstr_null_string);
}

// -- string_free() tests --
void test_string_free_valid_string(void) {
  string_t s = string_from("dgc");

  string_free(&s);

  TEST_ASSERT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
}

void test_string_free_empty_string(void) {
  string_t s = string_from("");

  string_free(&s);

  TEST_ASSERT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
}

void test_string_free_null_chars(void) {
  string_t s = { .chars = nullptr, .length = 5 };

  string_free(&s);

  TEST_ASSERT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
}

void test_string_free_empty_string_chars(void) {
  string_t s = { .chars = STRING_EMPTY.chars, .length = 0 };

  string_free(&s);

  TEST_ASSERT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
}

void test_string_free_freed_string(void) {
  string_t s = string_from("dgc");

  string_free(&s);
  string_free(&s);

  TEST_ASSERT_NULL(s.chars);
  TEST_ASSERT_EQUAL_UINT32(0u, s.length);
}

void test_string_free_null_string_pointer(void) {
  string_free(nullptr);
  string_free(NULL);
}

static void run_string_free_tests() {
  RUN_TEST(test_string_free_valid_string);
  RUN_TEST(test_string_free_empty_string);
  RUN_TEST(test_string_free_null_chars);
  RUN_TEST(test_string_free_empty_string_chars);
  RUN_TEST(test_string_free_freed_string);
  RUN_TEST(test_string_free_null_string_pointer);
}

void run_string_tests(void) {
  run_string_from_tests();
  run_string_from_n_tests();
  run_string_clone_tests();
  run_string_length_tests();
  run_string_is_empty_tests();
  run_string_to_cstr_tests();
  run_string_equals_tests();
  run_string_equals_cstr_tests();
  run_string_free_tests();
}