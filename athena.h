#ifndef _ATHENA_INCLUDE_GUARD_
#define _ATHENA_INCLUDE_GUARD_

#ifdef ATHENA_LOG
    #define ATHENA_USE_LOG
#endif

#ifdef ATHENA_IMPLEMENTATION
    #define ATHENA_USE_IMPLEMENTATION
#endif

#ifdef ATHENA_USE_LOG
    #include <stdio.h>
    #define ATHENA_MESSAGE(format_string, ...) \
        printf(format_string, ##__VA_ARGS__);  \
        printf("\n");
#else
    #define ATHENA_MESSAGE(format_string, ...) format_string;
#endif

#ifdef ATHENA_FREETYPE
    #define ATHENA_USE_FREETYPE
    #include <ft2build.h>
    #include FT_FREETYPE_H
    #include FT_GLYPH_H
#endif

typedef struct athena_library_t
{
    #ifdef ATHENA_USE_FREETYPE
        FT_Library m_freetype_library;
    #endif
} athena_library_t;

athena_library_t* athena_initialize_library();
void athena_shutdown_library(athena_library_t* p_library);

void athena_initialize_library_freetype(athena_library_t* p_library);
void athena_shutdown_library_freetype(athena_library_t* p_library);

#ifdef ATHENA_USE_IMPLEMENTATION

athena_library_t* athena_initialize_library()
{
    athena_library_t* p_result = malloc(sizeof(athena_library_t));

    athena_initialize_library_freetype(p_result);

    ATHENA_MESSAGE("library is initialized!");

    return p_result;
}

void athena_shutdown_library(athena_library_t* p_library)
{
    athena_shutdown_library_freetype(p_library);

    free(p_library);

    ATHENA_MESSAGE("library is shutdown!");
}

/*
 SECTION FREETYPE
*/

void athena_initialize_library_freetype(athena_library_t* p_library)
{
    #ifdef ATHENA_USE_FREETYPE

    FT_Init_FreeType(&p_library->m_freetype_library);

    ATHENA_MESSAGE("library freetype is initialized!");
    #endif
}

void athena_shutdown_library_freetype(athena_library_t* p_library)
{
    #ifdef ATHENA_USE_FREETYPE

    ATHENA_MESSAGE("library freetype is shutdown!");
    #endif
}

/*
    END SECTION FREETYPE
*/

#endif // ATHENA_USE_IMPLEMENTATION

#endif