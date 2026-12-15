#include "project_generator.h"
#include "suites.h"
#include "helpers/test_helpers.h"
#include "unity.h"

static char generated_project_name[64];

void test_generate_project_with_null_project_name(void) {
    ProjectOptions options = {.force = false, .with_string_api = false};

    bool result = generate_project(nullptr, options);
    TEST_ASSERT_FALSE(result);
    
    result = generate_project(NULL, options);
    TEST_ASSERT_FALSE(result);
}

void test_generate_project_with_empty_project_name(void) {
    ProjectOptions options = {.force = false, .with_string_api = false};
    string_t empty_project_name = string_from("");

    bool result = generate_project(&empty_project_name, options);
    string_free(&empty_project_name);

    TEST_ASSERT_FALSE(result);
}

void test_generate_project_with_force_option(void) {
    ProjectOptions options = {.force = false, .with_string_api = false};
    string_t valid_project_name = string_from(generated_project_name);
    const char *marker = "force overwrite marker";

    bool first_generation =
        generate_project(&valid_project_name, options);
    bool marker_written = test_project_file_write(
        generated_project_name, "CMakeLists.txt", marker);
    bool repeated_without_force =
        generate_project(&valid_project_name, options);
    bool marker_preserved =
        test_project_file_contains(generated_project_name, "CMakeLists.txt",
                                   marker);

    options.force = true;
    bool repeated_with_force =
        generate_project(&valid_project_name, options);
    bool marker_overwritten =
        !test_project_file_contains(generated_project_name, "CMakeLists.txt",
                                    marker);
    bool template_restored =
        test_project_file_contains(generated_project_name, "CMakeLists.txt",
                                   generated_project_name);
    string_free(&valid_project_name);

    TEST_ASSERT_TRUE(first_generation);
    TEST_ASSERT_TRUE(marker_written);
    TEST_ASSERT_FALSE(repeated_without_force);
    TEST_ASSERT_TRUE(marker_preserved);
    TEST_ASSERT_TRUE(repeated_with_force);
    TEST_ASSERT_TRUE(marker_overwritten);
    TEST_ASSERT_TRUE(template_restored);
}

void test_generate_project_with_string_api_option(void) {
    ProjectOptions options = {.force = false, .with_string_api = true};
    string_t valid_project_name = string_from(generated_project_name);

    bool result = generate_project(&valid_project_name, options);
    string_free(&valid_project_name);

    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(test_project_file_exists(generated_project_name,
                                              "include/dgc/string.h"));
    TEST_ASSERT_TRUE(test_project_file_exists(generated_project_name,
                                              "src/dgc/string.c"));
    TEST_ASSERT_TRUE(
        test_project_file_contains(generated_project_name, "CMakeLists.txt",
                                   "src/dgc/string.c"));
    TEST_ASSERT_TRUE(test_project_file_contains(
        generated_project_name, "src/main.c", "#include \"dgc/string.h\""));
    TEST_ASSERT_TRUE(test_project_file_contains(
        generated_project_name, "src/main.c", "Created with String API"));
}

void test_generate_project_check_created_files(void) {
    ProjectOptions options = {.force = false, .with_string_api = false};
    string_t valid_project_name = string_from(generated_project_name);

    bool result = generate_project(&valid_project_name, options);

    const char *expected_files[] = {
        "CMakePresets.json",
        "CMakeLists.txt",
        "vcpkg.json",
        ".gitignore",
        "README.md",
        "src/main.c",
    };
    size_t expected_file_count = sizeof(expected_files) / sizeof(expected_files[0]);

    string_free(&valid_project_name);
    TEST_ASSERT_TRUE(result);
    for (size_t i = 0; i < expected_file_count; i++) {
        TEST_ASSERT_TRUE(
            test_project_file_exists(generated_project_name, expected_files[i]));
    }
    TEST_ASSERT_FALSE(test_project_file_exists(generated_project_name,
                                               "include/dgc/string.h"));
    TEST_ASSERT_FALSE(
        test_project_file_exists(generated_project_name, "src/dgc/string.c"));
    TEST_ASSERT_FALSE(test_project_file_contains(
        generated_project_name, "src/main.c", "#include \"dgc/string.h\""));
    TEST_ASSERT_TRUE(test_project_file_contains(generated_project_name,
                                                "src/main.c",
                                                "Created with dgc"));
    TEST_ASSERT_TRUE(test_project_file_contains(
        generated_project_name, "CMakeLists.txt", generated_project_name));
    TEST_ASSERT_FALSE(test_project_file_contains(
        generated_project_name, "CMakeLists.txt", "$NAME$"));
    TEST_ASSERT_TRUE(test_project_file_contains(
        generated_project_name, "README.md", generated_project_name));
    TEST_ASSERT_FALSE(test_project_file_contains(generated_project_name,
                                                 "README.md", "$NAME$"));
}

void run_project_generator_tests(void) {
    RUN_TEST(test_generate_project_with_null_project_name);
    RUN_TEST(test_generate_project_with_empty_project_name);
    RUN_TEST(test_generate_project_with_force_option);
    RUN_TEST(test_generate_project_with_string_api_option);
    RUN_TEST(test_generate_project_check_created_files);
}

void cleanup_project_generator_test_files(void) {
    if (!test_project_name_init(generated_project_name,
                                sizeof(generated_project_name),
                                "dgc_project_generator_test")) {
        TEST_FAIL_MESSAGE("Could not create the test project directory name");
    }

    TEST_ASSERT_TRUE_MESSAGE(test_project_cleanup(generated_project_name),
                             "Could not remove generated test project files");
}