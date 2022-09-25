#ifndef _ATHENA_FILESYSTEM_INCLUDE_GUARD_
#define _ATHENA_FILESYSTEM_INCLUDE_GUARD_

#ifdef ATHENA_FILESYSTEM
	#define ATHENA_USE_FILESYSTEM
#endif

#ifdef ATHENA_USE_FILESYSTEM
#include <filesystem>
#include <fstream>

using athena_fstream = std::fstream;

#endif

class athena_filesystem_t
{
public:
	athena_filesystem_t(void);
	~athena_filesystem_t(void);

private:
#ifdef ATHENA_USE_FILESYSTEM
	athena_fstream m_file;
#endif
};

#endif