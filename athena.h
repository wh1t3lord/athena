#ifndef ATHENA_H_INCLUDED
#define ATHENA_H_INCLUDED

/* ========================================================================== */
/* SECTION 00 — FILE OVERVIEW                                                 */
/*                                                                            */
/* Athena is a single-header UI library. The public declarations are          */
/* compatible with C99. The implementation uses the C++11 subset and also     */
/* compiles as C++20. Define ATHENA_IMPLEMENTATION in exactly one C++         */
/* translation unit before including this file.                               */
/*                                                                            */
/* TABLE OF CONTENTS                                                          */
/*   01. Language configuration                                               */
/*   02. Compile-time features                                                */
/*   03. Common types, limits and status codes                                */
/*   04. Versioning and feature bitmaps                                       */
/*   05. Runtime configuration                                                */
/*   06. UTF-8 text views                                                     */
/*   07. Binary package header                                                */
/*   08. Public API                                                           */
/*   09. C++ convenience API                                                  */
/*   10. Implementation: versions, features and configuration                 */
/*   11. Implementation: UTF-8                                                */
/*   12. Implementation: binary package header                                */
/* ========================================================================== */

/* ========================================================================== */
/* SECTION 01 — LANGUAGE CONFIGURATION                                        */
/* ========================================================================== */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
    #if defined(_MSC_VER) && (_MSC_VER < 1900)
        #define ATHENA_NOEXCEPT throw()
    #else
        #define ATHENA_NOEXCEPT noexcept
    #endif
    #define ATHENA_EXTERN_C_BEGIN extern "C" {
    #define ATHENA_EXTERN_C_END }
    #define ATHENA_STATIC_ASSERT(expression, message)                        \
        static_assert(expression, message)
#else
    #define ATHENA_NOEXCEPT
    #define ATHENA_EXTERN_C_BEGIN
    #define ATHENA_EXTERN_C_END
    #define ATHENA_DETAIL_JOIN_IMPL(left, right) left##right
    #define ATHENA_DETAIL_JOIN(left, right)                                  \
        ATHENA_DETAIL_JOIN_IMPL(left, right)
    #define ATHENA_STATIC_ASSERT(expression, message)                        \
        typedef char ATHENA_DETAIL_JOIN(athena_static_assert_, __LINE__)[     \
            (expression) ? 1 : -1]
#endif

#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    #define ATHENA_HAS_CHAR8_T 1
#else
    #define ATHENA_HAS_CHAR8_T 0
#endif

/* ATHENA_TEXT creates a UTF-8 null-terminated literal where the compiler
 * supports u8 literals. C99 and MSVC v120 callers use ordinary literals for
 * ASCII and explicit UTF-8 bytes for other text. */
