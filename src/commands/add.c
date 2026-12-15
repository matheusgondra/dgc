#include "commands/add.h"
#include "colors.h"
#include "command.h"
#include "dgc/string.h"
#include "utils.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  char *content;
  size_t length;
} TextFile;

static void release_text_file(TextFile *file) {
  free(file->content);
  *file = (TextFile){0};
}

static bool read_text_file(const char *path, TextFile *file) {
  FILE *stream = fopen(path, "rb");
  if (!stream) {
    fprintf(stderr, "Error: Could not open %s. Run this command from the "
                    "generated project directory.\n",
            path);
    return false;
  }

  bool seek_succeeded = fseek(stream, 0, SEEK_END) == 0;
  long file_size = seek_succeeded ? ftell(stream) : -1;
  seek_succeeded = seek_succeeded && file_size >= 0 &&
                   fseek(stream, 0, SEEK_SET) == 0;
  if (!seek_succeeded || (uintmax_t)file_size >= (uintmax_t)SIZE_MAX) {
    fclose(stream);
    fprintf(stderr, "Error: Could not read %s.\n", path);
    return false;
  }

  size_t content_size = (size_t)file_size;
  char *content = malloc(content_size + 1);
  if (!content) {
    fclose(stream);
    fprintf(stderr, "Error: Could not allocate memory to read %s.\n", path);
    return false;
  }

  size_t bytes_read = fread(content, 1, content_size, stream);
  bool read_error = ferror(stream) != 0 || bytes_read != content_size;
  bool close_error = fclose(stream) != 0;
  if (read_error || close_error) {
    free(content);
    fprintf(stderr, "Error: Could not read %s.\n", path);
    return false;
  }

  content[content_size] = '\0';
  file->content = content;
  file->length = content_size;
  return true;
}

static bool write_text_file(const char *path, const TextFile *file) {
  FILE *stream = fopen(path, "wb");
  if (!stream) {
    fprintf(stderr, "Error: Could not write %s.\n", path);
    return false;
  }

  size_t bytes_written = fwrite(file->content, 1, file->length, stream);
  bool write_error = bytes_written != file->length || ferror(stream) != 0;
  bool close_error = fclose(stream) != 0;
  if (write_error || close_error) {
    fprintf(stderr, "Error: Could not write %s.\n", path);
    return false;
  }

  return true;
}

static bool insert_text(TextFile *file, size_t offset, const char *text) {
  if (offset > file->length || file->length == SIZE_MAX) {
    return false;
  }

  size_t text_length = strlen(text);
  if (text_length > SIZE_MAX - file->length - 1) {
    return false;
  }

  char *updated = malloc(file->length + text_length + 1);
  if (!updated) {
    return false;
  }

  memcpy(updated, file->content, offset);
  memcpy(updated + offset, text, text_length);
  memcpy(updated + offset + text_length, file->content + offset,
         file->length - offset + 1);

  free(file->content);
  file->content = updated;
  file->length += text_length;
  return true;
}

static bool insert_before(TextFile *file, const char *anchor,
                          const char *text) {
  char *position = strstr(file->content, anchor);
  if (!position) {
    return false;
  }

  return insert_text(file, (size_t)(position - file->content), text);
}

static bool configure_cmake_for_curl(TextFile *cmake, bool *changed) {
  const char *find_package = "find_package(CURL REQUIRED)";
  const char *link_library =
      "target_link_libraries(${PROJECT_NAME} PRIVATE CURL::libcurl)";

  bool has_find_package = strstr(cmake->content, find_package) != nullptr;
  if (!has_find_package) {
    if (!insert_before(cmake, "add_executable(", "find_package(CURL REQUIRED)\n\n")) {
      fprintf(stderr,
              "Error: CMakeLists.txt is not a supported generated project.\n");
      return false;
    }

    *changed = true;
  }

  if (!strstr(cmake->content, link_library)) {
    char *target = strstr(cmake->content, "target_include_directories(");
    char *target_end = target ? strchr(target, ')') : nullptr;
    if (!target_end) {
      fprintf(stderr,
              "Error: CMakeLists.txt is not a supported generated project.\n");
      return false;
    }

    size_t offset = (size_t)(target_end - cmake->content) + 1;
    if (!insert_text(cmake, offset,
                     "\ntarget_link_libraries(${PROJECT_NAME} PRIVATE "
                     "CURL::libcurl)")) {
      fprintf(stderr, "Error: Could not update CMakeLists.txt.\n");
      return false;
    }

    *changed = true;
  }

  return true;
}

