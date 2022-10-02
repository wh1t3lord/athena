#include "../include/athena_api.h"
#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"

#include <assert.h>

void* athena_initialize_library()
{
	athena_context_t* p_context = new athena_context_t();

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = new athena_freetype_t();
	p_freetype->initialize();
	p_context->set_manager_freetype(p_freetype);
#endif

	return p_context;
}

void athena_shutdown_library(void* p_library)
{
	assert(p_library &&
		"you must pass a valid pointer of athena_context_t. Context wasn't "
		"initialized or it was deleted!");

	athena_context_t* p_context = static_cast<athena_context_t*>(p_library);

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = p_context->get_manager_freetype();
	p_freetype->shutdown();

	delete p_freetype;
#endif

	delete p_context;
}

bool athena_context_create_session(void* p_context, athena_string session_name)
{
	assert(p_context && "you can't pass an invalid context here");

	athena_context_t* p_ctx = static_cast<athena_context_t*>(p_context);

	auto* p_result = p_ctx->create_session(session_name);

	return !!(p_result);
}

void* athena_context_get_session(void* p_context, athena_string session_name)
{
	assert(p_context && "you can't pass an invalid context here");

	athena_session_t* p_result{};

	athena_context_t* p_ctx = static_cast<athena_context_t*>(p_context);

	p_result = p_ctx->get_session(session_name);

	return p_result;
}

void athena_context_destroy_session(void* p_context, athena_string session_name)
{
}

bool athena_session_create_document(
	void* session, athena_string document_name)
{
	assert(session && "you must pass a valid pointer of session");

	athena_session_t* p_session = static_cast<athena_session_t*>(session);

	bool status = p_session->create_document(document_name);

	return status;
}

bool athena_session_load_document(
	void* session, const athena_char_t* p_string_full_path_to_file)
{
	assert(session && "you must pass a valid pointer of session");

	athena_session_t* p_session = static_cast<athena_session_t*>(session);

	bool status = p_session->load_document(p_string_full_path_to_file);

	return status;
}

void athena_session_delete_document(
	void* p_session, athena_string document_name)
{
}
