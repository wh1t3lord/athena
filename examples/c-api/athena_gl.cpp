#include "../../athena.h"

#include <SDL2/SDL.h>

#ifdef __cplusplus
	#include <iostream>
#else
	#include <stdio.h>
#endif

#ifdef _WIN32
	#include <Windows.h>
#endif

#undef main

SDL_Window* g_pWindow;
SDL_Surface* g_pSurface;

bool init_sdl2(void)
{
	if (SDL_Init(SDL_INIT_VIDEO) < 0)
		return false;

	SDL_DisplayMode mode;

	SDL_GetCurrentDisplayMode(0, &mode);

	g_pWindow = SDL_CreateWindow("Athena demo - SDL", SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED, mode.w, mode.h, SDL_WINDOW_SHOWN);

	if (!g_pWindow)
		return false;

	g_pSurface = SDL_GetWindowSurface(g_pWindow);

	SDL_FillRect(
		g_pSurface, 0, SDL_MapRGB(g_pSurface->format, 0xFF, 0xFF, 0xFF));
	SDL_UpdateWindowSurface(g_pWindow);
	SDL_MaximizeWindow(g_pWindow);

	return true;
}

int main()
{
	if (!init_sdl2())
		return -1;

	athena_handle_t context = athena_initialize_context();

	const char* p_utf8_live_example_string = ATHENA_TEXT("Hello Αθηνά!");

#ifdef _WIN32
	SetConsoleOutputCP(65001);
#endif

#ifdef __cplusplus
	std::cout << p_utf8_live_example_string << std::endl;
#else
	printf("%s \n", p_utf8_live_example_string);
#endif

	/*
	athena_context_create_session(context, ATHENA_TEXT("Αθηνά"));

	athena_initialize_ecs(context, 0, true);

	athena_handle_t session =
	    athena_context_get_session(context, ATHENA_TEXT("Αθηνά"));

	athena_session_create_document(
	    session, ATHENA_TEXT("sünnipäevanädalalõpupeopärastlõunaväsimatus"));

	int width, height;
	SDL_GetWindowSize(g_pWindow, &width, &height);
	athena_session_set_width(session, width);
	athena_session_set_height(session, height);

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

	// after loading html, we need to initialize our document with components
	// and other stuff
	if (status)
	{
	    athena_handle_t document = athena_session_get_document(session,
	        ATHENA_TEXT("sünnipäevanädalalõpupeopärastlõunaväsimatus"));

	    athena_ecs_add_component_to_document(
	        context, document, kComponent_CSS_Standard_1_0);
	    athena_ecs_add_component_to_document(
	        context, document, kComponent_Validation_HTML_2_0);

	    athena_document_validate(document);
	    athena_document_update(document);

	    // TODO: first you need to implement default CSS 1.0 for HTML 2.0 after
	    // that we need to test loading css and how it will apply to current
	    // document status = athena_document_load_css(document);
	}
	*/
	// every game engine can have own "loop" so let's implement

	SDL_Event event;
	bool is_quit = false;

	while (is_quit == false)
	{
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_QUIT)
			{
				is_quit = true;
			}
		}
	}

	athena_shutdown_context(context);

	return 0;
}