#ifdef __cplusplus
    #if ATHENA_HAS_CHAR8_T
        #define ATHENA_TEXT(text)                                            \
            reinterpret_cast<const char*>(u8##text)
        #define ATHENA_TEXT_VIEW(text) athena::make_literal(u8##text)
    #elif defined(_MSC_VER) && (_MSC_VER < 1900)
        #define ATHENA_TEXT(text) text
        #define ATHENA_TEXT_VIEW(text) athena::make_literal(text)
    #else
        #define ATHENA_TEXT(text) u8##text
        #define ATHENA_TEXT_VIEW(text) athena::make_literal(u8##text)
    #endif
#else
    #define ATHENA_TEXT(text) text
    #define ATHENA_TEXT_VIEW(text)                                           \
        athena_text_view_make(text, (uint32_t)(sizeof(text) - 1u))
#endif

/* ======================== END SECTION 01 ================================== */

/* ========================================================================== */
/* SECTION 02 — COMPILE-TIME FEATURES                                         */
/*                                                                            */
/* Features default to zero. Runtime enablement is independently controlled  */
/* by athena_config_t. A compiled macro does not imply that its subsystem is   */
/* complete during early development stages.                                  */
/* ========================================================================== */

#ifndef ATHENA_REALLOCATION_ENABLED
    #define ATHENA_REALLOCATION_ENABLED 0
#endif
#ifndef ATHENA_SOURCE_LOADER_ENABLED
    #define ATHENA_SOURCE_LOADER_ENABLED 0
#endif
#ifndef ATHENA_SLUG_ENABLED
    #define ATHENA_SLUG_ENABLED 0
#endif
#ifndef ATHENA_FREETYPE_ENABLED
    #define ATHENA_FREETYPE_ENABLED 0
#endif
#ifndef ATHENA_HARFBUZZ_ENABLED
    #define ATHENA_HARFBUZZ_ENABLED 0
#endif
#ifndef ATHENA_DAV1D_ENABLED
    #define ATHENA_DAV1D_ENABLED 0
#endif
#ifndef ATHENA_MINIAUDIO_ENABLED
    #define ATHENA_MINIAUDIO_ENABLED 0
#endif
#ifndef ATHENA_SVG_ENABLED
    #define ATHENA_SVG_ENABLED 0
#endif
#ifndef ATHENA_LOTTIE_ENABLED
    #define ATHENA_LOTTIE_ENABLED 0
#endif
#ifndef ATHENA_RML_ENABLED
    #define ATHENA_RML_ENABLED 0
#endif
#ifndef ATHENA_PROFILING_ENABLED
    #define ATHENA_PROFILING_ENABLED 0
#endif
#ifndef ATHENA_TRACY_ENABLED
    #define ATHENA_TRACY_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_D3D9_ENABLED
    #define ATHENA_BACKEND_D3D9_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_D3D10_ENABLED
    #define ATHENA_BACKEND_D3D10_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_D3D11_ENABLED
    #define ATHENA_BACKEND_D3D11_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_D3D12_ENABLED
    #define ATHENA_BACKEND_D3D12_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_VULKAN_ENABLED
    #define ATHENA_BACKEND_VULKAN_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_NRI_ENABLED
    #define ATHENA_BACKEND_NRI_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_BGFX_ENABLED
    #define ATHENA_BACKEND_BGFX_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_SOKOL_ENABLED
    #define ATHENA_BACKEND_SOKOL_ENABLED 0
#endif

/* ======================== END SECTION 02 ================================== */

/* ========================================================================== */
/* SECTION 03 — COMMON TYPES, LIMITS AND STATUS CODES                         */
/* ========================================================================== */

#define ATHENA_VERSION_MAJOR 0u
#define ATHENA_VERSION_MINOR 0u
#define ATHENA_VERSION_PATCH 1u
#define ATHENA_VERSION_STRING "0.0.1"

#define ATHENA_BINARY_FORMAT_MAJOR 1u
#define ATHENA_BINARY_FORMAT_MINOR 0u
#define ATHENA_BINARY_FORMAT_PATCH 0u
#define ATHENA_BINARY_SERIALIZATION_ABI 1u
#define ATHENA_BINARY_DIRECTORY_VERSION 1u
#define ATHENA_STANDARDS_MANIFEST_VERSION 1u

#define ATHENA_FEATURE_BITS_PER_WORD 16u
#define ATHENA_FEATURE_WORD_COUNT 4u
#define ATHENA_FEATURE_CAPACITY                                        \
    (ATHENA_FEATURE_BITS_PER_WORD * ATHENA_FEATURE_WORD_COUNT)
#define ATHENA_INVALID_ID16 ((uint16_t)0xFFFFu)

typedef uint8_t athena_status_t;
enum
{
    ATHENA_STATUS_SUCCESS = 0,
    ATHENA_STATUS_INVALID_ARGUMENT = 1,
    ATHENA_STATUS_OUT_OF_MEMORY = 2,
    ATHENA_STATUS_NOT_COMPILED = 3,
    ATHENA_STATUS_UNSUPPORTED_VERSION = 4,
    ATHENA_STATUS_UNSUPPORTED_FORMAT = 5,
    ATHENA_STATUS_UNSUPPORTED_ABI = 6,
    ATHENA_STATUS_UNSUPPORTED_FEATURE = 7,
    ATHENA_STATUS_UNSUPPORTED_SECTION = 8,
    ATHENA_STATUS_PROFILE_MISMATCH = 9,
    ATHENA_STATUS_BAD_MAGIC = 10,
    ATHENA_STATUS_IO_ERROR = 11,
    ATHENA_STATUS_SHADER_UNSUPPORTED = 12,
    ATHENA_STATUS_INVALID_STATE = 13
};

/* ======================== END SECTION 03 ================================== */

/* ========================================================================== */
/* SECTION 04 — VERSIONING AND FEATURE BITMAPS                                */
/* ========================================================================== */

typedef struct athena_version_t
{
    uint16_t major;
    uint16_t minor;
    uint16_t patch;
} athena_version_t;

typedef struct athena_feature_set_t
{
    uint16_t words[ATHENA_FEATURE_WORD_COUNT];
} athena_feature_set_t;

/* IDs are stable bit positions. They are not mutually exclusive values. */
enum
{
    ATHENA_FEATURE_REALLOCATION = 0,
    ATHENA_FEATURE_SOURCE_LOADER = 1,
    ATHENA_FEATURE_SLUG = 2,
    ATHENA_FEATURE_FREETYPE = 3,
    ATHENA_FEATURE_HARFBUZZ = 4,
    ATHENA_FEATURE_DAV1D = 5,
    ATHENA_FEATURE_MINIAUDIO = 6,
    ATHENA_FEATURE_SVG = 7,
    ATHENA_FEATURE_LOTTIE = 8,
    ATHENA_FEATURE_RML = 9,
    ATHENA_FEATURE_PROFILING = 10,
    ATHENA_FEATURE_TRACY = 11,
    ATHENA_FEATURE_BACKEND_D3D9 = 12,
    ATHENA_FEATURE_BACKEND_D3D10 = 13,
    ATHENA_FEATURE_BACKEND_D3D11 = 14,
    ATHENA_FEATURE_BACKEND_D3D12 = 15,
    ATHENA_FEATURE_BACKEND_VULKAN = 16,
    ATHENA_FEATURE_BACKEND_NRI = 17,
    ATHENA_FEATURE_BACKEND_BGFX = 18,
    ATHENA_FEATURE_BACKEND_SOKOL = 19
};

/* ======================== END SECTION 04 ================================== */

/* ========================================================================== */
/* SECTION 05 — RUNTIME CONFIGURATION                                         */
/* ========================================================================== */

#define ATHENA_CONFIG_VERSION 1u

typedef struct athena_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t enabled_features[ATHENA_FEATURE_WORD_COUNT];
    uint16_t disabled_features[ATHENA_FEATURE_WORD_COUNT];
    void* memory;
    uint32_t memory_size;
    uint32_t reserved[2];
} athena_config_t;

