#ifndef _ATHENA_PREPROCESSOR_INCLUDE_GUARD_
#define _ATHENA_PREPROCESSOR_INCLUDE_GUARD_

#define ATHENA_USE_CACHE_FONT_TO_SIZE 108

// TODO: move to cmake for generating
#define ATHENA_USE_HREF_STRING_LENGTH_FOR_PARSING 2000

// TODO: add cmake overload thing or just add posibility for disabling it
#define ATHENA_CPP_KEYWORD_NOEXCEPT noexcept
#define ATHENA_CPP_KEYWORD_OVERRIDE override


#define ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_LENGTH 128
#define ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_AMOUNT 3

#ifdef ATHENA_FREETYPE
	#define ATHENA_USE_FREETYPE

	// TODO: make configuratiable from cmake
	#define ATHENA_USE_FREETYPE_FACE_COUNT 3
#endif

#ifdef ATHENA_HTML_PARSER
	#define ATHENA_USE_HTML_PARSER
	#define ATHENA_TEXT_XERCES(text) u##text
#endif

#ifdef ATHENA_ANTLR4
	#define ATHENA_USE_ANTLR4
#endif

#ifdef ATHENA_FILESYSTEM
	#define ATHENA_USE_FILESYSTEM
#endif

#ifndef NDEBUG
	#define ATHENA_DEBUG
#endif

#endif