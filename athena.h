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
/*   13. C++ memory resources                                                 */
/*   14. Implementation: memory resources                                     */
/*   15. C++ vector declaration                                               */
/*   16. C++ vector implementation                                            */
/* ========================================================================== */

/* ========================================================================== */
/* SECTION 01 — LANGUAGE CONFIGURATION                                        */
/* ========================================================================== */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
    #include <new>
    #include <type_traits>
    #include <utility>
#endif

#ifndef ATHENA_ASSERT
    #define ATHENA_ASSERT(expression) assert(expression)
#endif

#ifdef __cplusplus
    #if defined(_MSC_VER) && (_MSC_VER < 1900)
        #define ATHENA_NOEXCEPT throw()
        #define ATHENA_ALIGNAS(alignment) __declspec(align(alignment))
        #define ATHENA_ALIGNOF(type) __alignof(type)
    #else
        #define ATHENA_NOEXCEPT noexcept
        #define ATHENA_ALIGNAS(alignment) alignas(alignment)
        #define ATHENA_ALIGNOF(type) alignof(type)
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
#ifndef ATHENA_VECTOR_GENERATIONS_ENABLED
    #define ATHENA_VECTOR_GENERATIONS_ENABLED 0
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

#ifdef __cplusplus
/* ========================================================================== */
/* SECTION 13 — C++ MEMORY RESOURCES                                          */
/*                                                                            */
/* Resources never use mutable global state. Fixed buffers are non-owning.    */
/* Growth is available only through an explicit upstream memory resource and  */
/* is independently controlled by compile-time and runtime feature flags.     */
/* ========================================================================== */

namespace athena
{
    struct allocation_stats
    {
        uint32_t allocations;
        uint32_t deallocations;
        uint32_t failures;
        uint32_t used_bytes;
        uint32_t peak_bytes;
    };

    typedef void* (*allocate_callback_t)(
        void* user_data, uint32_t bytes, uint16_t alignment);
    typedef void (*deallocate_callback_t)(
        void* user_data, void* pointer, uint32_t bytes, uint16_t alignment);

    class memory_resource
    {
    public:
        virtual ~memory_resource() ATHENA_NOEXCEPT;

        virtual void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT = 0;
        virtual void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT = 0;
        virtual bool is_equal(
            const memory_resource& other) const ATHENA_NOEXCEPT;
    };

    class callback_memory_resource : public memory_resource
    {
    public:
        callback_memory_resource(
            allocate_callback_t allocate_callback,
            deallocate_callback_t deallocate_callback,
            void* user_data) ATHENA_NOEXCEPT;

        void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT override;
        void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT override;

        const allocation_stats& stats() const ATHENA_NOEXCEPT;

    private:
        allocate_callback_t allocate_callback_;
        deallocate_callback_t deallocate_callback_;
        void* user_data_;
        allocation_stats stats_;
    };

    class system_memory_resource : public memory_resource
    {
    public:
        system_memory_resource() ATHENA_NOEXCEPT;

        void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT override;
        void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT override;

        const allocation_stats& stats() const ATHENA_NOEXCEPT;

    private:
        allocation_stats stats_;
    };

    class fixed_buffer_resource : public memory_resource
    {
    public:
        fixed_buffer_resource(
            void* data,
            uint32_t size,
            uint16_t alignment = 16u) ATHENA_NOEXCEPT;

        void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT override;
        void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT override;

        void reset() ATHENA_NOEXCEPT;
        const allocation_stats& stats() const ATHENA_NOEXCEPT;

    private:
        uint8_t* data_;
        uint8_t* current_;
        uint32_t capacity_;
        uint32_t used_;
        allocation_stats stats_;
    };

    typedef fixed_buffer_resource temporary_buffer_resource;

    class monotonic_buffer_resource : public memory_resource
    {
    public:
        monotonic_buffer_resource(
            void* initial_data,
            uint32_t initial_size,
            memory_resource* upstream,
            uint16_t initial_alignment = 16u) ATHENA_NOEXCEPT;
        ~monotonic_buffer_resource() ATHENA_NOEXCEPT;

        monotonic_buffer_resource(
            const monotonic_buffer_resource&) = delete;
        monotonic_buffer_resource& operator=(
            const monotonic_buffer_resource&) = delete;

        void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT override;
        void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT override;

        athena_status_t enable_growth(uint8_t enabled) ATHENA_NOEXCEPT;
        uint8_t growth_enabled() const ATHENA_NOEXCEPT;
        uint16_t chunk_count() const ATHENA_NOEXCEPT;
        void reset() ATHENA_NOEXCEPT;
        const allocation_stats& stats() const ATHENA_NOEXCEPT;

    private:
        struct chunk_t
        {
            uint8_t* data;
            uint32_t capacity;
            uint32_t used;
            uint16_t alignment;
            uint8_t owned;
        };

        static const uint16_t max_chunks = 8u;
        chunk_t chunks_[max_chunks];
        uint16_t chunk_count_;
        memory_resource* upstream_;
        uint8_t growth_enabled_;
        allocation_stats stats_;
    };

    class pool_resource : public memory_resource
    {
    public:
        pool_resource(
            void* data,
            uint32_t size,
            uint16_t block_bytes,
            uint16_t block_alignment = 16u) ATHENA_NOEXCEPT;

