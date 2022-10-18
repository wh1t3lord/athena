#ifndef _ATHENA_API_INCLUDE_GUARD_
#define _ATHENA_API_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "athena_ecs.h"
#include "athena_ecs_components_css.h"

#ifndef __cplusplus
	#include <stdbool.h>
#endif

typedef struct athena_handle_t
{
	void* m_p_data;
	int m_type;
} athena_handle_t;

#ifdef __cplusplus
extern "C"
{
#endif
	athena_handle_t athena_initialize_library();
	void athena_shutdown_library(athena_handle_t library);

	bool athena_context_create_session(
		athena_handle_t context, const athena_string session_name);
	athena_handle_t athena_context_get_session(
		athena_handle_t context, const athena_string session_name);
	void athena_context_destroy_session(
		athena_handle_t context, const athena_string session_name);

	bool athena_session_create_document(
		athena_handle_t session, const athena_string document_name);
	bool athena_session_load_document(athena_handle_t session,
		const athena_string document_name,
		const athena_char_t*
			p_string_full_path_to_file_or_document_string_loaded_from_file_by_user);
	void athena_session_delete_document(
		athena_handle_t session, const athena_string document_name);
	athena_handle_t athena_session_get_document(
		athena_handle_t session, const athena_string document_name);

	bool athena_document_load_css(athena_handle_t document);


#ifdef __cplusplus
}
#endif

#endif