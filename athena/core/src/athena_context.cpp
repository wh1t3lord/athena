#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_filesystem.h"

athena_context_t* athena_initialize_library()
{
	return nullptr;
}

void athena_shutdown_library(athena_context_t* p_library) {}

athena_context_t::athena_context_t(void) :
	m_p_manager_filesystem{}, m_p_manager_freetype{}
{
}

athena_context_t::~athena_context_t(void) {}

void athena_context_t::set_manager_filesystem(
	athena_filesystem_t* p_manager) noexcept
{
}

athena_filesystem_t* athena_context_t::get_manager_filesystem(
	void) const noexcept
{
	return this->m_p_manager_filesystem;
}

void athena_context_t::set_manager_freetype(
	athena_freetype_t* p_manager) noexcept
{
}

athena_freetype_t* athena_context_t::get_manager_freetype(void) const noexcept
{
	return this->m_p_manager_freetype;
}
