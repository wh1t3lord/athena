cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(XercesC)

if ("${ATHENA_ANTLR4_ENABLE}" STREQUAL "" OR "${ATHENA_ANTLR4_ENABLE}" STREQUAL "ON")
	find_package(antlr4-runtime)

	if (antlr4-runtime_FOUND)
		message("${PROJECT_NAME}: ANTL4 was found!")
		list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_ANTLR4)
		list(APPEND ATHENA_CSS_PARSER_FILES	 
		"athena/core/include/css3BaseListener.h"
		"athena/core/include/css3Lexer.h"
		"athena/core/include/css3Listener.h"
		"athena/core/include/css3Parser.h"
		"athena/core/src/css3BaseListener.cpp"
		"athena/core/src/css3Lexer.cpp"
		"athena/core/src/css3Listener.cpp"
		"athena/core/src/css3Parser.cpp")
	else()
		message("${PROJECT_NAME}: ! can't find ANTLR4! (css3 parser is not accessible)")
	endif()
else()
	message("${PROJECT_NAME}: ! disabled antlr4")
endif()

if (Freetype_FOUND)
	message("${PROJECT_NAME}: Freetype was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FREETYPE)
else()
	message("${PROJECT_NAME}: ! can't find freetype library!")
endif()

if (XercesC_FOUND)
	message("${PROJECT_NAME}: xerces (html parser) was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_HTML_PARSER)
else()
	message("${PROJECT_NAME}: ! can't find xerces")
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "")
	set(ATHENA_FILESYSTEM "ON")
endif()

if ("${ATHENA_LOG}" STREQUAL "" OR "${ATHENA_LOG}" STREQUAL "ON")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_LOG)
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "ON")
	message("${PROJECT_NAME}: Filesystem is enabled!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FILESYSTEM)
endif()

set(ATHENA_ECS_COMPONENTS_FILES 
	"athena/core/include/athena_ecs_components_css.h"
	"athena/core/include/athena_ecs.h")

set(ATHENA_STD_FILES 
	"athena/core/include/std/athena_fstream.h"
	"athena/core/include/std/athena_string.h"
	"athena/core/include/std/athena_log.h"
	"athena/core/include/std/athena_filesystem_path.h"
	"athena/core/include/std/athena_unordered_map.h"
	"athena/core/include/std/athena_queue.h"
	"athena/core/include/std/athena_unordered_set.h")

add_library(${PROJECT_NAME} STATIC
	"athena/athena.h"
	${ATHENA_CSS_PARSER_FILES}
	${ATHENA_ECS_COMPONENTS_FILES}
	${ATHENA_STD_FILES}
	"athena/core/include/athena_core.h"
	"athena/core/include/athena_freetype.h"
	"athena/core/include/athena_context.h"
	"athena/core/include/athena_preprocessor.h"
	"athena/core/include/athena_session.h"
	"athena/core/include/athena_document.h"
	"athena/core/include/athena_api.h"
	"athena/core/include/athena_document_css_engine.h"
	"athena/core/src/athena_freetype.cpp"
	"athena/core/src/athena_context.cpp"
	"athena/core/src/athena_session.cpp"
	"athena/core/src/athena_document.cpp"
	"athena/core/src/athena_api.cpp"
	"athena/core/src/athena_document_css_engine.cpp"
)

source_group("Parsers/CSS" FILES ${ATHENA_CSS_PARSER_FILES})
source_group("ECS/Components" FILES ${ATHENA_ECS_COMPONENTS_FILES})
source_group("Standard containers" FILES ${ATHENA_STD_FILES})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (Freetype_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
endif()

if (XercesC_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC XercesC::XercesC)
endif()

if (antlr4-runtime_FOUND)
	if (WIN32)
		target_link_libraries(${PROJECT_NAME} PUBLIC antlr4_shared)
	else()
		target_link_libraries(${PROJECT_NAME} PUBLIC antlr4_static)
	endif()
endif()