        void* allocate(
            uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT override;
        void deallocate(
            void* pointer, uint32_t bytes, uint16_t alignment)
            ATHENA_NOEXCEPT override;

        void reset() ATHENA_NOEXCEPT;
        uint16_t block_count() const ATHENA_NOEXCEPT;
        uint16_t free_count() const ATHENA_NOEXCEPT;
        uint16_t block_bytes() const ATHENA_NOEXCEPT;
        const allocation_stats& stats() const ATHENA_NOEXCEPT;

    private:
        static const uint16_t max_blocks = 64u;
        uint8_t* data_;
        uint16_t block_bytes_;
        uint16_t block_alignment_;
        uint16_t block_count_;
        uint16_t free_count_;
        uint16_t free_indices_[max_blocks];
        uint8_t allocated_[max_blocks];
        allocation_stats stats_;
    };
}

/* ======================== END SECTION 13 ================================== */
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

/* ========================================================================== */
/* SECTION 14 — IMPLEMENTATION: MEMORY RESOURCES                              */
/* ========================================================================== */

#include <stdlib.h>
#if defined(_MSC_VER)
    #include <malloc.h>
#endif

namespace athena
{
    namespace detail
    {
        inline allocation_stats make_allocation_stats() ATHENA_NOEXCEPT
        {
            allocation_stats stats;
            stats.allocations = 0u;
            stats.deallocations = 0u;
            stats.failures = 0u;
            stats.used_bytes = 0u;
            stats.peak_bytes = 0u;
            return stats;
        }

        inline uint8_t is_valid_alignment(uint16_t alignment) ATHENA_NOEXCEPT
        {
            return (alignment != 0u) &&
                   ((alignment & (alignment - 1u)) == 0u);
        }

        inline uintptr_t align_up(
            uintptr_t value, uint16_t alignment) ATHENA_NOEXCEPT
        {
            const uintptr_t mask = (uintptr_t)(alignment - 1u);
            if (value > (UINTPTR_MAX - mask))
            {
                return 0u;
            }
            return (value + mask) & ~mask;
        }

        inline void record_allocation(
            allocation_stats& stats, uint32_t bytes) ATHENA_NOEXCEPT
        {
            ++stats.allocations;
            stats.used_bytes += bytes;
            if (stats.used_bytes > stats.peak_bytes)
            {
                stats.peak_bytes = stats.used_bytes;
            }
        }

        inline void record_deallocation(
            allocation_stats& stats, uint32_t bytes) ATHENA_NOEXCEPT
        {
            ++stats.deallocations;
            stats.used_bytes =
                stats.used_bytes >= bytes ? stats.used_bytes - bytes : 0u;
        }

        inline void record_failure(allocation_stats& stats) ATHENA_NOEXCEPT
        {
            ++stats.failures;
        }
    }

    memory_resource::~memory_resource() ATHENA_NOEXCEPT
    {
    }

    bool memory_resource::is_equal(
        const memory_resource& other) const ATHENA_NOEXCEPT
    {
        return this == &other;
    }

    callback_memory_resource::callback_memory_resource(
        allocate_callback_t allocate_callback,
        deallocate_callback_t deallocate_callback,
        void* user_data) ATHENA_NOEXCEPT
        : allocate_callback_(allocate_callback),
          deallocate_callback_(deallocate_callback),
          user_data_(user_data),
          stats_(detail::make_allocation_stats())
    {
    }

    void* callback_memory_resource::allocate(
        uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if ((bytes == 0u) || !detail::is_valid_alignment(alignment) ||
            (allocate_callback_ == 0))
        {
            detail::record_failure(stats_);
            return 0;
        }

        void* pointer = allocate_callback_(user_data_, bytes, alignment);
        if (pointer != 0)
        {
            detail::record_allocation(stats_, bytes);
        }
        else
        {
            detail::record_failure(stats_);
        }
        return pointer;
    }

    void callback_memory_resource::deallocate(
        void* pointer, uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if ((pointer == 0) || (deallocate_callback_ == 0))
        {
            return;
        }
        deallocate_callback_(user_data_, pointer, bytes, alignment);
        detail::record_deallocation(stats_, bytes);
    }

    const allocation_stats& callback_memory_resource::stats() const
        ATHENA_NOEXCEPT
    {
        return stats_;
    }

    system_memory_resource::system_memory_resource() ATHENA_NOEXCEPT
        : stats_(detail::make_allocation_stats())
    {
    }

    void* system_memory_resource::allocate(
        uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        void* pointer = 0;
        if ((bytes == 0u) || !detail::is_valid_alignment(alignment))
        {
            detail::record_failure(stats_);
            return 0;
        }
        if (alignment < sizeof(void*))
        {
            alignment = (uint16_t)sizeof(void*);
        }
#if defined(_MSC_VER)
        pointer = _aligned_malloc(bytes, alignment);
#else
        if (posix_memalign(&pointer, alignment, bytes) != 0)
        {
            pointer = 0;
        }
#endif
        if (pointer != 0)
        {
            detail::record_allocation(stats_, bytes);
        }
        else
        {
            detail::record_failure(stats_);
        }
        return pointer;
    }

    void system_memory_resource::deallocate(
        void* pointer, uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if (pointer == 0)
        {
            return;
        }
#if defined(_MSC_VER)
        _aligned_free(pointer);
#else
        free(pointer);
#endif
        (void)alignment;
        detail::record_deallocation(stats_, bytes);
    }

    const allocation_stats& system_memory_resource::stats() const
        ATHENA_NOEXCEPT
    {
        return stats_;
    }

