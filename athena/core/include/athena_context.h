#ifndef _ATHENA_LIBRARY_INCLUDE_GUARD_
#define _ATHENA_LIBRARY_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_unordered_map.h"
#include "athena_preprocessor.h"
#include "athena_ecs.h"

class athena_freetype_t;
class athena_session_t;

class athena_context_t
{
public:
	athena_context_t(void);
	~athena_context_t(void);

	void set_manager_freetype(
		athena_freetype_t* p_manager) ATHENA_CPP_KEYWORD_NOEXCEPT;
	athena_freetype_t* get_manager_freetype(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	athena_session_t* create_session(
		const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
	athena_session_t* get_session(
		const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void register_default_ecs(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	void register_default_components(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	void register_default_systems(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	athena_freetype_t* m_p_manager_freetype;
	athena_unordered_map<std::string, athena_session_t*> m_sessions;
	athena_unordered_map<athena_entity_t, athena_callback_add_component>
		m_callbacks_for_adding_components;
	athena_unordered_map<athena_entity_t, athena_callback_delete_component>
		m_callbacks_for_deleting_components;
};

#endif