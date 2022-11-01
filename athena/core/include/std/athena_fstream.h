#ifndef _ATHENA_FSTREAM_INCLUDE_GUARD_
#define _ATHENA_FSTREAM_INCLUDE_GUARD_

#include <fstream>
#include "athena_string.h"
using athena_fstream =
	std::basic_fstream<athena_char_t, std::char_traits<athena_char_t>>;

#endif
