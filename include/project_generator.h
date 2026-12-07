#pragma once

#include "dgc/string.h"

typedef struct {
  bool force;
  bool with_string_api;
} ProjectOptions;

[[nodiscard]] bool generate_project(const string_t *project_name,
                                    ProjectOptions options);
