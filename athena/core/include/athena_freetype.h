#ifndef _ATHENA_FREETYPE_INCLUDE_GUARD_
#define _ATHENA_FREETYPE_INCLUDE_GUARD_

#ifdef ATHENA_FREETYPE
	#define ATHENA_USE_FREETYPE

	// TODO: make configuratiable from cmake
	#define ATHENA_USE_FREETYPE_FACE_COUNT 10

	#include <ft2build.h>
	#include FT_FREETYPE_H
	#include FT_GLYPH_H
#endif

class athena_freetype_t
{
public:
	athena_freetype_t(void);
	~athena_freetype_t(void);

private:
#ifdef ATHENA_USE_FREETYPE
	int m_freetype_faces_initialized_count;

	FT_Library m_freetype_library;
	FT_Face m_freetype_faces[ATHENA_USE_FREETYPE_FACE_COUNT];
#endif
};

#endif