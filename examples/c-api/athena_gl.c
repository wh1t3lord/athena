#include "../../athena.h"

#include <GLFW/glfw3.h>

int main()
{
	auto* p_context = athena_initialize_library();

	athena_context_create_session(p_context, "sas");
	
	athena_session_create_document(
		athena_context_get_session(p_context, "sas"), "test");

	athena_shutdown_library(p_context);

	return 0;
}