#include "../../athena/athena.h"

#include <SDL2/SDL.h>

#ifdef __cplusplus
	#include <iostream>
#endif

#undef main

int main()
{
#ifdef __cplusplus
	std::cout << "Hello world!" << std::endl;
#endif

	athena_handle_t context = athena_initialize_library();

	athena_context_create_session(context, ATHENA_TEXT("sas"));

	athena_handle_t session =
		athena_context_get_session(context, ATHENA_TEXT("sas"));

	athena_session_create_document(session, ATHENA_TEXT("test"));

	// suppose that user has own file system and own file management in his
	// engine/game engine/editor and other application that operates with pathes
	// in this case we just use really trivial pathes
	bool status = athena_session_load_document(
		session, ATHENA_TEXT("test"), ATHENA_TEXT("../data/simple.html"));

	if (status)
	{
		athena_handle_t document =
			athena_session_get_document(session, ATHENA_TEXT("test"));

		status = athena_document_load_css(document);
	}

	athena_shutdown_library(context);

	return 0;
}