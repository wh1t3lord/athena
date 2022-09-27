#include "../include/athena_freetype.h"
#include <assert.h>

athena_freetype_t::athena_freetype_t(void) :
	m_freetype_faces_initialized_count{}, m_p_freetype_library{},
	m_freetype_faces{}
{
}

athena_freetype_t::~athena_freetype_t(void) {}

void athena_freetype_t::initialize(void)
{
#ifdef ATHENA_USE_FREETYPE
	if (FT_Init_FreeType(&this->m_p_freetype_library))
	{
		assert(false && "failed to initialize freetype library");
		return;
	}
#endif
}

void athena_freetype_t::shutdown()
{
#ifdef ATHENA_USE_FREETYPE
	assert(this->m_p_freetype_library &&
		"you must initialize library before deleting it!");
#endif
}

bool athena_freetype_t::load_font_from_file(const athena_path& path)
{
	assert(path.empty() == false && "you can't pass an empty path to your font");

	assert(std::filesystem::exists(path) &&
		"you must pass a valid path to your file");



	return true;
}