    fixed_buffer_resource::fixed_buffer_resource(
        void* data, uint32_t size, uint16_t alignment) ATHENA_NOEXCEPT
        : data_(0),
          current_(0),
          capacity_(0u),
          used_(0u),
          stats_(detail::make_allocation_stats())
    {
        if ((data == 0) || !detail::is_valid_alignment(alignment))
        {
            return;
        }
        const uintptr_t raw = (uintptr_t)data;
        const uintptr_t aligned = detail::align_up(raw, alignment);
        if ((aligned == 0u) || (aligned - raw >= size))
        {
            return;
        }
        data_ = (uint8_t*)aligned;
        current_ = data_;
        capacity_ = size - (uint32_t)(aligned - raw);
    }

    void* fixed_buffer_resource::allocate(
        uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if ((bytes == 0u) || !detail::is_valid_alignment(alignment) ||
            (current_ == 0))
        {
            detail::record_failure(stats_);
            return 0;
        }

        const uintptr_t address = (uintptr_t)current_;
        const uintptr_t aligned = detail::align_up(address, alignment);
        if (aligned == 0u)
        {
            detail::record_failure(stats_);
            return 0;
        }
        const uint32_t padding = (uint32_t)(aligned - address);
        const uint32_t remaining = capacity_ - used_;
        if ((padding > remaining) || (bytes > remaining - padding))
        {
            detail::record_failure(stats_);
            return 0;
        }

        current_ = (uint8_t*)aligned + bytes;
        used_ += padding + bytes;
        detail::record_allocation(stats_, padding + bytes);
        return (void*)aligned;
    }

    void fixed_buffer_resource::deallocate(
        void* pointer, uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        (void)pointer;
        (void)bytes;
        (void)alignment;
    }

    void fixed_buffer_resource::reset() ATHENA_NOEXCEPT
    {
        current_ = data_;
        used_ = 0u;
        stats_.used_bytes = 0u;
    }

    const allocation_stats& fixed_buffer_resource::stats() const
        ATHENA_NOEXCEPT
    {
        return stats_;
    }

    monotonic_buffer_resource::monotonic_buffer_resource(
        void* initial_data,
        uint32_t initial_size,
        memory_resource* upstream,
        uint16_t initial_alignment) ATHENA_NOEXCEPT
        : chunk_count_(0u),
          upstream_(upstream),
          growth_enabled_(0u),
          stats_(detail::make_allocation_stats())
    {
        uint16_t index;
        for (index = 0u; index < max_chunks; ++index)
        {
            chunks_[index].data = 0;
            chunks_[index].capacity = 0u;
            chunks_[index].used = 0u;
            chunks_[index].alignment = initial_alignment;
            chunks_[index].owned = 0u;
        }

        if ((initial_data == 0) ||
            !detail::is_valid_alignment(initial_alignment))
        {
            chunk_count_ = 1u;
            return;
        }

        const uintptr_t raw = (uintptr_t)initial_data;
        const uintptr_t aligned = detail::align_up(raw, initial_alignment);
        if ((aligned != 0u) && (aligned - raw < initial_size))
        {
            chunks_[0].data = (uint8_t*)aligned;
            chunks_[0].capacity =
                initial_size - (uint32_t)(aligned - raw);
        }
        chunk_count_ = 1u;
    }

    monotonic_buffer_resource::~monotonic_buffer_resource() ATHENA_NOEXCEPT
    {
        reset();
    }

    athena_status_t monotonic_buffer_resource::enable_growth(
        uint8_t enabled) ATHENA_NOEXCEPT
    {
#if ATHENA_REALLOCATION_ENABLED
        growth_enabled_ = enabled != 0u ? 1u : 0u;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
        (void)enabled;
        growth_enabled_ = 0u;
        return enabled != 0u
                   ? (athena_status_t)ATHENA_STATUS_NOT_COMPILED
                   : (athena_status_t)ATHENA_STATUS_SUCCESS;
#endif
    }

    uint8_t monotonic_buffer_resource::growth_enabled() const ATHENA_NOEXCEPT
    {
        return growth_enabled_;
    }

    uint16_t monotonic_buffer_resource::chunk_count() const ATHENA_NOEXCEPT
    {
        return chunk_count_;
    }

    void* monotonic_buffer_resource::allocate(
        uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if ((bytes == 0u) || !detail::is_valid_alignment(alignment) ||
            (bytes > 0xFFFFFFFFu - alignment))
        {
            detail::record_failure(stats_);
            return 0;
        }

        for (;;)
        {
            chunk_t& chunk = chunks_[chunk_count_ - 1u];
            if (chunk.data != 0)
            {
                const uintptr_t address = (uintptr_t)chunk.data + chunk.used;
                const uintptr_t aligned = detail::align_up(address, alignment);
                if (aligned == 0u)
                {
                    detail::record_failure(stats_);
                    return 0;
                }
                const uint32_t padding = (uint32_t)(aligned - address);
                const uint32_t remaining = chunk.capacity - chunk.used;
                if ((padding <= remaining) && (bytes <= remaining - padding))
                {
                    chunk.used += padding + bytes;
                    detail::record_allocation(stats_, padding + bytes);
                    return (void*)aligned;
                }
            }

#if ATHENA_REALLOCATION_ENABLED
            if ((growth_enabled_ == 0u) || (upstream_ == 0) ||
                (chunk_count_ >= max_chunks))
            {
                detail::record_failure(stats_);
                return 0;
            }

            uint32_t new_capacity = chunk.capacity;
            if (new_capacity < 64u)
            {
                new_capacity = 64u;
            }
            if (new_capacity > 0xFFFFFFFFu / 2u)
            {
                new_capacity = bytes + alignment;
            }
            else
            {
                new_capacity *= 2u;
            }
            if (new_capacity < bytes + alignment)
            {
                new_capacity = bytes + alignment;
            }

            void* data = upstream_->allocate(new_capacity, alignment);
            if (data == 0)
            {
                detail::record_failure(stats_);
                return 0;
            }
            chunk_t& added = chunks_[chunk_count_];
            added.data = (uint8_t*)data;
            added.capacity = new_capacity;
            added.used = 0u;
            added.alignment = alignment;
            added.owned = 1u;
            ++chunk_count_;
#else
            detail::record_failure(stats_);
            return 0;
#endif
        }
    }

