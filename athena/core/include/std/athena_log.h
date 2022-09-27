#ifndef _ATHENA_LOG_INCLUDE_GUARD_
#define _ATHENA_LOG_INCLUDE_GUARD_

#ifndef NDEBUG
	#ifdef ATHENA_LOG
		#define ATHENA_MESSAGE(format_string, ...) \
			printf(format_string, ##__VA_ARGS__);  \
			printf("\n");
	#endif
#endif

#endif