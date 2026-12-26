#define main from_memory_c99_main
#include "from_memory_smoke.c"
#undef main

int main(int argc, char** argv)
{
    return from_memory_c99_main(argc, argv);
}