    void monotonic_buffer_resource::deallocate(
        void* pointer, uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        (void)pointer;
        (void)bytes;
        (void)alignment;
    }

    void monotonic_buffer_resource::reset() ATHENA_NOEXCEPT
    {
        uint16_t index;
        chunk_t initial = chunks_[0];
        for (index = 1u; index < chunk_count_; ++index)
        {
            if ((chunks_[index].owned != 0u) && (upstream_ != 0))
            {
                upstream_->deallocate(
                    chunks_[index].data,
                    chunks_[index].capacity,
                    chunks_[index].alignment);
            }
            chunks_[index].data = 0;
            chunks_[index].capacity = 0u;
            chunks_[index].used = 0u;
            chunks_[index].owned = 0u;
        }
        initial.used = 0u;
        initial.owned = 0u;
        chunks_[0] = initial;
        chunk_count_ = 1u;
        stats_.used_bytes = 0u;
    }

    const allocation_stats& monotonic_buffer_resource::stats() const
        ATHENA_NOEXCEPT
    {
        return stats_;
    }

    pool_resource::pool_resource(
        void* data,
        uint32_t size,
        uint16_t block_bytes,
        uint16_t block_alignment) ATHENA_NOEXCEPT
        : data_(0),
          block_bytes_(block_bytes),
          block_alignment_(block_alignment),
          block_count_(0u),
          free_count_(0u),
          stats_(detail::make_allocation_stats())
    {
        if ((data == 0) || (block_bytes == 0u) ||
            !detail::is_valid_alignment(block_alignment))
        {
            return;
        }

        const uintptr_t raw = (uintptr_t)data;
        const uintptr_t aligned = detail::align_up(raw, block_alignment);
        if ((aligned == 0u) || (aligned - raw >= size))
        {
            return;
        }

        const uint32_t available = size - (uint32_t)(aligned - raw);
        uint16_t count = (uint16_t)(available / block_bytes);
        if (count > max_blocks)
        {
            count = max_blocks;
        }
        data_ = (uint8_t*)aligned;
        block_count_ = count;
        free_count_ = count;
        for (uint16_t index = 0u; index < count; ++index)
        {
            free_indices_[index] = (uint16_t)(count - index - 1u);
            allocated_[index] = 0u;
        }
    }

    void* pool_resource::allocate(
        uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        if ((bytes == 0u) || (bytes > block_bytes_) ||
            (alignment > block_alignment_) ||
            !detail::is_valid_alignment(alignment) || (free_count_ == 0u))
        {
            detail::record_failure(stats_);
            return 0;
        }

        const uint16_t index = free_indices_[free_count_ - 1u];
        --free_count_;
        allocated_[index] = 1u;
        detail::record_allocation(stats_, block_bytes_);
        return data_ + (uint32_t)index * block_bytes_;
    }

    void pool_resource::deallocate(
        void* pointer, uint32_t bytes, uint16_t alignment) ATHENA_NOEXCEPT
    {
        (void)bytes;
        (void)alignment;
        if (pointer == 0)
        {
            return;
        }

        const uintptr_t address = (uintptr_t)pointer;
        const uintptr_t base = (uintptr_t)data_;
        const uintptr_t offset = address - base;
        if ((address < base) || ((offset % block_bytes_) != 0u))
        {
            ATHENA_ASSERT(!"pointer does not belong to this pool");
            return;
        }
        const uint16_t index = (uint16_t)(offset / block_bytes_);
        if ((index >= block_count_) || (allocated_[index] == 0u))
        {
            ATHENA_ASSERT(!"invalid pool deallocation");
            return;
        }

        allocated_[index] = 0u;
        free_indices_[free_count_] = index;
        ++free_count_;
        detail::record_deallocation(stats_, block_bytes_);
    }

    void pool_resource::reset() ATHENA_NOEXCEPT
    {
        free_count_ = block_count_;
        for (uint16_t index = 0u; index < block_count_; ++index)
        {
            allocated_[index] = 0u;
            free_indices_[index] = (uint16_t)(block_count_ - index - 1u);
        }
        stats_.used_bytes = 0u;
    }

    uint16_t pool_resource::block_count() const ATHENA_NOEXCEPT
    {
        return block_count_;
    }

    uint16_t pool_resource::free_count() const ATHENA_NOEXCEPT
    {
        return free_count_;
    }

    uint16_t pool_resource::block_bytes() const ATHENA_NOEXCEPT
    {
        return block_bytes_;
    }

    const allocation_stats& pool_resource::stats() const ATHENA_NOEXCEPT
    {
        return stats_;
    }
}

/* ======================== END SECTION 14 ================================== */
#endif

#ifdef __cplusplus
/* ========================================================================== */
/* SECTION 15 — C++ VECTOR DECLARATION                                        */
/*                                                                            */
/* vector is move-only, uses 16-bit size/capacity and supports fixed external */
/* storage or resource-backed growth. Optional generations validate handles.  */
/* ========================================================================== */

namespace athena
{
    struct vector_handle
    {
        uint16_t index;
        uint16_t generation;
    };

