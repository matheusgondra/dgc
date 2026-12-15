#include "helpers/test_helpers.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define TEST_CHDIR _chdir
#define TEST_RMDIR _rmdir
#define TEST_GETCWD _getcwd
#define TEST_GETPID _getpid
#else
#include <unistd.h>
#define TEST_CHDIR chdir
#define TEST_RMDIR rmdir
#define TEST_GETCWD getcwd
#define TEST_GETPID getpid
#endif

static bool make_project_path(char *path, size_t path_size,
                              const char *project_name,
                              const char *relative_path) {
  if (!path || !project_name || !relative_path) {
    return false;
  }

  int written = snprintf(path, path_size, "%s/%s", project_name, relative_path);
  return written >= 0 && (size_t)written < path_size;
}

bool test_project_name_init(char *buffer, size_t buffer_size,
                            const char *prefix) {
  if (!buffer || buffer_size == 0 || !prefix) {
    return false;
  }

  int written = snprintf(buffer, buffer_size, "%s_%lu", prefix,
                         (unsigned long)TEST_GETPID());
  return written >= 0 && (size_t)written < buffer_size;
}

static bool remove_project_entry(const char *project_name,
                                 const char *relative_path,
                                 bool is_directory) {
  char path[256];
  if (relative_path[0] == '\0') {
    int written = snprintf(path, sizeof(path), "%s", project_name);
    if (written < 0 || (size_t)written >= sizeof(path)) {
      return false;
    }
  } else if (!make_project_path(path, sizeof(path), project_name,
                                relative_path)) {
    return false;
  }

  int result = is_directory ? TEST_RMDIR(path) : remove(path);
  return result == 0 || errno == ENOENT;
}

bool test_project_cleanup(const char *project_name) {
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

  if (!project_name) {
    return false;
  }

  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
    if (!remove_project_entry(project_name, files[i], false)) {
      return false;
    }
  }

  for (size_t i = 0; i < sizeof(directories) / sizeof(directories[0]); ++i) {
    if (!remove_project_entry(project_name, directories[i], true)) {
      return false;
    }
  }

  return true;
}

bool test_project_file_exists(const char *project_name,
                              const char *relative_path) {
  char path[256];
  if (!make_project_path(path, sizeof(path), project_name, relative_path)) {
    return false;
  }

  FILE *file = fopen(path, "rb");
  if (!file) {
    return false;
  }

  return fclose(file) == 0;
}

bool test_project_file_contains(const char *project_name,
                                const char *relative_path, const char *text) {
  char path[256];
  if (!text ||
      !make_project_path(path, sizeof(path), project_name, relative_path)) {
    return false;
  }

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
  bool close_error = fclose(file) != 0;
  return found && !read_error && !close_error;
}

bool test_project_file_count_occurrences(const char *project_name,
                                         const char *relative_path,
                                         const char *text, size_t *count) {
  char path[256];
  if (!text || text[0] == '\0' || !count ||
      !make_project_path(path, sizeof(path), project_name, relative_path)) {
    return false;
  }

  FILE *file = fopen(path, "rb");
  if (!file) {
    return false;
  }

  size_t occurrences = 0;
  size_t text_length = strlen(text);
  char line[256];
  while (fgets(line, sizeof(line), file)) {
    const char *cursor = line;
    const char *match;
    while ((match = strstr(cursor, text)) != nullptr) {
      ++occurrences;
      cursor = match + text_length;
    }
  }

  bool read_error = ferror(file) != 0;
  bool close_error = fclose(file) != 0;
  if (read_error || close_error) {
    return false;
  }

  *count = occurrences;
  return true;
}

bool test_project_file_write(const char *project_name,
                             const char *relative_path, const char *content) {
  char path[256];
  if (!content ||
      !make_project_path(path, sizeof(path), project_name, relative_path)) {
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

bool test_current_directory(char *buffer, size_t buffer_size) {
  if (!buffer || buffer_size == 0) {
    return false;
  }

#ifdef _WIN32
  if (buffer_size > INT_MAX) {
    return false;
  }
  return TEST_GETCWD(buffer, (int)buffer_size) != nullptr;
#else
  return TEST_GETCWD(buffer, buffer_size) != nullptr;
#endif
}

bool test_change_directory(const char *path) {
  return path && TEST_CHDIR(path) == 0;
}