/* ======================== END SECTION 05 ================================== */

/* ========================================================================== */
/* SECTION 06 — UTF-8 TEXT VIEWS                                              */
/*                                                                            */
/* data points to UTF-8 bytes and is not necessarily null-terminated. The     */
/* caller retains ownership. Explicit sizes preserve embedded null bytes.     */
/* ========================================================================== */

typedef struct athena_text_view_t
{
    const char* data;
    uint32_t size;
} athena_text_view_t;

/* ======================== END SECTION 06 ================================== */

/* ========================================================================== */
/* SECTION 07 — BINARY PACKAGE HEADER                                         */
/*                                                                            */
/* The fixed 64-byte header is the first fread unit. All multi-byte fields    */
/* use the serialization ABI declared by the header. Reserved bytes are zero. */
/* ========================================================================== */

#define ATHENA_BINARY_HEADER_SIZE 64u

#define ATHENA_PACKAGE_SELF_CONTAINED ((uint16_t)0x0001u)
#define ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES ((uint16_t)0x0002u)
#define ATHENA_PACKAGE_HAS_RUNTIME_SOURCES ((uint16_t)0x0004u)
#define ATHENA_PACKAGE_REQUIRES_PRELOAD ((uint16_t)0x0008u)
#define ATHENA_PACKAGE_RENDER_READY_AFTER_RESOURCES ((uint16_t)0x0010u)

enum
{
    ATHENA_HTML_PROFILE_UNSPECIFIED = 0,
    ATHENA_HTML_PROFILE_HTML_1_0 = 1,
    ATHENA_HTML_PROFILE_HTML_2_0 = 2,
    ATHENA_HTML_PROFILE_HTML_3_2 = 3,
    ATHENA_HTML_PROFILE_HTML_4_01 = 4,
    ATHENA_HTML_PROFILE_XHTML_1_0 = 5,
    ATHENA_HTML_PROFILE_XHTML_1_1 = 6,
    ATHENA_HTML_PROFILE_HTML_5_0 = 7,
    ATHENA_HTML_PROFILE_HTML_5_1 = 8,
    ATHENA_HTML_PROFILE_HTML_5_2 = 9,
    ATHENA_HTML_PROFILE_HTML_5_3 = 10,
    ATHENA_HTML_PROFILE_RML = 11
};

