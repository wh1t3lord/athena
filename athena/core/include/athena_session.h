#ifndef _ATHENA_SESSION_INCLUDE_GUARD_
#define _ATHENA_SESSION_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_filesystem_path.h"
#include "std/athena_unordered_map.h"
#include "athena_preprocessor.h"

class athena_document_t;

class athena_session_t
{
public:
	athena_session_t(const athena_string session_name);
	~athena_session_t(void);

	bool create_document(
		const athena_string document_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	bool load_document(const athena_string document_name,
		const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void delete_document(
		const athena_string document_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	const athena_char_t* get_session_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	athena_document_t* get_document(
		const athena_string document_name) const ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
#ifdef ATHENA_USE_ICU
	athena_unordered_map<int32_t, athena_document_t*> m_documents;
	icu::UnicodeString m_session_name;
#else
	athena_unordered_map<std::string, athena_document_t*> m_documents;
	std::string m_session_name;
#endif
};

#endif
