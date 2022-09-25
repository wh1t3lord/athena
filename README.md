# athena
UI library written in C++11 with minimal dependencies.

## Motivation

Gamedev has a bad times with UI libraries. They are legacy or they're commercial, but there's no good library that will be:

- Minimalistic (parsers for html and css are dependencies);
- Simple integration;
- Has rich animation implementations;
- HTLM5 support;
- CSS3 support;
- Layout based on flex;
- Modular system that will not crush your CMake (or similar tools) and will not break your compilation process if you forgot to define/add something;
- Updated documentation in many languages (I hope community will translate on other languages, but currently it translates in Russian and English using Doxygen).

For that case I started to implement a such project. I hope many people will use it in their game engines or any other stuff that required to use UI.

## Overview

Finish this section.

## Installation

1. git clone https://github.com/wh1t3lord/athena.git
2. cd athena
3. git clone https://github.com/microsoft/vcpkg


### Windows
.\vcpkg\bootstrap-vcpkg.bat
.\vcpkg\vcpkg install gumbo:x64-windows
.\vcpkg\vcpkg install freetype:x64-windows
.\vcpkg\vcpkg install yoga:x64-windows

### Linux
./vcpkg/bootstrap-vcpkg.sh
./vcpkg/vcpkg install gumbo:x64-linux
./vcpkg/vcpkg install freetype:x64-linux
./vcpkg/vcpkg install yoga:x64-linux


#### Library

cmake -B build -S . "-DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake"

#### Examples

Writing these commands you will compile the examples

##### Windows
.\vcpkg\vcpkg install glfw3:x64-windows

##### Linux
./vcpkg/vcpkg install glfw3:x64-linux

cmake -B build_examples -S ./examples "-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake"

## Dependencies

- [gumbo-parser](https://github.com/google/gumbo-parser) this library uses for implementing parsing with full standard of HTML5