cmake_minimum_required(VERSION 3.19.3)

project(athena VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Freetype)
find_package(unofficial-gumbo)
find_package(ICU COMPONENTS uc)

if ("${ATHENA_ANTLR4_ENABLE}" STREQUAL "" OR "${ATHENA_ANTLR4_ENABLE}" STREQUAL "ON")
	find_package(antlr4-runtime)

	if (antlr4-runtime_FOUND)
		message("${PROJECT_NAME}: ANTL4 was found!")
		list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_ANTLR4)
		list(APPEND ATHENA_CSS3_PARSER_FILES 
		"athena/parser.css3/include/css3BaseListener.h"
		"athena/parser.css3/include/css3Lexer.h"
		"athena/parser.css3/include/css3Listener.h"
		"athena/parser.css3/include/css3Parser.h"
		"athena/parser.css3/src/css3BaseListener.cpp"
		"athena/parser.css3/src/css3Lexer.cpp"
		"athena/parser.css3/src/css3Listener.cpp"
		"athena/parser.css3/src/css3Parser.cpp")
	else()
		message("${PROJECT_NAME}: ! can't find ANTLR4! (css3 parser is not accessible)")
	endif()
else()
	message("${PROJECT_NAME}: ! disabled antlr4")
endif()

if ("${ATHENA_BOOST_SPIRIT_ENABLE}" STREQUAL "" OR "${ATHENA_ANTLR4_ENABLE}" STREQUAL "OFF" OR "${ATHENA_BOOST_SPIRIT_ENABLE}" STREQUAL "ON")
	find_package(Boost)

	if (Boost_FOUND)
		message("${PROJECT_NAME}: Boost.Spirit was found!")

		list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_BOOST_SPIRIT)
	else()
		message("${PROJECT_NAME}: ! can't find Boost.Spirit package")
	endif()
else()
	message("${PROJECT_NAME}: ! you must define library for CSS parsing. Boost spirit is not enabled.")
endif()

list(APPEND ATHENA_CSS3_PARSER_FILES 
	"athena/parser.css3/include/athena_css_parser.h"
	"athena/parser.css3/src/athena_css_parser.cpp")

list(APPEND ATHENA_CSS2_PARSER_FILES 
	"athena/parser.css2/include/athena_css_parser.h"
	"athena/parser.css2/src/athena_css_parser.cpp")

list(APPEND ATHENA_CSS1_PARSER_FILES 
	"athena/parser.css1/include/athena_css_parser.h"
	"athena/parser.css1/src/athena_css_parser.cpp")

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

if (ICU_FOUND)
	message("${PROJECT_NAME}: ICU was found!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_ICU)
else()
	message("${PROJECT_NAME}: ! can't find ICU")
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "")
	set(ATHENA_FILESYSTEM "ON")
endif()

if ("${ATHENA_LOG}" STREQUAL "ON")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_LOG)
endif()

if ("${ATHENA_FILESYSTEM}" STREQUAL "ON")
	message("${PROJECT_NAME}: Filesystem is enabled!")
	list(APPEND ATHENA_OUTPUT_FLAGS -DATHENA_FILESYSTEM)
endif()

set(ATHENA_ECS_COMPONENTS_FILES 
	"athena/core/include/athena_ecs_components_css.h")

set(ATHENA_STD_FILES 
	"athena/core/include/std/athena_fstream.h"
	"athena/core/include/std/athena_string.h"
	"athena/core/include/std/athena_log.h"
	"athena/core/include/std/athena_filesystem_path.h"
	"athena/core/include/std/athena_unordered_map.h")

add_library(${PROJECT_NAME} STATIC
	"athena.h"
	${ATHENA_CSS1_PARSER_FILES}
	${ATHENA_CSS2_PARSER_FILES}
	${ATHENA_CSS3_PARSER_FILES}
	${ATHENA_ECS_COMPONENTS_FILES}
	${ATHENA_STD_FILES}
	"athena/core/include/athena_core.h"
	"athena/core/include/athena_filesystem.h"
	"athena/core/include/athena_freetype.h"
	"athena/core/include/athena_context.h"
	"athena/core/include/athena_preprocessor.h"
	"athena/core/include/athena_session.h"
	"athena/core/include/athena_document.h"
	"athena/core/include/athena_api.h"
	"athena/core/src/athena_filesystem.cpp"
	"athena/core/src/athena_freetype.cpp"
	"athena/core/src/athena_context.cpp"
	"athena/core/src/athena_session.cpp"
	"athena/core/src/athena_document.cpp"
	"athena/core/src/athena_api.cpp"
)

source_group("Parsers/CSS1" FILES ${ATHENA_CSS1_PARSER_FILES})
source_group("Parsers/CSS2" FILES ${ATHENA_CSS2_PARSER_FILES})
source_group("Parsers/CSS3" FILES ${ATHENA_CSS3_PARSER_FILES})
source_group("ECS/Components/CSS" FILES ${ATHENA_ECS_COMPONENTS_FILES})
source_group("Standard containers" FILES ${ATHENA_STD_FILES})

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ATHENA_OUTPUT_FLAGS})

if (Freetype_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
endif()

if (unofficial-gumbo_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC unofficial::gumbo::gumbo)
endif()

if (ICU_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC ICU::uc)
endif()

if (antlr4-runtime_FOUND)
	if (WIN32)
		target_link_libraries(${PROJECT_NAME} PUBLIC antlr4_shared)
	else()
		target_link_libraries(${PROJECT_NAME} PUBLIC antlr4_static)
	endif()
endif()

if (Boost_FOUND)
	target_link_libraries(${PROJECT_NAME} PUBLIC Boost::boost)
endif()