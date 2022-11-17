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

	/// \~english @brief This method is required to be called, but user can pass
	/// his own callback. But the functionality of callback depends on flag. If
	/// the flag (need_to_add_standard_components_from_athena_library) is true
	/// it means that library will add standard components and implementations
	/// of everything features what library has (and implemented). So every
	/// component of library will be accessed and valid. Also user can add new
	/// components and systems or override them, just like overwrite them and
	/// replace with his implementations. If the flag is false it means that
	/// user can specify his own components, systems that will be used for
	/// execution.
	/// @param context This handle must contain valid instance of
	/// athena_context_t and its validator int id must represent that type
	/// @param p_callback the user callback, this value can be NULL (e.g.
	/// nullptr if it is C++) or user can pass a callback. The content of
	/// callback depends of flag. If flag true it means that user try to add NEW
	/// functionality to library (or override some components, otherwise it is
	/// better to set flag to false). If false it means that user must provide
	/// his own systems and components, because in such case library will not
	/// add systems and components for proper execution of library.
	/// @param need_to_add_standard_components_from_athena_library if it is true
	/// it means that user's callback can contain new components and systems or
	/// replace some existed, otherwise user sets to false and all standard
	/// components and systems that library provides will not be added by
	/// default.
	///
	/// \~russian
	void athena_initialize_ecs(athena_handle_t context,
		athena_callback_user_initialize_ecs p_callback,
		bool need_to_add_standard_components_from_athena_library);

	bool athena_ecs_add_component_to_document(athena_handle_t context,
		athena_handle_t document, eAthenaECSComponentID component_id);
	void* athena_ecs_get_component_from_document(
		athena_handle_t document, eAthenaECSComponentID component_id);
	bool athena_ecs_delete_component_to_document(athena_handle_t context,
		athena_handle_t document, eAthenaECSComponentID component_id);

	void athena_ecs_add_component_to_document_tag(
		athena_handle_t tag, eAthenaECSComponentID component_id);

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
	void athena_session_set_width(athena_handle_t session, float width);
	void athena_session_set_height(athena_handle_t session, float height);

	bool athena_document_load_css(athena_handle_t document);
	void athena_document_validate(athena_handle_t document);
	void athena_document_update(athena_handle_t document);

	const athena_char_t* athena_translate_enum_athenaecscomponentid(
		eAthenaECSComponentID id);
	const athena_char_t* athena_translate_enum_athenacssdeclarationcolorkeyword(
		eAthenaCSSDeclarationColorKeyword keyword);

#ifdef __cplusplus
}
#endif

#endif