    namespace detail
    {
        template <typename T>
        struct vector_operations
        {
            static void move_construct_impl(
                T* destination, const T* source, uint16_t count, std::true_type)
            {
                memcpy((void*)destination, (const void*)source, (size_t)count * sizeof(T));
            }

            static void move_construct_impl(
                T* destination, const T* source, uint16_t count, std::false_type)
            {
                for (uint16_t index = 0u; index < count; ++index)
                {
                    new (destination + index) T(std::move(source[index]));
                }
            }

            static void move_construct(
                T* destination, const T* source, uint16_t count)
            {
                move_construct_impl(destination, source, count, std::is_scalar<T>());
            }

            static void destroy(T* data, uint16_t count)
            {
                (void)data;
                for (uint16_t index = count; index != 0u; --index)
                {
                    data[index - 1u].~T();
                }
            }

            static void copy_construct_impl(
                T* destination, const T* source, uint16_t count, std::true_type)
            {
                memcpy((void*)destination, (const void*)source, (size_t)count * sizeof(T));
            }

            static void copy_construct_impl(
                T* destination, const T* source, uint16_t count, std::false_type)
            {
                for (uint16_t index = 0u; index < count; ++index)
                {
                    new (destination + index) T(source[index]);
                }
            }

            static void copy_construct(
                T* destination, const T* source, uint16_t count)
            {
                copy_construct_impl(destination, source, count, std::is_scalar<T>());
            }
        };
    }

    template <typename T>
    class vector
    {
    public:
        typedef T value_type;
        typedef T* iterator;
        typedef const T* const_iterator;

        vector() ATHENA_NOEXCEPT;
        explicit vector(memory_resource& resource) ATHENA_NOEXCEPT;
        vector(
            void* external_storage,
            uint16_t capacity,
            memory_resource* resource = 0) ATHENA_NOEXCEPT;
        vector(vector&& other) ATHENA_NOEXCEPT;
        ~vector() ATHENA_NOEXCEPT;

        vector(const vector&) = delete;
        vector& operator=(const vector&) = delete;
        vector& operator=(vector&& other) ATHENA_NOEXCEPT;

        uint16_t size() const ATHENA_NOEXCEPT;
        uint16_t capacity() const ATHENA_NOEXCEPT;
        uint8_t empty() const ATHENA_NOEXCEPT;
        T* data() ATHENA_NOEXCEPT;
        const T* data() const ATHENA_NOEXCEPT;
        iterator begin() ATHENA_NOEXCEPT;
        iterator end() ATHENA_NOEXCEPT;
        const_iterator begin() const ATHENA_NOEXCEPT;
        const_iterator end() const ATHENA_NOEXCEPT;
        T& operator[](uint16_t index) ATHENA_NOEXCEPT;
        const T& operator[](uint16_t index) const ATHENA_NOEXCEPT;
        T& front() ATHENA_NOEXCEPT;
        T& back() ATHENA_NOEXCEPT;
        const T& front() const ATHENA_NOEXCEPT;
        const T& back() const ATHENA_NOEXCEPT;

        athena_status_t enable_growth(uint8_t enabled) ATHENA_NOEXCEPT;
        uint8_t growth_enabled() const ATHENA_NOEXCEPT;
        athena_status_t reserve(uint16_t new_capacity) ATHENA_NOEXCEPT;
        athena_status_t resize(uint16_t new_size) ATHENA_NOEXCEPT;
        athena_status_t push_back(const T& value) ATHENA_NOEXCEPT;
        athena_status_t push_back(T&& value) ATHENA_NOEXCEPT;

        template <typename... Arguments>
        athena_status_t emplace_back(Arguments&&... arguments)
        {
            const athena_status_t status = ensure_capacity_for_one();
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            new (data_ + size_) T(std::forward<Arguments>(arguments)...);
            finish_element_construction();
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }

        void pop_back() ATHENA_NOEXCEPT;
        void clear() ATHENA_NOEXCEPT;
        void release() ATHENA_NOEXCEPT;
        void swap(vector& other) ATHENA_NOEXCEPT;

        uint32_t reallocation_count() const ATHENA_NOEXCEPT;
        uint8_t owns_data() const ATHENA_NOEXCEPT;

        athena_status_t enable_generations(uint8_t enabled) ATHENA_NOEXCEPT;
        uint8_t generations_enabled() const ATHENA_NOEXCEPT;
        vector_handle handle_at(uint16_t index) const ATHENA_NOEXCEPT;
        uint8_t is_valid(vector_handle handle) const ATHENA_NOEXCEPT;

    private:
        uint16_t next_growth_capacity() const ATHENA_NOEXCEPT;
        athena_status_t ensure_capacity_for_one() ATHENA_NOEXCEPT;
        void finish_element_construction() ATHENA_NOEXCEPT;
        void destroy_elements() ATHENA_NOEXCEPT;
        T* allocate_elements(uint16_t capacity) ATHENA_NOEXCEPT;
        void deallocate_elements() ATHENA_NOEXCEPT;
        uint16_t* allocate_generations(uint16_t capacity) ATHENA_NOEXCEPT;
        void deallocate_generations() ATHENA_NOEXCEPT;
        uint16_t next_generation_value() ATHENA_NOEXCEPT;

