#ifndef _ATHENA_API_INCLUDE_GUARD_
#define _ATHENA_API_INCLUDE_GUARD_

#include "std/athena_string.h"

#ifdef __cplusplus
extern "C"
{
#endif
	void* athena_initialize_library();
	void athena_shutdown_library(void* p_library);

	bool athena_context_create_session(
		void* p_context, athena_string session_name);
	void* athena_context_get_session(
		void* p_context, athena_string session_name);
	void athena_context_destroy_session(
		void* p_context, athena_string session_name);

	bool athena_session_create_document(
		void* p_session, athena_string document_name);
	bool athena_session_load_document(
		void* p_session, const athena_char_t* p_string_full_path_to_file);
	void athena_session_delete_document(
		void* p_session, athena_string document_name);
#ifdef __cplusplus
}
#endif

#endif