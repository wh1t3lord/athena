cmake_minimum_required(VERSION 3.19.3)

project(athena.examples VERSION 0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(OpenGL)

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
endif()

if (OpenGL_FOUND)
	message("${PROJECT_NAME}: OpenGL example is added!")

	if (UNIX)
		set(ATHENA_GL_IMPLEMENTATION "examples/athena_gl_linux.c")
	endif()
else()
	set(ATHENA_GL_IMPLEMENTATION "")
endif()

add_executable(${PROJECT_NAME} 
	"athena.h"
	${ATHENA_GL_IMPLEMENTATION})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})
target_include_directories(${PROJECT_NAME} PUBLIC ${FREETYPE_INCLUDE_DIRS})
target_link_libraries(${PROJECT_NAME} PUBLIC 
	${FREETYPE_LIBRARIES}
	OpenGL::OpenGL)