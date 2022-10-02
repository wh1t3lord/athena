#include "../athena.h"

#include <GLFW/glfw3.h>

int main()
{
	auto* p_context = athena_initialize_library();

	athena_shutdown_library(p_context);

	return 0;
}