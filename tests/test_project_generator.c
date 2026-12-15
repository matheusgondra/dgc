#include "project_generator.h"
#include "suites.h"
#include "unity.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define TEST_RMDIR _rmdir
#define TEST_GETPID _getpid
#else
#include <unistd.h>
#define TEST_RMDIR rmdir
#define TEST_GETPID getpid
#endif

static char generated_project_name[64];

static bool initialize_project_name(void) {
    int written = snprintf(generated_project_name, sizeof(generated_project_name),
                           "dgc_project_generator_test_%lu",
                           (unsigned long)TEST_GETPID());
    return written >= 0 && (size_t)written < sizeof(generated_project_name);
}

static bool remove_project_entry(const char *relative_path, bool is_directory) {
    char path[256];
    int written;
    if (relative_path[0] == '\0') {
        written = snprintf(path, sizeof(path), "%s", generated_project_name);
    } else {
        written = snprintf(path, sizeof(path), "%s/%s", generated_project_name,
                           relative_path);
    }

    if (written < 0 || (size_t)written >= sizeof(path)) {
        return false;
    }

    int result =
        is_directory ? TEST_RMDIR(path) : remove(path);
    return result == 0 || errno == ENOENT;
}

static bool cleanup_generated_project(void) {
    static const char *files[] = {
        "vcpkg.json",
        "CMakeLists.txt",
        "CMakePresets.json",
        "include/dgc/string.h",
        "src/dgc/string.c",
        "src/main.c",
        ".gitignore",
        "README.md",
    };
    static const char *directories[] = {
        "include/dgc",
        "include",
        "src/dgc",
        "src",
        "",
    };

    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        if (!remove_project_entry(files[i], false)) {
            return false;
        }
    }

    for (size_t i = 0; i < sizeof(directories) / sizeof(directories[0]); ++i) {
        if (!remove_project_entry(directories[i], true)) {
            return false;
        }
    }

    return true;
}

static bool file_exists(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        return false;
    }

    fclose(file);
    return true;
}

static bool generated_file_exists(const char *relative_path) {
    char path[256];
    int written = snprintf(path, sizeof(path), "%s/%s", generated_project_name,
                           relative_path);
    if (written < 0 || (size_t)written >= sizeof(path)) {
        return false;
    }

    return file_exists(path);
}

static bool file_contains(const char *path, const char *text) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        return false;
    }

    char line[256];
    bool found = false;
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, text)) {
            found = true;
            break;
        }
    }

    bool read_error = ferror(file) != 0;
    fclose(file);
    return found && !read_error;
}

static bool generated_file_contains(const char *relative_path,
                                    const char *text) {
    char path[256];
    int written = snprintf(path, sizeof(path), "%s/%s", generated_project_name,
                           relative_path);
    if (written < 0 || (size_t)written >= sizeof(path)) {
        return false;
    }

    return file_contains(path, text);
}

static bool write_generated_file(const char *relative_path,
                                 const char *content) {
    char path[256];
    int written = snprintf(path, sizeof(path), "%s/%s", generated_project_name,
                           relative_path);
    if (written < 0 || (size_t)written >= sizeof(path)) {
        return false;
    }

    FILE *file = fopen(path, "wb");
    if (!file) {
        return false;
    }

    bool write_succeeded = fputs(content, file) != EOF;
    bool close_succeeded = fclose(file) == 0;
    return write_succeeded && close_succeeded;
}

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
    bool marker_written = write_generated_file("CMakeLists.txt", marker);
    bool repeated_without_force =
        generate_project(&valid_project_name, options);
    bool marker_preserved =
        generated_file_contains("CMakeLists.txt", marker);

    options.force = true;
    bool repeated_with_force =
        generate_project(&valid_project_name, options);
    bool marker_overwritten =
        !generated_file_contains("CMakeLists.txt", marker);
    bool template_restored =
        generated_file_contains("CMakeLists.txt", generated_project_name);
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
    TEST_ASSERT_TRUE(generated_file_exists("include/dgc/string.h"));
    TEST_ASSERT_TRUE(generated_file_exists("src/dgc/string.c"));
    TEST_ASSERT_TRUE(
        generated_file_contains("CMakeLists.txt", "src/dgc/string.c"));
    TEST_ASSERT_TRUE(generated_file_contains(
        "src/main.c", "#include \"dgc/string.h\""));
    TEST_ASSERT_TRUE(
        generated_file_contains("src/main.c", "Created with String API"));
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
        TEST_ASSERT_TRUE(generated_file_exists(expected_files[i]));
    }
    TEST_ASSERT_FALSE(generated_file_exists("include/dgc/string.h"));
    TEST_ASSERT_FALSE(generated_file_exists("src/dgc/string.c"));
    TEST_ASSERT_FALSE(
        generated_file_contains("src/main.c", "#include \"dgc/string.h\""));
    TEST_ASSERT_TRUE(generated_file_contains("src/main.c", "Created with dgc"));
    TEST_ASSERT_TRUE(
        generated_file_contains("CMakeLists.txt", generated_project_name));
    TEST_ASSERT_FALSE(generated_file_contains("CMakeLists.txt", "$NAME$"));
    TEST_ASSERT_TRUE(generated_file_contains("README.md", generated_project_name));
    TEST_ASSERT_FALSE(generated_file_contains("README.md", "$NAME$"));
}

void run_project_generator_tests(void) {
    RUN_TEST(test_generate_project_with_null_project_name);
    RUN_TEST(test_generate_project_with_empty_project_name);
    RUN_TEST(test_generate_project_with_force_option);
    RUN_TEST(test_generate_project_with_string_api_option);
    RUN_TEST(test_generate_project_check_created_files);
}

void cleanup_project_generator_test_files(void) {
    if (!initialize_project_name()) {
        TEST_FAIL_MESSAGE("Could not create the test project directory name");
    }

    TEST_ASSERT_TRUE_MESSAGE(cleanup_generated_project(),
                             "Could not remove generated test project files");
}