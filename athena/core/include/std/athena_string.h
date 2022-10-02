#ifndef _ATHENA_STRING_INCLUDE_GUARD_
#define _ATHENA_STRING_INCLUDE_GUARD_

#ifdef ATHENA_ICU

	#define ATHENA_USE_ICU
	#include <unicode/ustring.h>
	#include <unicode/utypes.h>

	#include <unicode/unistr.h>

	#define ATHENA_TEXT(text) L##text

typedef UChar athena_string[256];
typedef UChar athena_char_t;
#else
	#define ATHENA_TEXT(text) text

typedef char athena_string[256];
typedef char athena_char_t;
#endif

#endif