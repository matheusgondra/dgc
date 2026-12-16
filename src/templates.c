#include "templates.h"
#include <stdio.h>
#include <string.h>

static const char template_cmake_lists[] = {
#embed "templates/cmake-lists.template"
  ,
  0
};

static const char template_cmake_presets[] = {
#embed "templates/cmake-presets.template"
  ,
  0
};

static const char template_vcpkg[] = {
#embed "templates/vcpkg.template"
  ,
  0
};

static const char template_string_header[] = {
#embed "../include/dgc/string.h"
  ,
  0
};

static const char template_string_source[] = {
#embed "./dgc/string.c"
  ,
  0
};

static const char template_main_source[] = {
#embed "templates/main-c.template"
  ,
  0
};

static const char template_main_without_string[] = {
#embed "templates/main-c-no-string.template"
  ,
  0
};

static const char template_gitignore[] = {
#embed "templates/gitignore.template"
  ,
  0
};

static const char template_readme[] = {
#embed "templates/readme.template"
  ,
  0
};

typedef struct {
  ProjectTemplate id;
  const char *content;
} EmbeddedTemplate;

static const EmbeddedTemplate template_catalog[] = {
  { PROJECT_TEMPLATE_VCPKG,               template_vcpkg               },
  { PROJECT_TEMPLATE_CMAKE_LISTS,         template_cmake_lists         },
  { PROJECT_TEMPLATE_CMAKE_PRESETS,       template_cmake_presets       },
  { PROJECT_TEMPLATE_STRING_HEADER,       template_string_header       },
  { PROJECT_TEMPLATE_STRING_SOURCE,       template_string_source       },
  { PROJECT_TEMPLATE_MAIN_WITH_STRING,    template_main_source         },
  { PROJECT_TEMPLATE_MAIN_WITHOUT_STRING, template_main_without_string },
  { PROJECT_TEMPLATE_GITIGNORE,           template_gitignore           },
  { PROJECT_TEMPLATE_README,              template_readme              }
};
static const size_t template_catalog_size = sizeof(template_catalog) / sizeof(template_catalog[0]);

static const char *find_template(ProjectTemplate id) {
  for (size_t i = 0; i < template_catalog_size; ++i) {
    if (template_catalog[i].id == id) {
      return template_catalog[i].content;
    }
  }

  return nullptr;
}

[[nodiscard]]
bool write_template_file(
  const string_t *out_path,
  ProjectTemplate template_id,
  const string_t *project_name,
  bool with_string_api
) {
  const char *content = find_template(template_id);
  if (!content) {
    fprintf(stderr, "Error: Unknown project template.\n");
    return false;
  }

  const char *out_path_cstr = string_to_cstr(out_path);

  FILE *file = fopen(out_path_cstr, "w");
  if (!file) {
    fprintf(stderr, "Failed to create file: %s\n", out_path_cstr);
    return false;
  }

  const char *cursor = content;
  const char *token = "$NAME$";
  const char *string_source_token = "$STRING_SOURCE$";
  size_t token_len = strlen(token);
  size_t string_source_token_len = strlen(string_source_token);
  const char *project_name_cstr = string_to_cstr(project_name);
  const char *string_source = with_string_api ? "    src/dgc/string.c\n" : "";

  int result = 0;

  while (*cursor != '\0') {
    bool match = strncmp(cursor, token, token_len) == 0;
    if (match) {
      result = fputs(project_name_cstr, file);
      if (result == EOF) {
        fclose(file);
        return false;
      }

      cursor += token_len;
    } else if (strncmp(cursor, string_source_token, string_source_token_len) == 0) {
      result = fputs(string_source, file);
      if (result == EOF) {
        fclose(file);
        return false;
      }

      cursor += string_source_token_len;
    } else {
      result = fputc(*cursor, file);
      if (result == EOF) {
        fclose(file);
        return false;
      }

      cursor++;
    }
  }

  result = fclose(file);
  if (result != 0) {
    return false;
  }

  return true;
}