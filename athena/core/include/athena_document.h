#ifndef _ATHENA_DOCUMENT_INCLUDE_GUARD_
#define _ATHENA_DOCUMENT_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_filesystem_path.h"
#include "athena_preprocessor.h"

class athena_document_t
{
public:
	athena_document_t(athena_string document_name);
	~athena_document_t();

	void set_document_name(
		const athena_string& document_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	const athena_char_t* get_document_name(void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	void set_file_path_name(
		const athena_path& full_path_to_file_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
	const athena_path& get_file_path_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	athena_path m_file_path_name;

#ifdef ATHENA_USE_ICU
	icu::UnicodeString m_document_name;
#endif
};

#endif