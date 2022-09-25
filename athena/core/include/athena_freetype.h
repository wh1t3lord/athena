#ifndef _ATHENA_FREETYPE_INCLUDE_GUARD_
#define _ATHENA_FREETYPE_INCLUDE_GUARD_

#ifdef ATHENA_FREETYPE
	/**
	 * \~russian @brief
	 *
	 *
	 * \~english @brief If you want to use freetype library for font management
	 * you need to define ATHENA_FREETYPE preprocessor manually or if you use
	 * CMake you need to use target_compile_definitions command for adding this
	 * preprocessor for your generated project. For CMake example you need to
	 * see CMakeLists.txt of this repository or just follow to this link
	 * https://github.com/wh1t3lord/athena/blob/main/CMakeLists.txt#L14
	 *
	 * @code
	 * // suppose that you added preprocessor by CMake so there's nothing to do
	 * @endcode
	 *
	 * @code
	 * // suppose you didn't add preprocessor by CMake (because you don't use
	 * CMake or any other building tools), but you know that you added includes
	 * and linking libraries for your project so in such case you need to define
	 * preprocessor manually (but you need to do that only in IMPLEMENTATION
	 * file)
	 *
	 * // place where you put compiling e.g. implementation part of athena in
	 * your IMPLEMENTATION file (not header file!!!!!!!!!!!)
	 * #define ATHENA_FREETYPE
	 * #include <athena.h>
	 * @endcode
	 *
	 */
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