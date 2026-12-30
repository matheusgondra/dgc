#include "project_generator.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors.h"
#include "dgc/string.h"
#include "templates.h"
#include "utils.h"

#ifdef _WIN32

#include <direct.h>

#define create_dir(path) _mkdir(path)

#else

#include <sys/stat.h>

#define create_dir(path) mkdir(path, 0755)

#endif

typedef struct {
  const char *relative_path;
  ProjectTemplate template_id;
  bool requires_string_api;
} ProjectFile;

[[nodiscard]]
static bool is_safe_project_name(const string_t *name) {
  if (string_is_empty(name)) {
    return false;
  }

  static const char *forbidden_chars = "()\"'#$`;{}\\";

  constexpr unsigned char ASCII_FIRST_PRINTABLE = 0x20;
  constexpr unsigned char ASCII_DEL = 0x7F;

  size_t length = string_length(name);

  for (size_t i = 0; i < length; i++) {
    unsigned char c = (unsigned char)name->chars[i];

    if (c < ASCII_FIRST_PRINTABLE || c == ASCII_DEL) {
      return false;
    }

    if (strchr(forbidden_chars, c)) {
      return false;
    }
  }

  return true;
}

[[nodiscard]]
static string_t path_join(const string_t *dir, const string_t *file) {
  const char *dir_str = string_to_cstr(dir);
  const char *file_str = string_to_cstr(file);

  int needed = snprintf(nullptr, 0, "%s/%s", dir_str, file_str);
  if (needed <= 0 || (uintmax_t)needed > UINT32_MAX) {
    fprintf(stderr, "Error: Invalid or too long path for \"%s/%s\"\n", dir_str, file_str);
    return STRING_EMPTY;
  }

  size_t total_len = (size_t)needed;
  char *buffer = (char *)malloc(total_len + 1);
  if (!buffer) {
    return STRING_EMPTY;
  }

  int written = snprintf(buffer, total_len + 1, "%s/%s", dir_str, file_str);
  if (written < 0 || (size_t)written != total_len) {
    free(buffer);
    return STRING_EMPTY;
  }

  string_t result = string_from_n(buffer, (uint32_t)total_len);
  free(buffer);

  return result;
}

static bool ensure_dir(const string_t *path, bool allow_existing) {
  const char *path_str = string_to_cstr(path);
  if (create_dir(path_str) == 0) {
    return true;
  }

  if (allow_existing && errno == EEXIST) {
    return true;
  }

  perror("Failed to create directory");

  return false;
}

[[nodiscard]]
bool generate_project(const string_t *project_name, ProjectOptions options) {
  if (string_is_empty(project_name)) {
    fprintf(stderr, "Error: Project name cannot be empty.\n");
    return false;
  }

  if (!is_safe_project_name(project_name)) {
    fprintf(stderr, "Error: Project name is invalid.\n");
    return false;
  }

  const char *project_name_cstr = project_name->chars;

  println("");
  println(BOLD("🚀 Generating C23 project: %s"), project_name_cstr);
  println("");

  if (!ensure_dir(project_name, options.force)) {
    return false;
  }

  const char *subdirs_with_string[] = { "include", "include/dgc", "src", "src/dgc" };
  const char *subdirs_without_string[] = { "include", "src" };
  const char **subdirs = options.with_string_api ? subdirs_with_string : subdirs_without_string;
  const size_t subdir_count = options.with_string_api ? countof(subdirs_with_string) : countof(subdirs_without_string);

  for (size_t i = 0; i < subdir_count; ++i) {
    string_t subdir = string_from(subdirs[i]);
    string_t full_subdir = path_join(project_name, &subdir);
    bool subdir_result = ensure_dir(&full_subdir, options.force);
    string_free(&full_subdir);
    string_free(&subdir);

    if (!subdir_result) {
      return false;
    }
  }

  const ProjectFile files[] = {
    { "vcpkg.json",           PROJECT_TEMPLATE_VCPKG,                                                    false },
    { "CMakeLists.txt",       PROJECT_TEMPLATE_CMAKE_LISTS,                                              false },
    { "CMakePresets.json",    PROJECT_TEMPLATE_CMAKE_PRESETS,                                            false },
    { "include/dgc/string.h", PROJECT_TEMPLATE_STRING_HEADER,                                            true  },
    { "src/dgc/string.c",     PROJECT_TEMPLATE_STRING_SOURCE,                                            true  },
    { "src/main.c",
     options.with_string_api ? PROJECT_TEMPLATE_MAIN_WITH_STRING : PROJECT_TEMPLATE_MAIN_WITHOUT_STRING,
     false                                                                                                     },
    { ".gitignore",           PROJECT_TEMPLATE_GITIGNORE,                                                false },
    { "README.md",            PROJECT_TEMPLATE_README,                                                   false }
  };
  const size_t file_count = countof(files);
  size_t generated_file_count = 0;
  for (size_t i = 0; i < file_count; ++i) {
    if (options.with_string_api || !files[i].requires_string_api) {
      generated_file_count++;
    }
  }

  for (size_t i = 0; i < file_count; ++i) {
    if (files[i].requires_string_api && !options.with_string_api) {
      continue;
    }

    string_t relative_path = string_from(files[i].relative_path);
    string_t full_file = path_join(project_name, &relative_path);
    bool write_result = write_template_file(&full_file, files[i].template_id, project_name, options.with_string_api);

    string_free(&full_file);
    string_free(&relative_path);

    if (!write_result) {
      return false;
    }
  }

  println("  " COLORIZE(COLOR_CYAN, "📂 %s"), project_name_cstr);
  size_t printed_file_count = 0;
  for (size_t i = 0; i < file_count; ++i) {
    if (files[i].requires_string_api && !options.with_string_api) {
      continue;
    }

    const char *branch = printed_file_count + 1 == generated_file_count ? "└──" : "├──";
    println("  %s %s", branch, files[i].relative_path);
    printed_file_count++;
  }

  println("");
  println(COLORIZE(COLOR_GREEN, "✨ Project successfully created!"));
  println("👉 Next steps:");
  println("     cd %s", project_name_cstr);
  println("     dgc build");
  println("     dgc run");
  println("");

  return true;
}
