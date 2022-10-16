#include "../include/athena_session.h"
#include "../include/athena_document.h"
#include "../include/std/athena_log.h"

#include <assert.h>

athena_session_t::athena_session_t(const athena_string session_name) :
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
	const athena_string document_name) ATHENA_CPP_KEYWORD_NOEXCEPT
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

bool athena_session_t::load_document(const athena_string documentname,
	const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool status{};
	athena_document_t* p_document{};

	assert(full_path_to_file.empty() == false &&
		"you can't pass an empty file path here");

#ifdef ATHENA_USE_ICU
	icu::UnicodeString document_name = documentname;

	assert(document_name.isEmpty() == false &&
		"you must pass a not empty document indentifier (your document name "
		"string is empty)!");

	assert(this->m_documents.find(document_name.hashCode()) !=
			this->m_documents.end() &&
		"you must have a registered (created) document by name");

	p_document = this->m_documents.at(document_name.hashCode());
#else
	std::string document_name = documentname;

	assert(document_name.empty() == false &&
		"you must pass a not empty string here (document_name)");

	assert(this->m_documents.find(document_name) != this->m_documents.end() &&
		"you must have a registered (created) document by name");

	p_document = this->m_documents.at(document_name);
#endif

	assert(p_document &&
		"you must have a valid pointer to athena_document_t (probably "
		"corrupted data)!");

#ifdef ATHENA_USE_FILESYSTEM
	status = std::filesystem::is_directory(full_path_to_file);

	if (status)
	{
		ATHENA_MESSAGE("! failed to load document because your path specifies "
					   "the directory: {}",
			full_path_to_file);
		status = false;
		return status;
	}

	if (full_path_to_file.is_relative())
	{
		status = std::filesystem::exists(
			std::filesystem::absolute(full_path_to_file));

		if (status)
		{
			status = p_document->load_htlm(
				std::filesystem::absolute(full_path_to_file));
		}
	}
	else
	{
		status = std::filesystem::exists(full_path_to_file);

		if (status)
		{
			status = p_document->load_htlm(full_path_to_file);
		}
	}

	if (status == false)
	{
		ATHENA_MESSAGE("! failed to load document by the following path: {}",
			full_path_to_file);
		return status;
	}
#else
	status = p_document->load_htlm(full_path_to_file);
#endif

	return status;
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

athena_document_t* athena_session_t::get_document(
	const athena_string documentname) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_document_t* result{};

#ifdef ATHENA_USE_ICU
	icu::UnicodeString document_name = documentname;

	assert(document_name.isEmpty() == false &&
		"you pass an empty document name. Session can't find a such document "
	    "without name!");

	assert(this->m_documents.find(document_name.hashCode()) !=
			this->m_documents.end() &&
		"can't find a document by name");

	result = this->m_documents.at(document_name.hashCode());
#else
	std::string document_name = documentname;

	assert(
		document_name.empty() == false && "you passed an empty document name.");
	assert(this->m_documnets.find(document_name) != this->m_documents.end() &&
		"can't find a document by name");

	result = this->m_documents.at(document_name);
#endif

	return result;
}