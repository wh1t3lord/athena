#ifndef _ATHENA_PREPROCESSOR_INCLUDE_GUARD_
#define _ATHENA_PREPROCESSOR_INCLUDE_GUARD_

#define ATHENA_USE_CACHE_FONT_TO_SIZE 96

#ifndef NDEBUG
	#define ATHENA_MESSAGE(format_string, ...) \
		printf(format_string, ##__VA_ARGS__);  \
		printf("\n");
#endif

#endif