#include "../include/athena_session.h"
#include "../include/athena_document.h"

#include <assert.h>

athena_session_t::athena_session_t(athena_string session_name) :
	m_session_name{session_name}
{
}

athena_session_t::~athena_session_t(void)
{
	for (const auto& [hash_of_string, p_document] : this->m_documents)
	{
		if (p_document)
		{
			delete p_document;
		}
	}

	this->m_documents.clear();
}

bool athena_session_t::create_document(
	athena_string document_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
#ifdef ATHENA_USE_ICU
	icu::UnicodeString documentname = document_name;

	assert(documentname.isEmpty() == false &&
		"you can't pass an empty string here");

	int32_t hash = documentname.hashCode();

	if (this->m_documents.find(hash) == this->m_documents.end())
	{
		this->m_documents[hash] = new athena_document_t(document_name);
	}
	else
	{
		return false;
	}

#endif

	return true;
}

bool athena_session_t::load_document(
	const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return true;
}

const athena_char_t* athena_session_t::get_session_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
#ifdef ATHENA_USE_ICU
	return this->m_session_name.getBuffer();
#else
	return "enable_icu_library_for_working_this_method";
#endif
}