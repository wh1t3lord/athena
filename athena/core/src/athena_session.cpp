#include "../include/athena_session.h"

athena_session_t::athena_session_t(const athena_string& session_name) :
	m_session_name{session_name}
{
}

athena_session_t::~athena_session_t(void) {}

bool athena_session_t::load_document(
	const athena_path& relative_or_full_path_to_file)
	ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return true;
}

const athena_string& athena_session_t::get_session_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_session_name;
}