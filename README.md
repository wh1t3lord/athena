# athena
UI library written in C99 with minimal dependencies.

## Motivation

Gamedev has a bad times with UI libraries. They are legacy or they're commercial, but there's no good library that will be:

- Minimalistic (parsers for html and css are dependencies);
- Simple integration;
- Has rich animation implementations;
- HTLM5 support;
- CSS3 support;
- Flex support;
- Written not in C++, but it is old-school and kewl ABI-compatiable C (e.g. creating api for other languages);
- Modular system that will not crush your CMake (or similar tools) and will not break your compilation process if you forgot to define something;
- Updated documentation in many languages (I hope community will translate on other languages, but currently it translates in Russian and English using Doxygen).

For that case I started to implement a such project. I hope many people will use it in their game engines or any other stuff that required to use UI.

## Overview

Finish this section.

## Installation

1. Download this repository (or clone)

2. Place anywhere in your project

3. Your project must reach the dependency files through <> including brackets it means your solution must add the folder or any scope (e.g. path) where there are located

4. In your code you need to add include file to PCH (precompiled header file) or to that header where you think it will reach most of files or just to any header:

```c
// example what you need to write. This means you included your header file.
#include <athena.h>
```
5. You need to link your athena project (because you followed the 3. section) and it means it must contain implementation of this library, so you need to go to ANY of project's files where athena.h is located but ONLY ONE IMPLEMENTATION FILE IN athena's PROJECT.

```c
// suppose it is a file with .c or .cpp or .cxx or any other format that defines implementation file, implementation file means it is a file that contains IMPLEMENTATION of functions or classes or any other stuff what will be bring by standards in future, so

#define ATHENA_IMPLEMENTATION
#include <athena.h>
```

6. What you did you do (if you reached this section), you included <athena.h> in your header file and you placed in any (but ONLY ONE, I REPEAT ONLY ONE, NOT TWO, NOT THREE, NOT 666 FILES) file with .c, .cpp, .cxx, .etc format these lines #define ATHENA_IMPLEMENTATION and #include <athena.h>.

If you still don't understand how to install that stuff my library has 'examples' folder and you can check it out in order to understand how the simple and minimalistic renderer project could exist and work with my library (integration example). For a such case CMakeLists.txt shows what you need define in your own CMake project (or any other project that based on tool similar to CMake like meson) what you have in your repository or just your working place (e.g. personal computer).


## Dependencies

- [gumbo-parser](https://github.com/google/gumbo-parser) this library uses for implementing parsing with full standard of HTML5
- [libcss](https://github.com/netsurf-browser/libcss) this library uses for implementing parsing with full standard of CSS3 (potentially)
- [LibWapcaplet](https://www.netsurf-browser.org/projects/libwapcaplet/) for compiling libcss