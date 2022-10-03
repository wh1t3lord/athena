# athena
UI library written in C++11 with minimal dependencies. Supports HTML5, CSS3 and based on Flexbox layout.

## Motivation

Gamedev has a bad times with UI libraries. They are legacy or they're commercial, but there's no good library that will be:

- Minimalistic (compare with CEF for example);
- Simple integration;
- Has rich animation implementations;
- HTLM5 support;
- CSS3 support;
- Layout based on flex;
- Accurate written system that will not crush your CMake (or similar tools) and will not break your compilation process if you forgot to define/add something;
- Updated documentation in many languages (I hope community will translate on other languages, but currently it translates in Russian and English using Doxygen).

For that case I started to implement a such project. I hope many people will use it in their game engines or any other stuff that required to use UI.

## Overview

Finish this section.

## Installation

1. git clone https://github.com/wh1t3lord/athena.git
2. cd athena
3. git clone https://github.com/microsoft/vcpkg


### Windows
4. .\vcpkg\bootstrap-vcpkg.bat
5. .\vcpkg\vcpkg install gumbo:x64-windows
6. .\vcpkg\vcpkg install freetype:x64-windows
7. .\vcpkg\vcpkg install icu:x64-windows
8. .\vcpkg\vcpkg install antlr4:x64-windows

### Linux
4. ./vcpkg/bootstrap-vcpkg.sh
5. ./vcpkg/vcpkg install gumbo:x64-linux
6. ./vcpkg/vcpkg install freetype:x64-linux
7. ./vcpkg/vcpkg install icu:x64-linux
8. ./vcpkg/vcpkg install antlr4:x64-linux

#### Generating Solution - Library

cmake -B build -S . "-DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake"

#### Generating Solution - Examples

> You need to install glfw3 package to vcpkg before generating solution

##### Windows

- .\vcpkg\vcpkg install glfw3:x64-windows

##### Linux
- ./vcpkg/vcpkg install glfw3:x64-linux

#### Final comand
cmake -B build_examples -S ./examples "-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake"

##### In case when ATNLR4 doesn't work well
cmake -B build_examples -S ./examples "-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake" -DATHENA_ANTLR4_ENABLE=OFF

## Dependencies

- [gumbo-parser](https://github.com/google/gumbo-parser) this library uses for implementing parsing with full standard of HTML5
- [freetype](https://github.com/freetype/freetype) this library uses for text rendering
- [glfw3](https://github.com/glfw/glfw) this library for implementing window management for examples
- [ICU](https://github.com/unicode-org/icu) this library for unicode management in project
- [FFmpeg](https://github.com/FFmpeg/FFmpeg) this library for video executing
- [ANTLR4](https://github.com/antlr/antlr4) this library for executing CSS3 parser.