        T* data_;
        uint16_t size_;
        uint16_t capacity_;
        memory_resource* resource_;
        uint8_t owns_data_;
        uint8_t growth_enabled_;
        uint32_t reallocations_;
        uint16_t* generations_;
        uint8_t generations_enabled_;
        uint16_t next_generation_;
    };
}

/* ======================== END SECTION 15 ================================== */

/* ========================================================================== */
/* SECTION 16 — C++ VECTOR IMPLEMENTATION                                     */
/* ========================================================================== */

namespace athena
{
    template <typename T>
    vector<T>::vector() ATHENA_NOEXCEPT
        : data_(0),
          size_(0u),
          capacity_(0u),
          resource_(0),
          owns_data_(0u),
          growth_enabled_(0u),
          reallocations_(0u),
          generations_(0),
          generations_enabled_(0u),
          next_generation_(1u)
    {
    }

    template <typename T>
    vector<T>::vector(memory_resource& resource) ATHENA_NOEXCEPT
        : data_(0),
          size_(0u),
          capacity_(0u),
          resource_(&resource),
          owns_data_(0u),
          growth_enabled_(0u),
          reallocations_(0u),
          generations_(0),
          generations_enabled_(0u),
          next_generation_(1u)
    {
    }

    template <typename T>
    vector<T>::vector(
        void* external_storage,
        uint16_t capacity,
        memory_resource* resource) ATHENA_NOEXCEPT
        : data_((T*)external_storage),
          size_(0u),
          capacity_(external_storage != 0 ? capacity : 0u),
          resource_(resource),
          owns_data_(0u),
          growth_enabled_(0u),
          reallocations_(0u),
          generations_(0),
          generations_enabled_(0u),
          next_generation_(1u)
    {
    }

    template <typename T>
    vector<T>::vector(vector&& other) ATHENA_NOEXCEPT
        : data_(other.data_),
          size_(other.size_),
          capacity_(other.capacity_),
          resource_(other.resource_),
          owns_data_(other.owns_data_),
          growth_enabled_(other.growth_enabled_),
          reallocations_(other.reallocations_),
          generations_(other.generations_),
          generations_enabled_(other.generations_enabled_),
          next_generation_(other.next_generation_)
    {
        other.data_ = 0;
        other.size_ = 0u;
        other.capacity_ = 0u;
        other.resource_ = 0;
        other.owns_data_ = 0u;
        other.growth_enabled_ = 0u;
        other.reallocations_ = 0u;
        other.generations_ = 0;
        other.generations_enabled_ = 0u;
        other.next_generation_ = 1u;
    }

    template <typename T>
    vector<T>::~vector() ATHENA_NOEXCEPT
    {
        release();
    }

    template <typename T>
    vector<T>& vector<T>::operator=(vector&& other) ATHENA_NOEXCEPT
    {
        if (this != &other)
        {
            release();
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            resource_ = other.resource_;
            owns_data_ = other.owns_data_;
            growth_enabled_ = other.growth_enabled_;
            reallocations_ = other.reallocations_;
            generations_ = other.generations_;
            generations_enabled_ = other.generations_enabled_;
            next_generation_ = other.next_generation_;

            other.data_ = 0;
            other.size_ = 0u;
            other.capacity_ = 0u;
            other.resource_ = 0;
            other.owns_data_ = 0u;
            other.growth_enabled_ = 0u;
            other.reallocations_ = 0u;
            other.generations_ = 0;
            other.next_generation_ = 1u;
        }
        return *this;
    }

    template <typename T>
    uint16_t vector<T>::size() const ATHENA_NOEXCEPT
    {
        return size_;
    }

    template <typename T>
    uint16_t vector<T>::capacity() const ATHENA_NOEXCEPT
    {
        return capacity_;
    }

    template <typename T>
    uint8_t vector<T>::empty() const ATHENA_NOEXCEPT
    {
        return size_ == 0u ? 1u : 0u;
    }

    template <typename T>
    T* vector<T>::data() ATHENA_NOEXCEPT
    {
        return data_;
    }

    template <typename T>
    const T* vector<T>::data() const ATHENA_NOEXCEPT
    {
        return data_;
    }

    template <typename T>
    typename vector<T>::iterator vector<T>::begin() ATHENA_NOEXCEPT
    {
        return data_;
    }

    template <typename T>
    typename vector<T>::iterator vector<T>::end() ATHENA_NOEXCEPT
    {
        return size_ == 0u ? data_ : data_ + size_;
    }

    template <typename T>
    typename vector<T>::const_iterator vector<T>::begin() const ATHENA_NOEXCEPT
    {
        return data_;
    }

    template <typename T>
    typename vector<T>::const_iterator vector<T>::end() const ATHENA_NOEXCEPT
    {
        return size_ == 0u ? data_ : data_ + size_;
    }

    template <typename T>
    T& vector<T>::operator[](uint16_t index) ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(index < size_);
        return data_[index];
    }

