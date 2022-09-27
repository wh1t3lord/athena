#ifndef _ATHENA_STRING_INCLUDE_GUARD_
#define _ATHENA_STRING_INCLUDE_GUARD_

#ifdef ATHENA_ICU

	#define ATHENA_USE_ICU
	#include <unicode/unistr.h>

using athena_string = icu::UnicodeString;
#else
#include <string>
using athena_string = std::string;
#endif

#endif