cmake_minimum_required(VERSION 3.19.3)

project(athena.examples.c VERSION 0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(OpenGL)
find_package(SDL2)

if (OpenGL_FOUND)
	if (SDL2_FOUND)
		message("${PROJECT_NAME}: OpenGL example is added!")
		configure_file("./athena_gl.cpp" "./athena_gl.c" COPYONLY)
		set(ATHENA_GL_IMPLEMENTATION "athena_gl.c")
	endif()
else()
	set(ATHENA_GL_IMPLEMENTATION "")
endif()

add_executable(${PROJECT_NAME}
    ${ATHENA_GL_IMPLEMENTATION})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (SDL2_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC SDL2::SDL2 SDL2::SDL2main)
endif()

if (OpenGL_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC OpenGL::GL)
endif()

target_link_libraries(${PROJECT_NAME} PUBLIC athena)
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/c-api/)