    template <typename T>
    const T& vector<T>::operator[](uint16_t index) const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(index < size_);
        return data_[index];
    }

    template <typename T>
    T& vector<T>::front() ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(size_ != 0u);
        return data_[0];
    }

    template <typename T>
    T& vector<T>::back() ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(size_ != 0u);
        return data_[size_ - 1u];
    }

    template <typename T>
    const T& vector<T>::front() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(size_ != 0u);
        return data_[0];
    }

    template <typename T>
    const T& vector<T>::back() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(size_ != 0u);
        return data_[size_ - 1u];
    }

    template <typename T>
    athena_status_t vector<T>::enable_growth(uint8_t enabled) ATHENA_NOEXCEPT
    {
#if ATHENA_REALLOCATION_ENABLED
        growth_enabled_ = enabled != 0u ? 1u : 0u;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
        (void)enabled;
        growth_enabled_ = 0u;
        return enabled != 0u
                   ? (athena_status_t)ATHENA_STATUS_NOT_COMPILED
                   : (athena_status_t)ATHENA_STATUS_SUCCESS;
#endif
    }

    template <typename T>
    uint8_t vector<T>::growth_enabled() const ATHENA_NOEXCEPT
    {
        return growth_enabled_;
    }

    template <typename T>
    uint16_t vector<T>::next_growth_capacity() const ATHENA_NOEXCEPT
    {
        if (capacity_ == 0u)
        {
            return 4u;
        }
        if (capacity_ >= 32768u)
        {
            return 0xFFFFu;
        }
        return (uint16_t)(capacity_ * 2u);
    }

    template <typename T>
    athena_status_t vector<T>::ensure_capacity_for_one() ATHENA_NOEXCEPT
    {
        if (size_ < capacity_)
        {
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
        if (size_ == 0xFFFFu)
        {
            return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }
        return reserve(next_growth_capacity());
    }

    template <typename T>
    athena_status_t vector<T>::reserve(uint16_t new_capacity) ATHENA_NOEXCEPT
    {
        if (new_capacity <= capacity_)
        {
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
        if ((growth_enabled_ == 0u) || (resource_ == 0))
        {
            return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }

        const uint16_t old_capacity = capacity_;
        (void)old_capacity;
        T* new_data = allocate_elements(new_capacity);
        if (new_data == 0)
        {
            return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }

        uint16_t* new_generations = 0;
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_enabled_ != 0u)
        {
            new_generations = allocate_generations(new_capacity);
            if (new_generations == 0)
            {
                resource_->deallocate(
                    new_data, (uint32_t)new_capacity * sizeof(T), ATHENA_ALIGNOF(T));
                return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
            }
        }
#endif

        if (data_ != 0)
        {
            detail::vector_operations<T>::move_construct(
                new_data, data_, size_);
            detail::vector_operations<T>::destroy(data_, size_);
        }
        if (owns_data_ != 0u)
        {
            resource_->deallocate(data_, (uint32_t)capacity_ * sizeof(T), ATHENA_ALIGNOF(T));
        }
        data_ = new_data;
        capacity_ = new_capacity;
        owns_data_ = 1u;
        ++reallocations_;

#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_enabled_ != 0u)
        {
            if (generations_ != 0)
            {
                for (uint16_t index = 0u; index < size_; ++index)
                {
                    new_generations[index] = generations_[index];
                }
                resource_->deallocate(
                    generations_, (uint32_t)old_capacity * sizeof(uint16_t), ATHENA_ALIGNOF(uint16_t));
            }
            generations_ = new_generations;
        }
#else
        (void)new_generations;
#endif
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }

    template <typename T>
    athena_status_t vector<T>::resize(uint16_t new_size) ATHENA_NOEXCEPT
    {
        if (new_size > capacity_)
        {
            const athena_status_t status = reserve(new_size);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
        }

        if (new_size < size_)
        {
            for (uint16_t index = new_size; index < size_; ++index)
            {
                data_[index].~T();
#if ATHENA_VECTOR_GENERATIONS_ENABLED
                if (generations_ != 0)
                {
                    generations_[index] = 0u;
                }
#endif
            }
        }
        else
        {
            for (uint16_t index = size_; index < new_size; ++index)
            {
                new (data_ + index) T();
#if ATHENA_VECTOR_GENERATIONS_ENABLED
                if (generations_ != 0)
                {
                    generations_[index] = next_generation_value();
                }
#endif
            }
        }
        size_ = new_size;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }

    template <typename T>
    athena_status_t vector<T>::push_back(const T& value) ATHENA_NOEXCEPT
    {
        const athena_status_t status = ensure_capacity_for_one();
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        new (data_ + size_) T(value);
        finish_element_construction();
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }

    template <typename T>
    athena_status_t vector<T>::push_back(T&& value) ATHENA_NOEXCEPT
    {
        const athena_status_t status = ensure_capacity_for_one();
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        new (data_ + size_) T(std::move(value));
        finish_element_construction();
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }

    template <typename T>
    void vector<T>::finish_element_construction() ATHENA_NOEXCEPT
    {
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_ != 0)
        {
            generations_[size_] = next_generation_value();
        }
#endif
        ++size_;
    }

    template <typename T>
    void vector<T>::pop_back() ATHENA_NOEXCEPT
    {
        if (size_ == 0u)
        {
            return;
        }
        --size_;
        data_[size_].~T();
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_ != 0)
        {
            generations_[size_] = 0u;
        }
#endif
    }

    template <typename T>
    void vector<T>::clear() ATHENA_NOEXCEPT
    {
        destroy_elements();
        size_ = 0u;
    }

    template <typename T>
    void vector<T>::destroy_elements() ATHENA_NOEXCEPT
    {
        detail::vector_operations<T>::destroy(data_, size_);
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_ != 0)
        {
            for (uint16_t index = 0u; index < size_; ++index)
            {
                generations_[index] = 0u;
            }
        }