static char *find_json_array_end(char *array_start) {
  size_t depth = 0;
  bool in_string = false;
  bool escaped = false;

  for (char *cursor = array_start; *cursor; ++cursor) {
    if (in_string) {
      if (escaped) {
        escaped = false;
      } else if (*cursor == '\\') {
        escaped = true;
      } else if (*cursor == '"') {
        in_string = false;
      }
      continue;
    }

    if (*cursor == '"') {
      in_string = true;
    } else if (*cursor == '[') {
      ++depth;
    } else if (*cursor == ']') {
      if (depth == 0) {
        return nullptr;
      }
      --depth;
      if (depth == 0) {
        return cursor;
      }
    }
  }

  return nullptr;
}

static bool add_curl_to_manifest(TextFile *manifest, bool *changed) {
  char *dependencies = strstr(manifest->content, "\"dependencies\"");
  char *colon = dependencies ? strchr(dependencies, ':') : nullptr;
  if (!colon) {
    fprintf(stderr, "Error: vcpkg.json has no dependencies array.\n");
    return false;
  }

  char *array_start = colon + 1;
  while (*array_start && isspace((unsigned char)*array_start)) {
    ++array_start;
  }
  if (*array_start != '[') {
    fprintf(stderr, "Error: vcpkg.json has an invalid dependencies array.\n");
    return false;
  }

  char *array_end = find_json_array_end(array_start);
  if (!array_end) {
    fprintf(stderr, "Error: vcpkg.json has an invalid dependencies array.\n");
    return false;
  }

  char *existing_curl = strstr(array_start + 1, "\"curl\"");
  if (existing_curl && existing_curl < array_end) {
    return true;
  }

  char *insertion_point = array_end;
  while (insertion_point > array_start + 1 &&
         isspace((unsigned char)insertion_point[-1])) {
    --insertion_point;
  }

  const char *insertion = insertion_point == array_start + 1
                              ? "\n        \"curl\"\n    "
                              : ",\n        \"curl\"";
  size_t offset = (size_t)(insertion_point - manifest->content);
  if (!insert_text(manifest, offset, insertion)) {
    fprintf(stderr, "Error: Could not update vcpkg.json.\n");
    return false;
  }

  *changed = true;
  return true;
}

static bool add_curl_dependency(void) {
  TextFile cmake = {};
  TextFile manifest = {};
  bool cmake_changed = false;
  bool manifest_changed = false;

  if (!read_text_file("CMakeLists.txt", &cmake)) {
    return false;
  }

  if (!read_text_file("vcpkg.json", &manifest)) {
    release_text_file(&cmake);
    return false;
  }

  bool configured = configure_cmake_for_curl(&cmake, &cmake_changed) &&
                    add_curl_to_manifest(&manifest, &manifest_changed);
  if (!configured) {
    release_text_file(&cmake);
    release_text_file(&manifest);
    return false;
  }

  bool written = true;
  if (cmake_changed) {
    written = write_text_file("CMakeLists.txt", &cmake);
  }
  if (written && manifest_changed) {
    written = write_text_file("vcpkg.json", &manifest);
  }

  release_text_file(&cmake);
  release_text_file(&manifest);
  if (!written) {
    return false;
  }

  if (!cmake_changed && !manifest_changed) {
    println("cURL is already configured.");
  } else {
    println("Added cURL dependency through vcpkg.");
  }

  return true;
}

int handle_add_command(int argc, char *argv[]) {
  bool is_flag_help =
      argc == 2 && argv && argv[1] &&
      (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0);
  if (argc == 2 && is_flag_help) {
    print_add_command_help();
    return EXIT_SUCCESS;
  }

  if (argc != 2 || !argv || !argv[1]) {
    fprintf(stderr, "Error: Expected exactly one dependency.\n");
    return EXIT_FAILURE;
  }

  bool is_curl = (strcmp(argv[1], "curl") == 0);
  if (!is_curl) {
    fprintf(stderr, "Error: Unsupported dependency \"%s\".\n", argv[1]);
    return EXIT_FAILURE;
  }

  return add_curl_dependency() ? EXIT_SUCCESS : EXIT_FAILURE;
}

void print_add_command_help() {
  string_t cmd_name = string_from("add");
  const Command *cmd = command_find(&cmd_name);

  const char *usage = cmd ? string_to_cstr(&cmd->usage) : "";
  const char *description = cmd ? string_to_cstr(&cmd->description) : "";

  println(BOLD("Usage:") " %s add %s", PROJECT_NAME, usage);
  println("");
  println(BOLD("Description:"));
  println("  %s", description);
  println("");
  println(BOLD("Dependencies:"));
  println("  "COLORIZE(COLOR_CYAN, "curl")"          Add cURL using vcpkg and link CURL::libcurl");
  println("");
  println(BOLD("Options:"));
  println("  -h, --help    Show this help message and exit");
  println("");
  println(BOLD("Example:"));
  println("  %s add curl", PROJECT_NAME);
}
