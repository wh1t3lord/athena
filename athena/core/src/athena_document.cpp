#include "../include/athena_document.h"
#include "../include/std/athena_log.h"

#include <fstream>
#include <string>
#include <assert.h>

athena_document_t::athena_document_t(athena_string document_name) :
	m_p_gumbo{}, m_file_path_name{}, m_document_name{document_name}
{
}

athena_document_t::~athena_document_t()
{
	this->reset();
}

void athena_document_t::set_document_name(
	const athena_string& document_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_document_name = document_name;
}

const athena_char_t* athena_document_t::get_document_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
#ifdef ATHENA_USE_ICU
	return this->m_document_name.getBuffer();
#else
	return this->m_document_name.c_str();
#endif
}

void athena_document_t::set_file_path_name(
	const athena_path& full_path_to_file_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_file_path_name = full_path_to_file_name;
}
const athena_path& athena_document_t::get_file_path_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_file_path_name;
}

bool athena_document_t::load_htlm(
	const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool status{};

#ifdef ATHENA_USE_HTLM_PARSER
	this->reset();

	status = std::filesystem::exists(full_path_to_file);

	if (status == false)
	{
		ATHENA_MESSAGE(ATHENA_TEXT("! failed to load document by the following path: {}"),
			full_path_to_file);
		return status;
	}

	status = std::filesystem::is_directory(full_path_to_file);

	if (status)
	{
		ATHENA_MESSAGE(ATHENA_TEXT("! failed to load document because your path specifies "
					   "the directory : {}"),
			full_path_to_file);

		status = false;

		return status;
	}

	std::ifstream file(full_path_to_file);

	assert(file.good() && "failed to open file");

	std::string content;

	file.seekg(0, std::ios::end);
	content.reserve(file.tellg());
	file.seekg(0, std::ios::beg);

	content.assign(
		std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());

	this->m_p_gumbo = gumbo_parse(content.c_str());
#endif

	return status;
}

void athena_document_t::reset(void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->m_p_gumbo)
	{
		GumboOptions options{};
		options.max_errors = 10;
		options.stop_on_first_error = true;

		gumbo_destroy_output(&options, this->m_p_gumbo);

		this->m_p_gumbo = nullptr;
	}
}