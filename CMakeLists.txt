cmake_minimum_required(VERSION 3.19.3)

project(athena.examples VERSION 0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(OpenGL)
find_package(glfw3)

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

include_directories("html5")
include_directories("css3")

set(ATHENA_GUMBO
	"html5/attribute.h"
	"html5/attribute.c"
	"html5/char_ref.h"
	"html5/char_ref.c"
	"html5/error.h"
	"html5/error.c"
	"html5/gumbo.h"
	"html5/insertion_mode.h"
	"html5/parser.h"
	"html5/parser.c"
	"html5/string_buffer.h"
	"html5/string_buffer.c"
	"html5/string_piece.h"
	"html5/string_piece.c"
	"html5/tag_enum.h"
	"html5/tag_strings.h"
	"html5/tag.c"
	"html5/token_type.h"
	"html5/tokenizer_states.h"
	"html5/tokenizer.c"
	"html5/tokenizer.h"
	"html5/utf8.h"
	"html5/utf8.c"
	"html5/util.h"
	"html5/util.c"
	"html5/vector.h"
	"html5/vector.c")

set(ATHENA_LIBCSS
	"")

add_executable(${PROJECT_NAME} 
	"athena.h"
	${ATHENA_GL_IMPLEMENTATION}
	${ATHENA_GUMBO})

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