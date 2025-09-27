cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype REQUIRED)

if (Freetype_FOUND)
	message(STATUS "[${PROJECT_NAME}]: Freetype was found!")
else()
	message(FATAL_ERROR "[${PROJECT_NAME}]: ! can't find freetype library!")
endif()

add_library(${PROJECT_NAME} STATIC
	"athena.h"
	"athena.cpp"
)

target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
 