cmake_minimum_required(VERSION 3.21)

project(dgc
    VERSION 2.2.0
    LANGUAGES C
    DESCRIPTION "A modern C23 project generator scaffold tool using CMake, Ninja, and vcpkg."
)

# Require GCC or Clang, which provide the C23 and POSIX features used here.
if(MSVC OR NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR
        "${PROJECT_NAME} requires GCC or Clang because it uses C23 #embed and POSIX APIs.")
endif()

# Generate compile_commands.json so clangd and other tools can read compile flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build the reusable project-generation logic as a library.
add_library(${PROJECT_NAME}_core STATIC
    src/project_generator.c
    src/utils.c
    src/templates.c
    src/command.c
    src/commands/add.c
    src/commands/new.c
    src/dgc/string.c
)

# Build the command-line application.
add_executable(${PROJECT_NAME} src/main.c)

target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_core)

# Apply the C23 standard and common compiler settings to both targets.
foreach(target IN ITEMS ${PROJECT_NAME}_core ${PROJECT_NAME})
    target_compile_features(${target} PRIVATE c_std_23)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 23
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )

    target_compile_definitions(${target} PRIVATE
        PROJECT_NAME="${PROJECT_NAME}"
        PROJECT_VERSION="${PROJECT_VERSION}"
        PROJECT_DESCRIPTION="${PROJECT_DESCRIPTION}"
    )

    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wsign-conversion
        -Werror
    )
endforeach()

option(DGC_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

if(DGC_ENABLE_SANITIZERS)
    foreach(target IN ITEMS ${PROJECT_NAME}_core ${PROJECT_NAME})
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
    endforeach()

    target_link_options(${PROJECT_NAME} PRIVATE
        -fsanitize=address,undefined
    )
endif()

# [Tests]
include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.7.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(unity)

enable_testing()

add_executable(dgc_tests
    tests/main.c
    tests/test_cli.c
    tests/test_add.c
    tests/test_command.c
    tests/test_helpers.c
    tests/test_new.c
    tests/test_string.c
    tests/test_project_generator.c
)

target_compile_features(dgc_tests PRIVATE c_std_23)
set_target_properties(dgc_tests PROPERTIES
    C_STANDARD 23
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

target_include_directories(dgc_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/suites"
)

target_link_libraries(dgc_tests PRIVATE
    ${PROJECT_NAME}_core
    unity
)

target_compile_options(dgc_tests PRIVATE
    -Wall
    -Wextra
    -Wsign-conversion
    -Werror
)

add_test(
    NAME dgc_unit_tests
    COMMAND dgc_tests
)
# [End Tests]

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
