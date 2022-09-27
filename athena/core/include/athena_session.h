#ifndef _ATHENA_SESSION_INCLUDE_GUARD_
#define _ATHENA_SESSION_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_filesystem_path.h"
#include "athena_preprocessor.h"

class athena_session_t
{
public:
	athena_session_t(const athena_string& session_name);
	~athena_session_t(void);

	bool load_document(const athena_path& relative_or_full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT;

	const athena_string& get_session_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	athena_string m_session_name;
};

#endif