enum
{
    ATHENA_CSS_PROFILE_UNSPECIFIED = 0,
    ATHENA_CSS_PROFILE_LEVEL_1 = 1,
    ATHENA_CSS_PROFILE_LEVEL_2 = 2,
    ATHENA_CSS_PROFILE_LEVEL_2_1 = 3,
    ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST = 4,
    ATHENA_CSS_PROFILE_RCSS = 5
};

typedef struct athena_binary_header_t
{
    uint8_t magic[4];
    uint16_t header_size;
    uint16_t format_major;
    uint16_t format_minor;
    uint16_t format_patch;
    uint16_t serialization_abi;
    uint16_t directory_version;
    uint16_t baker_major;
    uint16_t baker_minor;
    uint16_t baker_patch;
    uint16_t standards_manifest;
    uint16_t html_profile;
    uint16_t css_profile;
    uint16_t required_features[ATHENA_FEATURE_WORD_COUNT];
    uint16_t optional_features[ATHENA_FEATURE_WORD_COUNT];
    uint16_t section_count;
    uint16_t document_count;
    uint16_t default_document_id;
    uint16_t payload_alignment;
    uint32_t payload_size;
    uint16_t environment_profile;
    uint16_t package_flags;
    uint16_t reserved[2];
} athena_binary_header_t;

ATHENA_STATIC_ASSERT(
    sizeof(athena_binary_header_t) == ATHENA_BINARY_HEADER_SIZE,
    "athena_binary_header_t must remain exactly 64 bytes");
ATHENA_STATIC_ASSERT(
    offsetof(athena_binary_header_t, required_features) == 28u,
    "athena_binary_header_t feature offset changed");
ATHENA_STATIC_ASSERT(
    offsetof(athena_binary_header_t, payload_size) == 52u,
    "athena_binary_header_t payload offset changed");

/* ======================== END SECTION 07 ================================== */

/* ========================================================================== */
/* SECTION 08 — PUBLIC API                                                    */
/* ========================================================================== */

ATHENA_EXTERN_C_BEGIN

athena_version_t athena_get_version(void) ATHENA_NOEXCEPT;
athena_version_t athena_get_binary_format_version(void) ATHENA_NOEXCEPT;
const char* athena_status_string(athena_status_t status) ATHENA_NOEXCEPT;

athena_feature_set_t athena_get_compiled_features(void) ATHENA_NOEXCEPT;
uint8_t athena_feature_set_contains(
    const athena_feature_set_t* set, uint16_t feature_id) ATHENA_NOEXCEPT;

athena_config_t athena_config_create(void) ATHENA_NOEXCEPT;
athena_status_t athena_config_set_feature(
    athena_config_t* config,
    uint16_t feature_id,
    uint8_t enabled) ATHENA_NOEXCEPT;
athena_status_t athena_config_validate(
    const athena_config_t* config) ATHENA_NOEXCEPT;

athena_text_view_t athena_text_view_make(
    const char* data, uint32_t size) ATHENA_NOEXCEPT;
athena_text_view_t athena_text_view_from_z(const char* text) ATHENA_NOEXCEPT;
uint8_t athena_text_view_equal(
    athena_text_view_t left, athena_text_view_t right) ATHENA_NOEXCEPT;
uint8_t athena_text_view_is_valid_utf8(
    athena_text_view_t text) ATHENA_NOEXCEPT;

athena_binary_header_t athena_binary_header_create(void) ATHENA_NOEXCEPT;
athena_status_t athena_binary_header_validate(
    const athena_binary_header_t* header) ATHENA_NOEXCEPT;

ATHENA_EXTERN_C_END

/* ======================== END SECTION 08 ================================== */

#ifdef __cplusplus
/* ========================================================================== */
/* SECTION 09 — C++ CONVENIENCE API                                           */
/* ========================================================================== */

namespace athena
{
    inline athena_text_view_t make_text_view(
        const char* data, uint32_t size) ATHENA_NOEXCEPT
    {
        return athena_text_view_make(data, size);
    }

#if ATHENA_HAS_CHAR8_T
    inline athena_text_view_t make_text_view(
        const char8_t* data, uint32_t size) ATHENA_NOEXCEPT
    {
        return athena_text_view_make(
            reinterpret_cast<const char*>(data), size);
    }
#endif

