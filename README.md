# dgc - C23 Project Generator

[Português (PT-BR)](README-pt-br.md) | **English**

`dgc` is a modern, lightweight command-line interface (CLI) tool written in **C (C23)** designed to scaffold new C projects configured with **CMake**, **Ninja**, and **vcpkg**.

## Features

- **Modern C23 Standard**: Built using contemporary C features, including `#embed` to embed text templates directly into the binary at compile time (no runtime file dependencies).
- **Modular Command Architecture**: Centralized command registry and dedicated option parsing to make adding new commands and flags straightforward.
- **Batteries Included**: Generates a complete project layout with source files, headers, presets, and ignore rules.
- **CMake Presets**: Standardized build configurations out of the box.
- **vcpkg Integration**: Ready for dependency management using manifest mode (`vcpkg.json`).
- **Clean UI**: Terminal outputs styled with ANSI colors and a clean directory tree preview.

## Planned Features

- [X] Option to generate a project without the `string_t` string API.
- [ ] Option to generate a project with an HTTP server API.
- [X] Build projects using `dgc`.
- [X] Add vcpkg dependencies using `dgc`.

## Prerequisites

Make sure you have the following tools installed on your system:
- **CMake** (version 3.21 or higher)
- **Ninja** (build system)
- **vcpkg** (with the `VCPKG_ROOT` environment variable configured)
- A modern C23 compatible compiler (such as **GCC 14+** or **Clang 18+**)

## Building and Installing

### 1. Clone and Configure
```bash
git clone https://github.com/matheusgondra/dgc.git
cd dgc
cmake --preset gcc
```

### 2. Build the Binary
```bash
cmake --build --preset gcc
```

### Available CMake Presets

The project provides Debug and Release presets for GCC and Clang. The `base` preset is hidden and shares common settings; use one of the following presets:

| Preset | Compiler | Configure command | Build command |
| --- | --- | --- | --- |
| `gcc` | GCC | `cmake --preset gcc` | `cmake --build --preset gcc` |
| `gcc-release` | GCC | `cmake --preset gcc-release` | `cmake --build --preset gcc-release` |
| `clang` | Clang | `cmake --preset clang` | `cmake --build --preset clang` |
| `clang-release` | Clang | `cmake --preset clang-release` | `cmake --build --preset clang-release` |

### 3. Install Globally (Optional)
To make `dgc` available globally in your system's `PATH`:
```bash
sudo cmake --install build
```

## Usage

Generate a new C23 project using the `new` command:
```bash
dgc new [options] <project_name>
```

Example:
```bash
dgc new my_awesome_project
```

Add dependencies using the `add` command, such as [cURL](https://curl.se/), from the root directory of the generated project:
```bash
cd my_awesome_project
dgc add curl
```

Build the project from its root directory. The default preset is `gcc`; use `--preset clang` to select Clang:
```bash
dgc build
dgc build --preset clang
dgc run
dgc run -- argument1 argument2
```

### Commands
- `new [options] <project_name>`: Create a new C23 project.
- `add <dependency>`: Adds a dependency to the project via vcpkg and configures `CMakeLists.txt`.
- `build [--preset gcc|clang]`: Configure and build the project using CMake.
- `run [-- arguments...]`: Run the compiled project executable, forwarding the provided arguments. Use `--` before arguments that start with `-`.

## License
This project is open-source and available under the MIT License.