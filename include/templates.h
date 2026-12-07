#pragma once

#include "dgc/string.h"

typedef enum {
  PROJECT_TEMPLATE_VCPKG,
  PROJECT_TEMPLATE_CMAKE_LISTS,
  PROJECT_TEMPLATE_CMAKE_PRESETS,
  PROJECT_TEMPLATE_STRING_HEADER,
  PROJECT_TEMPLATE_STRING_SOURCE,
  PROJECT_TEMPLATE_MAIN_WITH_STRING,
  PROJECT_TEMPLATE_MAIN_WITHOUT_STRING,
  PROJECT_TEMPLATE_GITIGNORE,
  PROJECT_TEMPLATE_README
} ProjectTemplate;

[[nodiscard]] bool write_template_file(const string_t *out_path,
                                       ProjectTemplate template_id,
                                       const string_t *project_name,
                                       bool with_string_api);
