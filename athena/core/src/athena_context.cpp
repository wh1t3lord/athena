#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"

#include <assert.h>

athena_context_t::athena_context_t(void) : m_p_manager_freetype{} {}

athena_context_t::~athena_context_t(void)
{
	for (const auto& [string_hash_code, p_session] : this->m_sessions)
	{
		delete p_session;
	}
}

void athena_context_t::set_manager_freetype(
	athena_freetype_t* p_manager) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_p_manager_freetype = p_manager;
}

athena_freetype_t* athena_context_t::get_manager_freetype(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_p_manager_freetype;
}

athena_session_t* athena_context_t::create_session(
	const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_session_t* p_result{};

	if (this->m_sessions.find(session_name) == this->m_sessions.end())
	{
		p_result = new athena_session_t(session_name);
		this->m_sessions[session_name] = p_result;
	}
	else
	{
		p_result = this->m_sessions.at(session_name);
		assert(p_result && "you can't store an invalid session here");
	}

	return p_result;
}

athena_session_t* athena_context_t::get_session(
	const athena_string sessionname) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_session_t* p_result{};

	std::string_view session_name = sessionname;

	if (session_name.empty())
		return p_result;

	if (this->m_sessions.find(sessionname) == this->m_sessions.end())
		return p_result;

	p_result = this->m_sessions.at(sessionname);

	assert(p_result &&
		"you got an nullptr from m_sessions, can't be, some data is "
	    "corrupted!");

	return p_result;
}