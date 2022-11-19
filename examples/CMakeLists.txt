cmake_minimum_required(VERSION 3.19.3)

project(athena.examples VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL)
find_package(SDL2)

add_subdirectory(../ athena)
add_subdirectory(./c-api)

if (OpenGL_FOUND)
	if (SDL2_FOUND)
		message("${PROJECT_NAME}: OpenGL example is added!")

		set(ATHENA_GL_IMPLEMENTATION "c-api/athena_gl.cpp")
	endif()
else()
	set(ATHENA_GL_IMPLEMENTATION "")
endif()

if ("${CMAKE_BUILD_TYPE}" STREQUAL "" OR "${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
	add_subdirectory(./tests)
else()
	message("${PROJECT_NAME}: tests will be ignored!")
endif()

add_executable(${PROJECT_NAME}
    ${ATHENA_GL_IMPLEMENTATION})

set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (SDL2_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC SDL2::SDL2 SDL2::SDL2main)
endif()

if (OpenGL_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC OpenGL::GL)
endif()

target_link_libraries(${PROJECT_NAME} PUBLIC athena)
