cmake_minimum_required(VERSION 3.19.3)

project(athena.examples VERSION 0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(OpenGL)
find_package(glfw3)
find_package(gumbo)

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
endif()

if (OpenGL_FOUND)
	if (glfw3_FOUND)
		message("${PROJECT_NAME}: OpenGL example is added!")

		set(ATHENA_GL_IMPLEMENTATION "examples/athena_gl.c")
	endif()
else()
	set(ATHENA_GL_IMPLEMENTATION "")
endif()

if (gumbo_FOUND)
	message("${PROJECT_NAME}: HTLM5 parser is found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_GUMBO)
endif()

add_executable(${PROJECT_NAME} 
	"athena.h"
	${ATHENA_GL_IMPLEMENTATION})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (Freetype_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
endif()

if (glfw3_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC glfw)
endif()

if (OpenGL_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC OpenGL::OpenGL)
endif()