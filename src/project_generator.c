#include "project_generator.h"
#include "colors.h"
#include "templates.h"
#include "utils.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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
} ProjectFile;

[[nodiscard]]
static string_t path_join(const string_t *dir, const string_t *file) {
  const char *dir_str = string_to_cstr(dir);
  const char *file_str = string_to_cstr(file);

  int needed = snprintf(nullptr, 0, "%s/%s", dir_str, file_str);
  if (needed <= 0 || (uintmax_t)needed > UINT32_MAX) {
    fprintf(stderr, "Error: Invalid or too long path for \"%s/%s\"\n", dir_str,
            file_str);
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

  string_t result = string_from_n(buffer, (size_t)total_len);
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
bool generate_project(const string_t *project_name, bool force) {
  if (string_is_empty(project_name)) {
    fprintf(stderr, "Error: Project name cannot be empty.\n");
    return false;
  }

  const char *project_name_cstr = string_to_cstr(project_name);

  println("");
  println(BOLD("🚀 Generating C23 project: %s"), project_name_cstr);
  println("");

  if (!ensure_dir(project_name, force)) {
    return false;
  }

  string_t subdirs[] = {string_from("include"), string_from("include/dgc"),
                        string_from("src"), string_from("src/dgc")};
  const size_t subdir_count = sizeof(subdirs) / sizeof(subdirs[0]);

  for (size_t i = 0; i < subdir_count; ++i) {
    string_t full_subdir = path_join(project_name, &subdirs[i]);
    bool subdir_result = ensure_dir(&full_subdir, force);
    string_free(&full_subdir);

    if (!subdir_result) {
      return false;
    }
  }

  for (size_t i = 0; i < subdir_count; ++i) {
    string_free(&subdirs[i]);
  }

  const ProjectFile files[] = {
      {"vcpkg.json", PROJECT_TEMPLATE_VCPKG},
      {"CMakeLists.txt", PROJECT_TEMPLATE_CMAKE_LISTS},
      {"CMakePresets.json", PROJECT_TEMPLATE_CMAKE_PRESETS},
      {"include/dgc/string.h", PROJECT_TEMPLATE_STRING_HEADER},
      {"src/dgc/string.c", PROJECT_TEMPLATE_STRING_SOURCE},
      {"src/main.c", PROJECT_TEMPLATE_MAIN_SOURCE},
      {".gitignore", PROJECT_TEMPLATE_GITIGNORE},
      {"README.md", PROJECT_TEMPLATE_README}};
  const size_t file_count = sizeof(files) / sizeof(files[0]);

  for (size_t i = 0; i < file_count; ++i) {
    string_t relative_path = string_from(files[i].relative_path);
    string_t full_file = path_join(project_name, &relative_path);
    bool write_result =
        write_template_file(&full_file, files[i].template_id, project_name);

    string_free(&full_file);
    string_free(&relative_path);

    if (!write_result) {
      return false;
    }
  }

  println("  " COLORIZE(COLOR_CYAN, "📂 %s"), project_name_cstr);
  for (size_t i = 0; i < file_count; ++i) {
    const char *branch = i + 1 == file_count ? "└──" : "├──";
    println("  %s %s", branch, files[i].relative_path);
  }

  println("");
  println(COLORIZE(COLOR_GREEN, "✨ Project successfully created!"));
  println("👉 Next steps:");
  println("   cd %s", project_name_cstr);
  println("   cmake --preset default");
  println("   cmake --build --preset default");
  println("");

  return true;
}
