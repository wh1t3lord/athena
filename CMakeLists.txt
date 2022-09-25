cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(unofficial-gumbo)
find_package(unofficial-yoga)

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
else()
	message("${PROJECT_NAME}: ! can't find freetype library!")
endif()

if (unofficial-gumbo_FOUND)
	message("${PROJECT_NAME}: gumbo-parser (html parser) was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_HTML_PARSER)
else()
	message("${PROJECT_NAME}: ! can't find gumbo-parser")
endif()

if (unofficial-yoga_FOUND)
	message("${PROJECT_NAME}: yoga (layout engine) was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_LAYOUT_ENGINE)
else()
	message("${PROJECT_NAME}: ! can't find yoga (layout engine)")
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

if (unofficial-gumbo_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC unofficial::gumbo::gumbo)
endif()

if (unofficial-yoga_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC unofficial::yoga::yogacore)
endif()