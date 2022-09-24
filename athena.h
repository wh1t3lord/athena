/**
 * \~russian @file athena.h
 * @author wh1t3lord (@wh1t3lord twitter)
 * @brief Библиотека пользовательского интерфейса (встраиваемая) Athena (Афина)
 * представленная в виде одного заголовочного файла
 * @version 0.1
 * @date 2022-09-24
 *
 * @copyright Copyright (c) 2022
 *
 *
 *
 * \~english @file athena.h
 * @author wh1t3lord (@wh1t3lord twitter)
 * @brief header-only UI library Athena
 * @version 0.1
 * @date 2022-09-24
 *
 * @copyright Copyright (c) 2022
 *
 */
#ifndef _ATHENA_INCLUDE_GUARD_
#define _ATHENA_INCLUDE_GUARD_

#ifdef ATHENA_LOG
	/**
	 * \~russian @brief Если вы хотите просматривать лог-записи библиотеки во
	 * время её работы определите препроцессор ATHENA_LOG перед включением
	 * данного файла athena.h
	 *
	 *
	 * \~english @brief If you want to see logging in library you need to
	 * defined ATHENA_LOG before including this file athena.h
	 *
	 * @code
	 * #define ATHENA_LOG
	 * #include <athena.h>
	 * @endcode
	 *
	 */
	#define ATHENA_USE_LOG
#endif

#ifdef ATHENA_IMPLEMENTATION
	/**
	 * \~russian @brief Если вы хотите скомпилировать реализацию библиотеки вы
	 * должны объявить препроцессор ATHENA_IMPLEMENTATION перед включением
	 * данного файла athena.h
	 *
	 *
	 * \~english @brief If you want to compile library to your source code you
	 * have to include ONLY ONCE in your implementation file (.c or .cpp or any
	 * other file) with defining preprocessor before including this file
	 * athena.h
	 *
	 * @code
	 * // somewhere in implementation say like it is main.cpp (if you are coding
	 * on C++) or main.c (if you are coding on C)
	 *
	 * #include <iostream>
	 *
	 * #define ATHENA_IMPLEMENTATION
	 * #include <athena.h>
	 *
	 * int main()
	 * {
	 * return 0;
	 * }
	 *
	 * @endcode
	 *
	 */
	#define ATHENA_USE_IMPLEMENTATION
#endif

