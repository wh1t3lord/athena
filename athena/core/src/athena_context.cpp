#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"

#include <assert.h>

athena_context_t* athena_initialize_library()
{
	athena_context_t* p_context = new athena_context_t();

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = new athena_freetype_t();
	p_freetype->initialize();
	p_context->set_manager_freetype(p_freetype);
#endif

	return p_context;
}

void athena_shutdown_library(athena_context_t* p_library)
{
	assert(p_library &&
		"you must pass a valid pointer of athena_context_t. Context wasn't "
		"initialized or it was deleted!");

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = p_library->get_manager_freetype();
	p_freetype->shutdown();

	delete p_freetype;
#endif
}

athena_context_t::athena_context_t(void) : m_p_manager_freetype{} {}

athena_context_t::~athena_context_t(void)
{
	for (const auto& [string_hash_code, session_instance] : this->m_sessions)
	{
		delete session_instance;
	}
}

void athena_context_t::set_manager_freetype(
	athena_freetype_t* p_manager) ATHENA_CPP_KEYWORD_NOEXCEPT
{
}

athena_freetype_t* athena_context_t::get_manager_freetype(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_p_manager_freetype;
}

athena_session_t* athena_context_t::create_session(
	const athena_string& session_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	assert(session_name.isEmpty() == false && "you can't pass an empty string here");

	athena_session_t* p_result{};

	int32_t hash = session_name.hashCode();
	if (this->m_sessions.find(hash) == this->m_sessions.end())
	{
		p_result = new athena_session_t(session_name);
		this->m_sessions[hash] = p_result;
	}
	else
	{
		p_result = this->m_sessions.at(hash);
		assert(p_result && "you can't store an invalid session here");
	}

	return p_result;
}

athena_session_t* athena_context_t::get_session(
	const athena_string& session_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_session_t* p_result{};

	if (session_name.isEmpty())
		return p_result;

	int32_t hash = session_name.hashCode();
	if (this->m_sessions.find(hash) == this->m_sessions.end())
		return p_result;

	p_result = this->m_sessions.at(hash);

	assert(p_result && "you can't have an invalid pointer here!!!!");

	return p_result;
}