cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype REQUIRED)
find_package(etl REQUIRED)
find_path(ETL_INCLUDE_DIRS "etl/.vscode/settings.json")

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
else()
	message("${PROJECT_NAME}: ! can't find freetype library!")
endif()

add_library(${PROJECT_NAME} STATIC
	"athena.h"
	"athena.cpp"
)

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS}) 
target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
target_include_directories(${PROJECT_NAME} PUBLIC ${ETL_INCLUDE_DIRS})
 