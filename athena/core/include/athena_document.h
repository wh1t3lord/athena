#ifndef _ATHENA_DOCUMENT_INCLUDE_GUARD_
#define _ATHENA_DOCUMENT_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_filesystem_path.h"
#include "athena_preprocessor.h"

class athena_document
{
public:
	athena_document(const athena_path& path_to_file_or_name);
	~athena_document();

	void set_document_name(
		const athena_string& document_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
	const athena_string& get_document_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	void set_file_path_name(const athena_path& full_path_to_file_name)
		ATHENA_CPP_KEYWORD_NOEXCEPT;
	const athena_path& get_file_path_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	athena_path m_file_path_name;
	athena_string m_document_name;
};

#endif