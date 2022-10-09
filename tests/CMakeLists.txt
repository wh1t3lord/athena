cmake_minimum_required(VERSION 3.19.3)

project(athena.tests VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(../ athena)

add_executable(${PROJECT_NAME}
    "main.cpp")

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})
target_link_libraries(${PROJECT_NAME} PUBLIC athena)
set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})