#ifdef ATHENA_USE_LOG
	#include <stdio.h>

	/**
	 * \~russian @brief Данный препроцессор реализует возможность вывода
	 * информации в данной библиотеки
	 *
	 *
	 * \~english @brief This preprocessor implements logging functionality in
	 * this library
	 *
	 * @code
	 * // this example for possible developers of this library
	 *
	 * // prints "some message here"; (but don't forget about '\n' symbol);
	 * ATHENA_MESSAGE("some message here");
	 *
	 * @endcode
	 *
	 */
	#define ATHENA_MESSAGE(format_string, ...) \
		printf(format_string, ##__VA_ARGS__);  \
		printf("\n");
#else
	#define ATHENA_MESSAGE(format_string, ...) format_string;
#endif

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

// css parser
#include <libcss/libcss.h>

// html parser
#include <gumbo.h>

#ifndef NDEBUG
	#include <assert.h>
#endif

// TODO: add preprocessor for defining that user has own filesystem that manages
// with files and how it loads otherwise athena will provide a such
// functionality by using standard fopen and fclose things
#define ATHENA_USE_FILESYSTEM

#define athena_nullptr_t 0

#define ATHENA_CACHE_FONT_TO_SIZE 96

#include <string.h>

typedef struct athena_library_t
{
#ifdef ATHENA_USE_FILESYSTEM
	#ifndef NDEBUG
	char m_filesystem_current_file_path[PATH_MAX];
	#endif

	FILE* m_p_filesystem_current_loaded_file_handle;
#endif

#ifdef ATHENA_USE_FREETYPE
	int m_freetype_faces_initialized_count;

	FT_Library m_freetype_library;
	FT_Face m_freetype_faces[ATHENA_USE_FREETYPE_FACE_COUNT];
#endif
} athena_library_t;

athena_library_t* athena_initialize_library();

void athena_shutdown_library(athena_library_t* p_library);

void athena_load_font_from_file(
	athena_library_t* p_library, const char* p_full_path_to_your_file);

void* _athena_filesystem_load_file(
	athena_library_t* p_library, const char* p_full_path_to_your_file);

void _athena_filesystem_shutdown(athena_library_t* p_library);

void _athena_freetype_initialize_library(athena_library_t* p_library);

void _athena_freetype_shutdown_library(athena_library_t* p_library);

/// IMPLEMENTATION ///

#ifdef ATHENA_USE_IMPLEMENTATION

/*
    SECTION PUBLIC FUNCTIONS FOR USER
*/
athena_library_t* athena_initialize_library()
{
	athena_library_t* p_result = malloc(sizeof(athena_library_t));
	memset(p_result, 0, sizeof(athena_library_t));

	_athena_freetype_initialize_library(p_result);

	ATHENA_MESSAGE("library is initialized!");

	return p_result;
}

void athena_shutdown_library(athena_library_t* p_library)
{
	_athena_freetype_shutdown_library(p_library);

	free(p_library);

	ATHENA_MESSAGE("library is shutdown!");
}

void athena_load_font_from_file(
	athena_library_t* p_library, const char* p_full_path_to_your_file)
{
	assert(p_library &&
		"you must initialize athena library before calling this method!");
	assert(p_full_path_to_your_file && "you must pass a not empty string!");
	assert(
		p_full_path_to_your_file[0] != '\0' && "you must pass a valid string!");

	#ifdef ATHENA_USE_FILESYSTEM
	FILE* p_file_handle =
		_athena_filesystem_load_file(p_library, p_full_path_to_your_file);

	if (p_file_handle)
	{
	}

	#endif
}

/*
    END SECTION PUBLIC FUNCTIONS FOR USER
*/

/*
    SECTION FILESYSTEM
*/

void* _athena_filesystem_load_file(
	athena_library_t* p_library, const char* p_full_path_to_your_file)
{
	#ifdef ATHENA_USE_FILESYSTEM
	assert(p_library &&
		"you must initialize athena library before calling this function!");
	assert(p_full_path_to_your_file && "you must pass a not empty string!");
	assert(p_full_path_to_your_file[0] != '\0' &&
		"you can't pass an invalid string!");

	if (p_library->m_p_filesystem_current_loaded_file_handle)
	{
		int status =
			fclose(p_library->m_p_filesystem_current_loaded_file_handle);

		assert(!status && "failed to close file!");
	}

	FILE* p_file = fopen(p_full_path_to_your_file, "r");

	if (p_file == athena_nullptr_t)
	{
		ATHENA_MESSAGE(
			"! failed to read the file: [%s]", p_full_path_to_your_file);

		return athena_nullptr_t;
	}
	else
	{
		ATHENA_MESSAGE("reading the file: [%s]", p_full_path_to_your_file);

		#ifndef NDEBUG
		strncpy(p_library->m_filesystem_current_file_path,
			p_full_path_to_your_file,
			sizeof(p_library->m_filesystem_current_file_path));
		#endif

		return p_file;
	}

	#else
	return athena_nullptr_t;
	#endif
}

void _athena_filesystem_shutdown(athena_library_t* p_library)
{
	#ifdef ATHENA_USE_FILESYSTEM
	assert(p_library &&
		"you must initialize athena library before calling this function!");

	if (p_library->m_p_filesystem_current_loaded_file_handle)
	{
		int status =
			fclose(p_library->m_p_filesystem_current_loaded_file_handle);

		assert(!status && "failed to close this file");
	}
	#endif
}

/*
    END SECTION FILESYSTEM
*/

/*
 SECTION FREETYPE
*/

void _athena_freetype_initialize_library(athena_library_t* p_library)
{
	#ifdef ATHENA_USE_FREETYPE

	assert(!p_library->m_freetype_library &&
		"you must have a not initialized m_freetype_library field of "
		"athena_library_t instance");

	FT_Init_FreeType(&p_library->m_freetype_library);

	p_library->m_freetype_faces_initialized_count = 0;

	ATHENA_MESSAGE("library freetype is initialized!");
	#endif
}

void _athena_freetype_shutdown_library(athena_library_t* p_library)
{
	#ifdef ATHENA_USE_FREETYPE
	assert(p_library && "you must initialize your library in order to free it");
	assert(p_library->m_freetype_library &&
		"you must have an initialize FT_Library instance");

	FT_Done_FreeType(p_library->m_freetype_library);
	p_library->m_freetype_library = athena_nullptr_t;

	ATHENA_MESSAGE("library freetype is shutdown!");
	#endif
}

	/*
	    END SECTION FREETYPE
	*/

#endif // ATHENA_USE_IMPLEMENTATION

#endif