    template <size_t Size>
    inline athena_text_view_t make_literal(
        const char (&text)[Size]) ATHENA_NOEXCEPT
    {
        return athena_text_view_make(
            text, static_cast<uint32_t>(Size - 1u));
    }

#if ATHENA_HAS_CHAR8_T
    template <size_t Size>
    inline athena_text_view_t make_literal(
        const char8_t (&text)[Size]) ATHENA_NOEXCEPT
    {
        return athena_text_view_make(
            reinterpret_cast<const char*>(text),
            static_cast<uint32_t>(Size - 1u));
    }
#endif
}

/* ======================== END SECTION 09 ================================== */
#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 10 — IMPLEMENTATION: VERSIONS, FEATURES AND CONFIGURATION          */
/* ========================================================================== */

athena_version_t athena_get_version(void) ATHENA_NOEXCEPT
{
    athena_version_t version;
    version.major = (uint16_t)ATHENA_VERSION_MAJOR;
    version.minor = (uint16_t)ATHENA_VERSION_MINOR;
    version.patch = (uint16_t)ATHENA_VERSION_PATCH;
    return version;
}

athena_version_t athena_get_binary_format_version(void) ATHENA_NOEXCEPT
{
    athena_version_t version;
    version.major = (uint16_t)ATHENA_BINARY_FORMAT_MAJOR;
    version.minor = (uint16_t)ATHENA_BINARY_FORMAT_MINOR;
    version.patch = (uint16_t)ATHENA_BINARY_FORMAT_PATCH;
    return version;
}

const char* athena_status_string(athena_status_t status) ATHENA_NOEXCEPT
{
    switch (status)
    {
        case ATHENA_STATUS_SUCCESS:
            return "success";
        case ATHENA_STATUS_INVALID_ARGUMENT:
            return "invalid argument";
        case ATHENA_STATUS_OUT_OF_MEMORY:
            return "out of memory";
        case ATHENA_STATUS_NOT_COMPILED:
            return "feature was not compiled";
        case ATHENA_STATUS_UNSUPPORTED_VERSION:
            return "unsupported version";
        case ATHENA_STATUS_UNSUPPORTED_FORMAT:
            return "unsupported format";
        case ATHENA_STATUS_UNSUPPORTED_ABI:
            return "unsupported serialization ABI";
        case ATHENA_STATUS_UNSUPPORTED_FEATURE:
            return "unsupported feature";
        case ATHENA_STATUS_UNSUPPORTED_SECTION:
            return "unsupported section";
        case ATHENA_STATUS_PROFILE_MISMATCH:
            return "profile mismatch";
        case ATHENA_STATUS_BAD_MAGIC:
            return "bad magic";
        case ATHENA_STATUS_IO_ERROR:
            return "I/O error";
        case ATHENA_STATUS_SHADER_UNSUPPORTED:
            return "shader unsupported";
        case ATHENA_STATUS_INVALID_STATE:
            return "invalid state";
        default:
            return "unknown status";
    }
}

athena_feature_set_t athena_get_compiled_features(void) ATHENA_NOEXCEPT
{
    athena_feature_set_t set = {{0u, 0u, 0u, 0u}};
    return set;
}

uint8_t athena_feature_set_contains(
    const athena_feature_set_t* set, uint16_t feature_id) ATHENA_NOEXCEPT
{
    uint16_t word_index;
    uint16_t bit_index;

    if ((set == 0) || (feature_id >= ATHENA_FEATURE_CAPACITY))
    {
        return 0u;
    }

    word_index = (uint16_t)(feature_id / ATHENA_FEATURE_BITS_PER_WORD);
    bit_index = (uint16_t)(feature_id % ATHENA_FEATURE_BITS_PER_WORD);
    return (uint8_t)((set->words[word_index] &
                      (uint16_t)((uint16_t)1u << bit_index)) != 0u);
}

athena_config_t athena_config_create(void) ATHENA_NOEXCEPT
{
    athena_config_t config;
    uint16_t index;

    config.struct_size = (uint16_t)sizeof(athena_config_t);
    config.struct_version = (uint16_t)ATHENA_CONFIG_VERSION;
    for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
    {
        config.enabled_features[index] = 0u;
        config.disabled_features[index] = 0u;
    }
    config.memory = 0;
    config.memory_size = 0u;
    config.reserved[0] = 0u;
    config.reserved[1] = 0u;
    return config;
}

