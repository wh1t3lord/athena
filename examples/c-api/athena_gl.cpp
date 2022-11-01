#include "../../athena/athena.h"

#include <SDL2/SDL.h>

#ifdef __cplusplus
	#include <iostream>
#else
	#include <stdio.h>
#endif

#undef main

int main()
{
	athena_handle_t context = athena_initialize_library();

	const char* p_utf8_live_example_string = ATHENA_TEXT("Hello Αθηνά!");

#ifdef __cplusplus
	std::cout << p_utf8_live_example_string << std::endl;
#else
	printf("%s \n", p_utf8_live_example_string);
#endif

	athena_context_create_session(context, ATHENA_TEXT("Αθηνά"));

	athena_initialize_ecs(context, 0, true);

	athena_handle_t session =
		athena_context_get_session(context, ATHENA_TEXT("Αθηνά"));

	athena_session_create_document(
		session, ATHENA_TEXT("sünnipäevanädalalõpupeopärastlõunaväsimatus"));

	// suppose that user has own file system and own file management in his
	// engine/game engine/editor and other application that operates with pathes
	// in this case we just use really trivial pathes
	bool status = athena_session_load_document(
		session, ATHENA_TEXT("sünnipäevanädalalõpupeopärastlõunaväsimatus"),

#ifdef __cplusplus
		ATHENA_TEXT("data/simple.html")
#else
		ATHENA_TEXT("../data/simple.html")
#endif
	);

	if (status)
	{
		athena_handle_t document = athena_session_get_document(session,
			ATHENA_TEXT("sünnipäevanädalalõpupeopärastlõunaväsimatus"));

		athena_ecs_add_component_to_document(
			context, document, kComponent_CSS_Standard_1_0);
		athena_ecs_add_component_to_document(
			context, document, kComponent_Validation_HTML_2_0);

		status = athena_document_load_css(document);
	}

	athena_shutdown_library(context);

	return 0;
}