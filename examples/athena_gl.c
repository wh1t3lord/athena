#define ATHENA_IMPLEMENTATION

#ifndef NDEBUG
    #define ATHENA_LOG
#endif

#include "../athena.h"

int main()
{
    athena_library_t* p_handle = athena_initialize_library();
    athena_shutdown_library(p_handle);

    return 0;
}