#endif
    }

    template <typename T>
    void vector<T>::release() ATHENA_NOEXCEPT
    {
        destroy_elements();
        deallocate_generations();
        deallocate_elements();
        data_ = 0;
        size_ = 0u;
        capacity_ = 0u;
        resource_ = 0;
        owns_data_ = 0u;
        growth_enabled_ = 0u;
        reallocations_ = 0u;
        generations_enabled_ = 0u;
        next_generation_ = 1u;
    }

    template <typename T>
    void vector<T>::deallocate_elements() ATHENA_NOEXCEPT
    {
        if ((owns_data_ != 0u) && (resource_ != 0))
        {
            resource_->deallocate(data_, (uint32_t)capacity_ * sizeof(T), ATHENA_ALIGNOF(T));
        }
    }

    template <typename T>
    void vector<T>::deallocate_generations() ATHENA_NOEXCEPT
    {
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if ((generations_ != 0) && (resource_ != 0))
        {
            resource_->deallocate(
                generations_, (uint32_t)capacity_ * sizeof(uint16_t), ATHENA_ALIGNOF(uint16_t));
        }
#endif
        generations_ = 0;
    }

    template <typename T>
    void vector<T>::swap(vector& other) ATHENA_NOEXCEPT
    {
        T* data = data_;
        uint16_t size = size_;
        uint16_t capacity = capacity_;
        memory_resource* resource = resource_;
        uint8_t owns_data = owns_data_;
        uint8_t growth_enabled = growth_enabled_;
        uint32_t reallocations = reallocations_;
        uint16_t* generations = generations_;
        uint8_t generations_enabled = generations_enabled_;
        uint16_t next_generation = next_generation_;

        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        resource_ = other.resource_;
        owns_data_ = other.owns_data_;
        growth_enabled_ = other.growth_enabled_;
        reallocations_ = other.reallocations_;
        generations_ = other.generations_;
        generations_enabled_ = other.generations_enabled_;
        next_generation_ = other.next_generation_;

        other.data_ = data;
        other.size_ = size;
        other.capacity_ = capacity;
        other.resource_ = resource;
        other.owns_data_ = owns_data;
        other.growth_enabled_ = growth_enabled;
        other.reallocations_ = reallocations;
        other.generations_ = generations;
        other.generations_enabled_ = generations_enabled;
        other.next_generation_ = next_generation;
    }

    template <typename T>
    uint32_t vector<T>::reallocation_count() const ATHENA_NOEXCEPT
    {
        return reallocations_;
    }

    template <typename T>
    uint8_t vector<T>::owns_data() const ATHENA_NOEXCEPT
    {
        return owns_data_;
    }

    template <typename T>
    athena_status_t vector<T>::enable_generations(uint8_t enabled)
        ATHENA_NOEXCEPT
    {
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (enabled == 0u)
        {
            generations_enabled_ = 0u;
            deallocate_generations();
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
        if (generations_ != 0)
        {
            generations_enabled_ = 1u;
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
        if (resource_ == 0)
        {
            return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }
        if (capacity_ == 0u)
        {
            generations_enabled_ = 1u;
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
        generations_ = allocate_generations(capacity_);
        if (generations_ == 0)
        {
            return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }
        generations_enabled_ = 1u;
        for (uint16_t index = 0u; index < size_; ++index)
        {
            generations_[index] = next_generation_value();
        }
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
        (void)enabled;
        return enabled != 0u
                   ? (athena_status_t)ATHENA_STATUS_NOT_COMPILED
                   : (athena_status_t)ATHENA_STATUS_SUCCESS;
#endif
    }

    template <typename T>
    uint8_t vector<T>::generations_enabled() const ATHENA_NOEXCEPT
    {
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        return generations_enabled_;
#else
        return 0u;
#endif
    }

    template <typename T>
    vector_handle vector<T>::handle_at(uint16_t index) const ATHENA_NOEXCEPT
    {
        vector_handle handle;
        if (index >= size_)
        {
            handle.index = (uint16_t)ATHENA_INVALID_ID16;
            handle.generation = 0u;
            return handle;
        }
        handle.index = index;
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        handle.generation = generations_ != 0 ? generations_[index] : 0u;
#else
        handle.generation = 0u;
#endif
        return handle;
    }

    template <typename T>
    uint8_t vector<T>::is_valid(vector_handle handle) const ATHENA_NOEXCEPT
    {
        if ((handle.index == (uint16_t)ATHENA_INVALID_ID16) ||
            (handle.index >= size_))
        {
            return 0u;
        }
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if (generations_ != 0)
        {
            return (handle.generation != 0u) &&
                   (handle.generation == generations_[handle.index]) ? 1u : 0u;
        }
#endif
        (void)handle;
        return 1u;
    }

    template <typename T>
    T* vector<T>::allocate_elements(uint16_t capacity) ATHENA_NOEXCEPT
    {
        if ((resource_ == 0) || (capacity == 0u) ||
            ((uint32_t)capacity > 0xFFFFFFFFu / sizeof(T)))
        {
            return 0;
        }
        return (T*)resource_->allocate((uint32_t)capacity * sizeof(T), ATHENA_ALIGNOF(T));
    }

    template <typename T>
    uint16_t* vector<T>::allocate_generations(uint16_t capacity) ATHENA_NOEXCEPT
    {
#if ATHENA_VECTOR_GENERATIONS_ENABLED
        if ((resource_ == 0) || (capacity == 0u) ||
            ((uint32_t)capacity > 0xFFFFFFFFu / sizeof(uint16_t)))
        {
            return 0;
        }
        return (uint16_t*)resource_->allocate(
            (uint32_t)capacity * sizeof(uint16_t), ATHENA_ALIGNOF(uint16_t));
#else
        (void)capacity;
        return 0;
#endif
    }

    template <typename T>
    uint16_t vector<T>::next_generation_value() ATHENA_NOEXCEPT
    {
        const uint16_t result = next_generation_;
        ++next_generation_;
        if (next_generation_ == 0u)
        {
            next_generation_ = 1u;
        }
        return result;
    }
}

/* ======================== END SECTION 16 ================================== */
#endif

#endif
