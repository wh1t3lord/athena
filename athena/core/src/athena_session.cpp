#include "../include/athena_session.h"
#include "../include/athena_document.h"
#include "../include/std/athena_log.h"
#include "../include/athena_context.h"

#include <assert.h>

athena_session_t::athena_session_t(
	athena_context_t* p_context, const athena_string session_name) :
	m_number_of_documents{},
	m_p_context{p_context}, m_session_name{session_name}
{
	assert(this->m_p_context &&
		"you can't pass an empty athena_contetx_t* instance");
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

void athena_session_t::set_width(float width)
{
	this->m_width = width;
}

float athena_session_t::get_width(void) const
{
	return this->m_width;
}

void athena_session_t::set_height(float height)
{
	this->m_height = height;
}

float athena_session_t::get_height(void) const
{
	return this->m_height;
}

bool athena_session_t::create_document(
	const athena_string documentname) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	std::string_view document_name = documentname;

	assert(document_name.empty() == false &&
		"you can't pass an empty string as documentname in "
		"athena_session_t::create_document. Pass a not empty string for "
		"resolving this assert.");

	if (this->m_documents.find(documentname) == this->m_documents.end())
	{
		++this->m_number_of_documents;
		this->m_documents[documentname] = new athena_document_t(
			this->m_p_context, documentname, this->m_number_of_documents);
	}
	else
	{
		return false;
	}

	return true;
}

bool athena_session_t::load_document(const athena_string documentname,
	const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool status{};
	athena_document_t* p_document{};

	assert(full_path_to_file.empty() == false &&
		"you can't pass an empty file path here");

	std::string_view document_name = documentname;

	assert(document_name.empty() == false &&
		"you must pass a not empty string here (document_name)");

	assert(this->m_documents.find(documentname) != this->m_documents.end() &&
		"you must have a registered (created) document by name");

	p_document = this->m_documents.at(documentname);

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
	return this->m_session_name.c_str();
}

athena_document_t* athena_session_t::get_document(
	const athena_string documentname) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_document_t* result{};

	std::string_view document_name = documentname;

	assert(
		document_name.empty() == false && "you passed an empty document name.");
	assert(this->m_documents.find(documentname) != this->m_documents.end() &&
		"can't find a document by name");

	result = this->m_documents.at(documentname);

	return result;
}