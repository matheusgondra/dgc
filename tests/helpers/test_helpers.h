#pragma once

#include <stdbool.h>
#include <stddef.h>

bool test_project_name_init(char *buffer, size_t buffer_size,
                            const char *prefix);
bool test_project_cleanup(const char *project_name);
bool test_project_file_exists(const char *project_name,
                              const char *relative_path);
bool test_project_file_contains(const char *project_name,
                                const char *relative_path, const char *text);
bool test_project_file_count_occurrences(const char *project_name,
                                        const char *relative_path,
                                        const char *text, size_t *count);
bool test_project_file_write(const char *project_name,
                             const char *relative_path, const char *content);
bool test_current_directory(char *buffer, size_t buffer_size);
bool test_change_directory(const char *path);
