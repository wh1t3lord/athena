#ifndef _ATHENA_LIBRARY_INCLUDE_GUARD_
#define _ATHENA_LIBRARY_INCLUDE_GUARD_

class athena_filesystem_t;
class athena_freetype_t;

class athena_context_t
{
public:
	athena_context_t(void);
	~athena_context_t(void);

	void set_manager_filesystem(athena_filesystem_t* p_manager) noexcept;
	athena_filesystem_t* get_manager_filesystem(void) const noexcept;

	void set_manager_freetype(athena_freetype_t* p_manager) noexcept;
	athena_freetype_t* get_manager_freetype(void) const noexcept;

private:
	athena_filesystem_t* m_p_manager_filesystem;
	athena_freetype_t* m_p_manager_freetype;
};

athena_context_t* athena_initialize_library();
void athena_shutdown_library(athena_context_t* p_library);

#endif