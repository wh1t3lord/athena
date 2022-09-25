#ifndef _ATHENA_LIBRARY_INCLUDE_GUARD_
#define _ATHENA_LIBRARY_INCLUDE_GUARD_

class athena_context_t
{
public:
	athena_context_t(void) {}
	~athena_context_t(void) {}
};

athena_context_t* athena_initialize_library();
void athena_shutdown_library(athena_context_t* p_library);

#endif