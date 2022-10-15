#ifndef _ATHENA_PREPROCESSOR_INCLUDE_GUARD_
#define _ATHENA_PREPROCESSOR_INCLUDE_GUARD_

#define ATHENA_USE_CACHE_FONT_TO_SIZE 108

// TODO: add cmake overload thing or just add posibility for disabling it
#define ATHENA_CPP_KEYWORD_NOEXCEPT noexcept
#define ATHENA_CPP_KEYWORD_OVERRIDE override

#ifdef ATHENA_FREETYPE
	#define ATHENA_USE_FREETYPE

	// TODO: make configuratiable from cmake
	#define ATHENA_USE_FREETYPE_FACE_COUNT 3
#endif

#ifdef ATHENA_HTML_PARSER
	#define ATHENA_USE_HTLM_PARSER
#endif

#ifdef ATHENA_ANTLR4
	#define ATHENA_USE_ANTLR4
#endif

#ifdef ATHENA_FILESYSTEM
	#define ATHENA_USE_FILESYSTEM
#endif

#ifdef ATHENA_BOOST_SPIRIT
	#define ATHENA_USE_BOOST_SPIRIT
#endif

#endif