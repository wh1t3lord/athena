cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype)

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "")
	set(ATHENA_FILESYSTEM "ON")
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "ON")
	message("${PROJECT_NAME}: Filesystem is enabled!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FILESYSTEM)
endif()

add_library(${PROJECT_NAME} STATIC
	"athena.h"
	"athena/core/include/athena_core.h"
	"athena/core/include/athena_filesystem.h"
	"athena/core/include/athena_freetype.h"
	"athena/core/include/athena_context.h"
	"athena/core/include/athena_preprocessor.h"
	"athena/core/src/athena_filesystem.cpp"
	"athena/core/src/athena_freetype.cpp"
	"athena/core/src/athena_context.cpp")

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (Freetype_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
endif()