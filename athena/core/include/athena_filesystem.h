#ifndef _ATHENA_FILESYSTEM_INCLUDE_GUARD_
#define _ATHENA_FILESYSTEM_INCLUDE_GUARD_

struct FILE;

class athena_filesystem_t
{
public:
	athena_filesystem_t(void);
	~athena_filesystem_t(void);

private:
#ifdef ATHENA_USE_FILESYSTEM
	#ifndef NDEBUG
	char m_filesystem_current_file_path[4096];
	#endif

	FILE* m_p_filesystem_current_loaded_file_handle;
#endif
};

#endif