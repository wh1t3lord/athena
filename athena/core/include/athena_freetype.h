#ifndef _ATHENA_FREETYPE_INCLUDE_GUARD_
#define _ATHENA_FREETYPE_INCLUDE_GUARD_

#ifdef ATHENA_FREETYPE
	#define ATHENA_USE_FREETYPE

	// TODO: make configuratiable from cmake
	#define ATHENA_USE_FREETYPE_FACE_COUNT 3

	#include <ft2build.h>
	#include FT_FREETYPE_H
	#include FT_GLYPH_H
#endif

#include "std/athena_filesystem_path.h"

class athena_freetype_t
{
public:
	athena_freetype_t(void);
	~athena_freetype_t(void);

	void initialize(void);
	void shutdown();

	bool load_font_from_file(const athena_path& path);

private:
#ifdef ATHENA_USE_FREETYPE
	int m_freetype_faces_initialized_count;

	FT_Library m_p_freetype_library;
	FT_Face m_freetype_faces[ATHENA_USE_FREETYPE_FACE_COUNT];
#endif
};

#endif