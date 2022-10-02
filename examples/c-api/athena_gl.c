#include "../../athena.h"

#include <GLFW/glfw3.h>

int main()
{
	athena_handle_t context = athena_initialize_library();

	athena_context_create_session(context, ATHENA_TEXT("sas"));

	athena_session_create_document(
		athena_context_get_session(context, ATHENA_TEXT("sas")),
		ATHENA_TEXT("test"));

	athena_shutdown_library(context);

	return 0;
}