athena_status_t athena_config_set_feature(
    athena_config_t* config,
    uint16_t feature_id,
    uint8_t enabled) ATHENA_NOEXCEPT
{
    uint16_t word_index;
    uint16_t mask;

    if ((config == 0) || (feature_id >= ATHENA_FEATURE_CAPACITY))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }

    word_index = (uint16_t)(feature_id / ATHENA_FEATURE_BITS_PER_WORD);
    mask = (uint16_t)((uint16_t)1u <<
                      (feature_id % ATHENA_FEATURE_BITS_PER_WORD));
    if (enabled != 0u)
    {
        config->enabled_features[word_index] |= mask;
        config->disabled_features[word_index] &= (uint16_t)~mask;
    }
    else
    {
        config->disabled_features[word_index] |= mask;
        config->enabled_features[word_index] &= (uint16_t)~mask;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_config_validate(
    const athena_config_t* config) ATHENA_NOEXCEPT
{
    athena_feature_set_t compiled;
    uint16_t index;

    if ((config == 0) ||
        (config->struct_size < sizeof(athena_config_t)) ||
        (config->memory_size != 0u && config->memory == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (config->struct_version != ATHENA_CONFIG_VERSION)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_VERSION;
    }

    compiled = athena_get_compiled_features();
    for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
    {
        uint16_t enabled = config->enabled_features[index];
        uint16_t disabled = config->disabled_features[index];
        if ((enabled & disabled) != 0u)
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        if ((enabled & (uint16_t)~compiled.words[index]) != 0u)
        {
            return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
        }
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

/* ======================== END SECTION 10 ================================== */

/* ========================================================================== */
/* SECTION 11 — IMPLEMENTATION: UTF-8                                         */
/* ========================================================================== */

athena_text_view_t athena_text_view_make(
    const char* data, uint32_t size) ATHENA_NOEXCEPT
{
    athena_text_view_t view;
    view.data = data;
    view.size = size;
    return view;
}

athena_text_view_t athena_text_view_from_z(const char* text) ATHENA_NOEXCEPT
{
    athena_text_view_t view;
    view.data = text;
    view.size = 0u;
    if (text != 0)
    {
        while (text[view.size] != '\0')
        {
            ++view.size;
        }
    }
    return view;
}

uint8_t athena_text_view_equal(
    athena_text_view_t left, athena_text_view_t right) ATHENA_NOEXCEPT
{
    uint32_t index;
    if (left.size != right.size)
    {
        return 0u;
    }
    if ((left.size != 0u) && ((left.data == 0) || (right.data == 0)))
    {
        return 0u;
    }
    for (index = 0u; index < left.size; ++index)
    {
        if (left.data[index] != right.data[index])
        {
            return 0u;
        }
    }
    return 1u;
}

uint8_t athena_text_view_is_valid_utf8(
    athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t index = 0u;

    if ((text.data == 0) && (text.size != 0u))
    {
        return 0u;
    }

    while (index < text.size)
    {
        uint8_t first = (uint8_t)text.data[index];
        uint8_t second;
        uint8_t third;
        uint8_t fourth;

        if (first <= 0x7Fu)
        {
            ++index;
            continue;
        }
        if ((first >= 0xC2u) && (first <= 0xDFu))
        {
            if ((text.size - index) < 2u)
            {
                return 0u;
            }
            second = (uint8_t)text.data[index + 1u];
            if ((second & 0xC0u) != 0x80u)
            {
                return 0u;
            }
            index += 2u;
            continue;
        }
        if ((first >= 0xE0u) && (first <= 0xEFu))
        {
            if ((text.size - index) < 3u)
            {
                return 0u;
            }
            second = (uint8_t)text.data[index + 1u];
            third = (uint8_t)text.data[index + 2u];
            if (((third & 0xC0u) != 0x80u) ||
                ((second & 0xC0u) != 0x80u) ||
                ((first == 0xE0u) && (second < 0xA0u)) ||
                ((first == 0xEDu) && (second > 0x9Fu)))
            {
                return 0u;
            }
            index += 3u;
            continue;
        }
        if ((first >= 0xF0u) && (first <= 0xF4u))
        {
            if ((text.size - index) < 4u)
            {
                return 0u;
            }
            second = (uint8_t)text.data[index + 1u];
            third = (uint8_t)text.data[index + 2u];
            fourth = (uint8_t)text.data[index + 3u];
            if (((second & 0xC0u) != 0x80u) ||
                ((third & 0xC0u) != 0x80u) ||
                ((fourth & 0xC0u) != 0x80u) ||
                ((first == 0xF0u) && (second < 0x90u)) ||
                ((first == 0xF4u) && (second > 0x8Fu)))
            {
                return 0u;
            }
            index += 4u;
            continue;
        }
        return 0u;
    }
    return 1u;
}

/* ======================== END SECTION 11 ================================== */

/* ========================================================================== */
/* SECTION 12 — IMPLEMENTATION: BINARY PACKAGE HEADER                         */
/* ========================================================================== */

athena_binary_header_t athena_binary_header_create(void) ATHENA_NOEXCEPT
{
    athena_binary_header_t header;
    uint16_t index;

    header.magic[0] = (uint8_t)'A';
    header.magic[1] = (uint8_t)'T';
    header.magic[2] = (uint8_t)'H';
    header.magic[3] = (uint8_t)'B';
    header.header_size = (uint16_t)ATHENA_BINARY_HEADER_SIZE;
    header.format_major = (uint16_t)ATHENA_BINARY_FORMAT_MAJOR;
    header.format_minor = (uint16_t)ATHENA_BINARY_FORMAT_MINOR;
    header.format_patch = (uint16_t)ATHENA_BINARY_FORMAT_PATCH;
    header.serialization_abi = (uint16_t)ATHENA_BINARY_SERIALIZATION_ABI;
    header.directory_version = (uint16_t)ATHENA_BINARY_DIRECTORY_VERSION;
    header.baker_major = (uint16_t)ATHENA_VERSION_MAJOR;
    header.baker_minor = (uint16_t)ATHENA_VERSION_MINOR;
    header.baker_patch = (uint16_t)ATHENA_VERSION_PATCH;
    header.standards_manifest =
        (uint16_t)ATHENA_STANDARDS_MANIFEST_VERSION;
    header.html_profile = (uint16_t)ATHENA_HTML_PROFILE_HTML_5_3;
    header.css_profile = (uint16_t)ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST;
    for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
    {
        header.required_features[index] = 0u;
        header.optional_features[index] = 0u;
    }
    header.section_count = 0u;
    header.document_count = 0u;
    header.default_document_id = (uint16_t)ATHENA_INVALID_ID16;
    header.payload_alignment = 64u;
    header.payload_size = 0u;
    header.environment_profile = 0u;
    header.package_flags = (uint16_t)ATHENA_PACKAGE_SELF_CONTAINED;
    header.reserved[0] = 0u;
    header.reserved[1] = 0u;
    return header;
}

athena_status_t athena_binary_header_validate(
    const athena_binary_header_t* header) ATHENA_NOEXCEPT
{
    athena_feature_set_t compiled;
    uint16_t index;

    if (header == 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((header->magic[0] != (uint8_t)'A') ||
        (header->magic[1] != (uint8_t)'T') ||
        (header->magic[2] != (uint8_t)'H') ||
        (header->magic[3] != (uint8_t)'B'))
    {
        return (athena_status_t)ATHENA_STATUS_BAD_MAGIC;
    }
    if (header->header_size != ATHENA_BINARY_HEADER_SIZE)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_VERSION;
    }
    if ((header->format_major != ATHENA_BINARY_FORMAT_MAJOR) ||
        (header->directory_version != ATHENA_BINARY_DIRECTORY_VERSION))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    if (header->serialization_abi != ATHENA_BINARY_SERIALIZATION_ABI)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_ABI;
    }
    if ((header->html_profile > ATHENA_HTML_PROFILE_RML) ||
        (header->css_profile > ATHENA_CSS_PROFILE_RCSS) ||
        (header->standards_manifest == 0u))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    if ((header->payload_alignment == 0u) ||
        ((header->payload_alignment & (header->payload_alignment - 1u)) != 0u) ||
        (header->reserved[0] != 0u) || (header->reserved[1] != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }

    compiled = athena_get_compiled_features();
    for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
    {
        if ((header->required_features[index] &
             (uint16_t)~compiled.words[index]) != 0u)
        {
            return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
        }
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

/* ======================== END SECTION 12 ================================== */
#endif

#endif
