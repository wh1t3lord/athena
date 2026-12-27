/*
 * Athena — single-header UI infrastructure.
 *
 * Copyright (c) 2026 wh1t3lord
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * The full license text is available in the repository's LICENSE file.
 * SPDX-License-Identifier: Apache-2.0
 */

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
/*   07A. Deterministic baking types                                          */
/*   07A1. From-memory source compilation types                               */
/*   07B. Semantic image types                                                */
/*   07C. Semantic chunk streaming types                                      */
/*   07D. Offline layout types                                                */
/*   07E. Display list and batching types                                     */
/*   07E1. Per-session document zoom                                          */
/*   07F. Reference rendering types                                           */
/*   08. Public API                                                           */
/*   09. C++ convenience API                                                  */
/*   10. Implementation: versions, features and configuration                 */
/*   11. Implementation: UTF-8                                                */
/*   12. Implementation: binary package header                                */
/*   13. C++ memory resources                                                 */
/*   14. Implementation: memory resources                                     */
/*   15. C++ vector declaration                                               */
/*   16. C++ vector implementation                                            */
/*   16A. C++ PMR string                                                      */
/*   17. C++ inplace vector and span                                          */
/*   17A. Streaming JSON SAX parser                                           */
/*   18. C++ chunked vector                                                   */
/*   19. Offset allocator declaration                                         */
/*   20. Offset allocator implementation                                      */
/*   21. Adaptive memory and streaming policy                                 */
/*   22. CPU streaming declaration                                            */
/*   23. CPU streaming implementation                                         */
/*   24. GPU streaming declaration                                            */
/*   25. GPU streaming implementation                                         */
/*   26. Package directory implementation                                     */
/*   27. Two-read package loader implementation                               */
/*   28. Deterministic package writer implementation                          */
/*   29. Semantic image implementation                                        */
/*   30. Semantic chunk streaming implementation                              */
/*   31. Offline layout implementation                                        */
/*   32. Display list and batching implementation                             */
/*   33. Reference offscreen rendering implementation                         */
/*   34. From-memory source compilation                                       */
/* ========================================================================== */

/* ========================================================================== */
/* SECTION 01 — LANGUAGE CONFIGURATION                                        */
/* ========================================================================== */

#include <assert.h>
#include <math.h>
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
    #if defined(_MSC_VER)
        #define ATHENA_ALIGNAS(alignment) __declspec(align(alignment))
        #define ATHENA_ALIGNOF(type) __alignof(type)
    #else
        #define ATHENA_ALIGNAS(alignment) __attribute__((aligned(alignment)))
        #define ATHENA_ALIGNOF(type) __alignof__(type)
    #endif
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
/* Every feature defaults to ATHENA_FEATURES_DEFAULT=1. Define an individual */
/* feature to zero to opt out consistently in implementation and consumers.   */
/* ATHENA_FEATURES_DEFAULT=0 is an explicit whole-library opt-out. Runtime    */
/* enablement is independently controlled by athena_config_t.                */
/* ========================================================================== */

#ifndef ATHENA_FEATURES_DEFAULT
    #define ATHENA_FEATURES_DEFAULT 1
#endif

#if ATHENA_FEATURES_DEFAULT
#ifndef ATHENA_REALLOCATION_ENABLED
    #define ATHENA_REALLOCATION_ENABLED 1
#endif
#ifndef ATHENA_SOURCE_LOADER_ENABLED
    #define ATHENA_SOURCE_LOADER_ENABLED 1
#endif
#ifndef ATHENA_SLUG_ENABLED
    #define ATHENA_SLUG_ENABLED 1
#endif
#ifndef ATHENA_FREETYPE_ENABLED
    #define ATHENA_FREETYPE_ENABLED 1
#endif
#ifndef ATHENA_HARFBUZZ_ENABLED
    #define ATHENA_HARFBUZZ_ENABLED 1
#endif
#ifndef ATHENA_DAV1D_ENABLED
    #define ATHENA_DAV1D_ENABLED 1
#endif
#ifndef ATHENA_MINIAUDIO_ENABLED
    #define ATHENA_MINIAUDIO_ENABLED 1
#endif
#ifndef ATHENA_SVG_ENABLED
    #define ATHENA_SVG_ENABLED 1
#endif
#ifndef ATHENA_LOTTIE_ENABLED
    #define ATHENA_LOTTIE_ENABLED 1
#endif
#ifndef ATHENA_VECTOR_GENERATIONS_ENABLED
    #define ATHENA_VECTOR_GENERATIONS_ENABLED 1
#endif
#ifndef ATHENA_CONTAINER_COUNTERS_ENABLED
    #define ATHENA_CONTAINER_COUNTERS_ENABLED 1
#endif
#ifndef ATHENA_OFFSET_ALLOCATOR_ENABLED
    #define ATHENA_OFFSET_ALLOCATOR_ENABLED 1
#endif
#ifndef ATHENA_STREAMING_POLICY_ENABLED
    #define ATHENA_STREAMING_POLICY_ENABLED 1
#endif
#ifndef ATHENA_CPU_STREAMING_ENABLED
    #define ATHENA_CPU_STREAMING_ENABLED 1
#endif
#ifndef ATHENA_GPU_STREAMING_ENABLED
    #define ATHENA_GPU_STREAMING_ENABLED 1
#endif
#ifndef ATHENA_PACKAGE_LOADER_ENABLED
    #define ATHENA_PACKAGE_LOADER_ENABLED 1
#endif
#ifndef ATHENA_BAKER_ENABLED
    #define ATHENA_BAKER_ENABLED 1
#endif
#ifndef ATHENA_SEMANTIC_ENABLED
    #define ATHENA_SEMANTIC_ENABLED 1
#endif
#ifndef ATHENA_SEMANTIC_STREAM_ENABLED
    #define ATHENA_SEMANTIC_STREAM_ENABLED 1
#endif
#ifndef ATHENA_LAYOUT_ENABLED
    #define ATHENA_LAYOUT_ENABLED 1
#endif
#ifndef ATHENA_PAINT_ENABLED
    #define ATHENA_PAINT_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_REFERENCE_ENABLED
    #define ATHENA_BACKEND_REFERENCE_ENABLED 1
#endif
#ifndef ATHENA_RML_ENABLED
    #define ATHENA_RML_ENABLED 1
#endif
#ifndef ATHENA_PROFILING_ENABLED
    #define ATHENA_PROFILING_ENABLED 1
#endif
#ifndef ATHENA_TRACY_ENABLED
    #define ATHENA_TRACY_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_D3D9_ENABLED
    #define ATHENA_BACKEND_D3D9_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_D3D10_ENABLED
    #define ATHENA_BACKEND_D3D10_ENABLED 1
#endif
#ifndef ATHENA_ZOOM_ENABLED
    #define ATHENA_ZOOM_ENABLED 1
#endif
#ifndef ATHENA_BMP_ENABLED
    #define ATHENA_BMP_ENABLED 1
#endif
#ifndef ATHENA_HTML10_ENABLED
    #define ATHENA_HTML10_ENABLED 1
#endif
#ifndef ATHENA_HTML20_ENABLED
    #define ATHENA_HTML20_ENABLED 1
#endif
#ifndef ATHENA_HTML32_ENABLED
    #define ATHENA_HTML32_ENABLED 1
#endif
#ifndef ATHENA_HTML401_ENABLED
    #define ATHENA_HTML401_ENABLED 1
#endif
#ifndef ATHENA_XHTML_ENABLED
    #define ATHENA_XHTML_ENABLED 1
#endif
#ifndef ATHENA_HTML50_ENABLED
    #define ATHENA_HTML50_ENABLED 1
#endif
#ifndef ATHENA_STRING_ENABLED
    #define ATHENA_STRING_ENABLED 1
#endif
#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 1
#endif
#ifndef ATHENA_JSON_EXTERNAL_BOOST_ENABLED
    #define ATHENA_JSON_EXTERNAL_BOOST_ENABLED 1
#endif
#ifndef ATHENA_SOURCE_COMPILE_ENABLED
    #define ATHENA_SOURCE_COMPILE_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_D3D11_ENABLED
    #define ATHENA_BACKEND_D3D11_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_D3D12_ENABLED
    #define ATHENA_BACKEND_D3D12_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_VULKAN_ENABLED
    #define ATHENA_BACKEND_VULKAN_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_NRI_ENABLED
    #define ATHENA_BACKEND_NRI_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_BGFX_ENABLED
    #define ATHENA_BACKEND_BGFX_ENABLED 1
#endif
#ifndef ATHENA_BACKEND_SOKOL_ENABLED
    #define ATHENA_BACKEND_SOKOL_ENABLED 1
#endif
#else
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
#ifndef ATHENA_CONTAINER_COUNTERS_ENABLED
    #define ATHENA_CONTAINER_COUNTERS_ENABLED 0
#endif
#ifndef ATHENA_OFFSET_ALLOCATOR_ENABLED
    #define ATHENA_OFFSET_ALLOCATOR_ENABLED 0
#endif
#ifndef ATHENA_STREAMING_POLICY_ENABLED
    #define ATHENA_STREAMING_POLICY_ENABLED 0
#endif
#ifndef ATHENA_CPU_STREAMING_ENABLED
    #define ATHENA_CPU_STREAMING_ENABLED 0
#endif
#ifndef ATHENA_GPU_STREAMING_ENABLED
    #define ATHENA_GPU_STREAMING_ENABLED 0
#endif
#ifndef ATHENA_PACKAGE_LOADER_ENABLED
    #define ATHENA_PACKAGE_LOADER_ENABLED 0
#endif
#ifndef ATHENA_BAKER_ENABLED
    #define ATHENA_BAKER_ENABLED 0
#endif
#ifndef ATHENA_SEMANTIC_ENABLED
    #define ATHENA_SEMANTIC_ENABLED 0
#endif
#ifndef ATHENA_SEMANTIC_STREAM_ENABLED
    #define ATHENA_SEMANTIC_STREAM_ENABLED 0
#endif
#ifndef ATHENA_LAYOUT_ENABLED
    #define ATHENA_LAYOUT_ENABLED 0
#endif
#ifndef ATHENA_PAINT_ENABLED
    #define ATHENA_PAINT_ENABLED 0
#endif
#ifndef ATHENA_BACKEND_REFERENCE_ENABLED
    #define ATHENA_BACKEND_REFERENCE_ENABLED 0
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
#ifndef ATHENA_ZOOM_ENABLED
    #define ATHENA_ZOOM_ENABLED 0
#endif
#ifndef ATHENA_BMP_ENABLED
    #define ATHENA_BMP_ENABLED 0
#endif
#ifndef ATHENA_HTML10_ENABLED
    #define ATHENA_HTML10_ENABLED 0
#endif
#ifndef ATHENA_HTML20_ENABLED
    #define ATHENA_HTML20_ENABLED 0
#endif
#ifndef ATHENA_HTML32_ENABLED
    #define ATHENA_HTML32_ENABLED 0
#endif
#ifndef ATHENA_HTML401_ENABLED
    #define ATHENA_HTML401_ENABLED 0
#endif
#ifndef ATHENA_XHTML_ENABLED
    #define ATHENA_XHTML_ENABLED 0
#endif
#ifndef ATHENA_HTML50_ENABLED
    #define ATHENA_HTML50_ENABLED 0
#endif
#ifndef ATHENA_STRING_ENABLED
    #define ATHENA_STRING_ENABLED 0
#endif
#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 0
#endif
#ifndef ATHENA_JSON_EXTERNAL_BOOST_ENABLED
    #define ATHENA_JSON_EXTERNAL_BOOST_ENABLED 0
#endif
#ifndef ATHENA_SOURCE_COMPILE_ENABLED
    #define ATHENA_SOURCE_COMPILE_ENABLED 0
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
#endif
#ifndef ATHENA_JSON_PRECISE_ENABLED
    #define ATHENA_JSON_PRECISE_ENABLED ATHENA_JSON_ENABLED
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
#define ATHENA_BINARY_FORMAT_MINOR 1u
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
    ATHENA_STATUS_INVALID_STATE = 13,
    ATHENA_STATUS_PENDING = 14,
    ATHENA_STATUS_BUSY = 15,
    ATHENA_STATUS_CANCELLED = 16,
    ATHENA_STATUS_END_OF_STREAM = 17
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
    ATHENA_FEATURE_BACKEND_SOKOL = 19,
    ATHENA_FEATURE_CPU_STREAMING = 20,
    ATHENA_FEATURE_GPU_STREAMING = 21,
    ATHENA_FEATURE_STREAMING_POLICY = 22,
    ATHENA_FEATURE_PACKAGE_LOADER = 23,
    ATHENA_FEATURE_BAKER = 24,
    ATHENA_FEATURE_SEMANTIC = 25,
    ATHENA_FEATURE_SEMANTIC_STREAM = 26,
    ATHENA_FEATURE_LAYOUT = 27,
    ATHENA_FEATURE_PAINT = 28,
    ATHENA_FEATURE_REFERENCE_RENDERER = 29,
    ATHENA_FEATURE_ZOOM = 30,
    ATHENA_FEATURE_BMP = 31,
    ATHENA_FEATURE_HTML_1_0 = 32,
    ATHENA_FEATURE_SOURCE_COMPILER = 33,
    ATHENA_FEATURE_HTML_2_0 = 34,
    ATHENA_FEATURE_HTML_3_2 = 35,
    ATHENA_FEATURE_HTML_4_01 = 36,
    ATHENA_FEATURE_STRING = 37,
    ATHENA_FEATURE_JSON = 38,
    ATHENA_FEATURE_JSON_PRECISE = 39,
    ATHENA_FEATURE_JSON_EXTERNAL_BOOST = 40,
    ATHENA_FEATURE_XHTML = 41,
    ATHENA_FEATURE_HTML_5_0 = 42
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

/* Streaming policy state is fixed-size and owned by the caller. Budgets and  */
/* offsets use uint32_t; small controls and window indices use uint8_t/uint16_t.*/
#define ATHENA_STREAMING_CONFIG_VERSION 1u
#define ATHENA_STREAMING_POLICY_VERSION 1u
#define ATHENA_STREAMING_WINDOW_CAPACITY 16u

typedef uint8_t athena_stream_domain_t;
enum
{
    ATHENA_STREAM_DOMAIN_CPU = 0,
    ATHENA_STREAM_DOMAIN_GPU = 1
};

enum
{
    ATHENA_STREAM_RUNTIME_CPU = 0x01,
    ATHENA_STREAM_RUNTIME_GPU = 0x02
};

typedef uint8_t athena_stream_mode_t;
enum
{
    ATHENA_STREAM_MODE_FIXED = 0,
    ATHENA_STREAM_MODE_GROWTH = 1,
    ATHENA_STREAM_MODE_ADAPTIVE = 2
};

enum
{
    ATHENA_STREAM_HINT_SEQUENTIAL = 0x01,
    ATHENA_STREAM_HINT_TRANSIENT = 0x02,
    ATHENA_STREAM_HINT_PERSISTENT = 0x04,
    ATHENA_STREAM_HINT_PREFETCH = 0x08,
    ATHENA_STREAM_HINT_PINNED = 0x10,
    ATHENA_STREAM_HINT_IN_FLIGHT = 0x20
};

typedef struct athena_streaming_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t warmup_frames;
    uint16_t reserved;
    uint32_t budget_bytes;
    uint32_t reserve_bytes;
    uint32_t initial_capacity_bytes;
    uint32_t large_request_bytes;
    uint32_t stream_chunk_bytes;
    athena_stream_mode_t mode;
    uint8_t runtime_flags;
    uint8_t window_size;
    uint8_t sustain_samples;
    uint8_t high_threshold;
    uint8_t low_threshold;
    uint8_t ema_alpha;
    uint8_t headroom_percent;
} athena_streaming_config_t;

typedef uint8_t athena_stream_action_t;
enum
{
    ATHENA_STREAM_ACTION_RESIDENT = 0,
    ATHENA_STREAM_ACTION_GROW = 1,
    ATHENA_STREAM_ACTION_STREAM = 2,
    ATHENA_STREAM_ACTION_REJECT = 3
};

enum
{
    ATHENA_STREAM_DECISION_BYPASS = 0x01,
    ATHENA_STREAM_DECISION_EVICT = 0x02,
    ATHENA_STREAM_DECISION_USES_RESERVE = 0x04,
    ATHENA_STREAM_DECISION_CAPACITY_LIMITED = 0x08
};

typedef struct athena_stream_decision_t
{
    athena_stream_action_t action;
    uint8_t flags;
    uint16_t reserved;
    uint32_t target_capacity_bytes;
    uint32_t chunk_bytes;
} athena_stream_decision_t;

typedef struct athena_streaming_stats_t
{
    uint32_t high_water_bytes;
    uint32_t ema_bytes;
    uint32_t window_peak_bytes;
    uint32_t target_capacity_bytes;
    uint32_t recommended_capacity_bytes;
    uint32_t growth_count;
    uint16_t frame_count;
    uint16_t ema_percent;
    uint8_t sample_count;
    uint8_t high_pressure;
    uint8_t runtime_flags;
    uint8_t reserved;
} athena_streaming_stats_t;

typedef struct athena_streaming_policy_t
{
    athena_streaming_config_t config;
    uint32_t samples[ATHENA_STREAMING_WINDOW_CAPACITY];
    uint32_t target_capacity_bytes;
    uint32_t recommended_capacity_bytes;
    uint32_t ema_bytes;
    uint32_t window_peak_bytes;
    uint32_t high_water_bytes;
    uint32_t growth_count;
    uint32_t regular_bytes;
    uint32_t reserved_bytes;
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t frame_count;
    uint16_t ema_percent;
    uint16_t domain;
    uint8_t sample_index;
    uint8_t sample_count;
    uint8_t high_pressure;
    uint8_t initialized;
} athena_streaming_policy_t;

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
/* use the serialization ABI declared by the header. reserved[0] stores the   */
/* byte size of the section directory; reserved[1] remains zero.             */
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

#define ATHENA_PACKAGE_SECTION_RECORD_SIZE 24u
#define ATHENA_PACKAGE_SECTION_VERSION 1u
#define ATHENA_PACKAGE_DIRECTORY_MAX_BYTES 0xFFFFu
#define ATHENA_PACKAGE_MAX_SECTIONS \
    (ATHENA_PACKAGE_DIRECTORY_MAX_BYTES / ATHENA_PACKAGE_SECTION_RECORD_SIZE)
#define ATHENA_PACKAGE_RUNTIME_READ 0x01u

enum
{
    ATHENA_PACKAGE_SECTION_REQUIRED = 0x0001,
    ATHENA_PACKAGE_SECTION_CHUNKED = 0x0002,
    ATHENA_PACKAGE_SECTION_EXTERNAL = 0x0004,
    ATHENA_PACKAGE_SECTION_COMPRESSED = 0x0008,
    ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE = 0x0010
};

enum
{
    ATHENA_PACKAGE_SECTION_DOM = 1,
    ATHENA_PACKAGE_SECTION_CSS = 2,
    ATHENA_PACKAGE_SECTION_STRINGS = 3,
    ATHENA_PACKAGE_SECTION_RESOURCES = 4,
    ATHENA_PACKAGE_SECTION_LAYOUT = 5,
    ATHENA_PACKAGE_SECTION_PAINT = 6,
    ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST = 7,
    ATHENA_PACKAGE_SECTION_SOURCE_STRINGS = 8,
    ATHENA_PACKAGE_SECTION_SOURCES = 9,
    ATHENA_PACKAGE_SECTION_SOURCE_MAPS = 10,
    ATHENA_PACKAGE_SECTION_DOCUMENTS = 11,
    ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES = 12,
    ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES = 13,
    ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES = 14,
    ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP = 15,
    ATHENA_PACKAGE_SECTION_STRING_TABLE = 16,
    ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES = 17,
    ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS = 18,
    ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS = 19,
    ATHENA_PACKAGE_SECTION_CSS_LOOKUP = 20,
    ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP = 21,
    ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES = 22,
    ATHENA_PACKAGE_SECTION_CHUNK_DIRECTORY = 23,
    ATHENA_PACKAGE_SECTION_LAYOUT_TEXT = 24,
    ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS = 25,
    ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE = 26,
    ATHENA_PACKAGE_SECTION_PAINT_BATCHES = 27,
    ATHENA_PACKAGE_SECTION_PAINT_CLIPS = 28,
    ATHENA_PACKAGE_SECTION_ZOOM_VARIANTS = 29,
    ATHENA_PACKAGE_SECTION_ZOOM_DIRECTORIES = 30,
    ATHENA_PACKAGE_SECTION_ZOOM_LAYOUT = 31,
    ATHENA_PACKAGE_SECTION_ZOOM_TEXT = 32,
    ATHENA_PACKAGE_SECTION_ZOOM_GLYPHS = 33,
    ATHENA_PACKAGE_SECTION_ZOOM_PROFILE = 34,
    ATHENA_PACKAGE_SECTION_ZOOM_PAINT = 35,
    ATHENA_PACKAGE_SECTION_ZOOM_BATCHES = 36,
    ATHENA_PACKAGE_SECTION_ZOOM_CLIPS = 37,
    ATHENA_PACKAGE_SECTION_USER = 0x8000
};

typedef struct athena_package_section_t
{
    uint16_t id;
    uint16_t flags;
    uint16_t version;
    uint16_t stride;
    uint32_t offset;
    uint32_t size;
    uint16_t count;
    uint16_t chunk_count;
    uint16_t alignment;
    uint16_t reserved;
} athena_package_section_t;

ATHENA_STATIC_ASSERT(
    sizeof(athena_package_section_t) == ATHENA_PACKAGE_SECTION_RECORD_SIZE,
    "athena_package_section_t must remain exactly 24 bytes");

typedef struct athena_package_section_view_t
{
    const uint8_t* data;
    uint32_t size;
    uint16_t count;
    uint16_t chunk_count;
    uint16_t stride;
    uint16_t flags;
    uint16_t version;
    uint16_t reserved;
} athena_package_section_view_t;

typedef size_t (*athena_package_read_callback_t)(
    void* user_data, void* destination, uint32_t bytes);

typedef struct athena_package_reader_t
{
    void* memory;
    uint32_t memory_size;
    athena_package_read_callback_t read_callback;
    void* user_data;
    uint8_t runtime_flags;
    uint8_t reserved[3];
} athena_package_reader_t;

typedef struct athena_package_t
{
    athena_binary_header_t header;
    const uint8_t* payload;
    uint32_t payload_size;
    uint16_t read_calls;
    uint16_t reserved;
} athena_package_t;

/* ========================================================================== */
/* SECTION 07A — DETERMINISTIC BAKING TYPES                                   */
/*                                                                            */
/* Source records contain only offsets into their corresponding sections.    */
/* Baking inputs and plans are host-side structures and are never serialized. */
/* ========================================================================== */

#define ATHENA_BAKE_CONFIG_VERSION 1u
#define ATHENA_BAKE_PLAN_VERSION 1u
#define ATHENA_BAKE_RUNTIME_WRITE 0x01u

enum
{
    ATHENA_SOURCE_KIND_HTML = 1,
    ATHENA_SOURCE_KIND_CSS = 2,
    ATHENA_SOURCE_KIND_RESOURCE = 3,
    ATHENA_SOURCE_KIND_RML = 4,
    ATHENA_SOURCE_KIND_RCSS = 5
};

enum
{
    ATHENA_SOURCE_FLAG_EMBEDDED = 0x0001,
    ATHENA_SOURCE_FLAG_RUNTIME = 0x0002,
    ATHENA_SOURCE_FLAG_SHARED = 0x0004,
    ATHENA_SOURCE_FLAG_EXTERNAL_BAKED = 0x0008,
    ATHENA_SOURCE_FLAG_EXTERNAL_RUNTIME = 0x0010
};

enum
{
    ATHENA_RESOURCE_MODE_METADATA = 0,
    ATHENA_RESOURCE_MODE_EMBEDDED = 1,
    ATHENA_RESOURCE_MODE_EXTERNAL_BAKED = 2,
    ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME = 3
};

enum
{
    ATHENA_RESOURCE_FLAG_SHARED = 0x0001,
    ATHENA_RESOURCE_FLAG_PREFETCH = 0x0002
};

enum
{
    ATHENA_RESOURCE_DEPENDENCY_USES = 0x0001,
    ATHENA_RESOURCE_DEPENDENCY_PREFETCH = 0x0002
};

enum
{
    ATHENA_DOCUMENT_FLAG_DEFAULT = 0x0001,
    ATHENA_DOCUMENT_FLAG_SHARED_STYLES = 0x0002,
    ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES = 0x0004
};

enum
{
    ATHENA_DOCUMENT_RELATION_NAVIGATION = 0x0001
};

typedef struct athena_source_record_t
{
    uint32_t content_id;
    uint32_t path_offset;
    uint32_t source_offset;
    uint32_t source_size;
    uint16_t path_size;
    uint8_t kind;
    uint8_t flags;
} athena_source_record_t;

ATHENA_STATIC_ASSERT(sizeof(athena_source_record_t) == 20u,
    "athena_source_record_t must remain exactly 20 bytes");

typedef struct athena_source_map_t
{
    uint32_t content_id;
    uint32_t target_offset;
    uint32_t source_offset;
    uint32_t line;
    uint32_t column;
    uint16_t target_section_id;
    uint16_t source_index;
} athena_source_map_t;

ATHENA_STATIC_ASSERT(sizeof(athena_source_map_t) == 24u,
    "athena_source_map_t must remain exactly 24 bytes");

typedef struct athena_document_record_t
{
    uint32_t name_offset;
    uint16_t name_size;
    uint16_t document_id;
    uint16_t html_source_index;
    uint16_t first_source_index;
    uint16_t source_count;
    uint16_t style_count;
    uint16_t resource_count;
    uint16_t flags;
} athena_document_record_t;

ATHENA_STATIC_ASSERT(sizeof(athena_document_record_t) == 20u,
    "athena_document_record_t must remain exactly 20 bytes");

typedef struct athena_document_source_t
{
    uint16_t document_id;
    uint16_t slot;
    uint16_t source_index;
    uint16_t kind;
} athena_document_source_t;

ATHENA_STATIC_ASSERT(sizeof(athena_document_source_t) == 8u,
    "athena_document_source_t must remain exactly 8 bytes");

typedef struct athena_document_reference_t
{
    uint16_t source_document_id;
    uint16_t target_document_id;
    uint16_t relation;
    uint16_t source_index;
} athena_document_reference_t;

ATHENA_STATIC_ASSERT(sizeof(athena_document_reference_t) == 8u,
    "athena_document_reference_t must remain exactly 8 bytes");

typedef struct athena_resource_record_t
{
    uint32_t content_id;
    uint32_t data_offset;
    uint32_t data_size;
    uint16_t path_size;
    uint16_t source_index;
    uint16_t resource_index;
    uint16_t mode;
    uint16_t target_section_id;
    uint16_t flags;
    uint16_t first_dependency_index;
    uint16_t dependency_count;
} athena_resource_record_t;

ATHENA_STATIC_ASSERT(sizeof(athena_resource_record_t) == 28u,
    "athena_resource_record_t must remain exactly 28 bytes");

typedef struct athena_resource_dependency_t
{
    uint16_t source_resource_index;
    uint16_t target_resource_index;
    uint16_t relation;
    uint16_t reserved;
} athena_resource_dependency_t;

ATHENA_STATIC_ASSERT(sizeof(athena_resource_dependency_t) == 8u,
    "athena_resource_dependency_t must remain exactly 8 bytes");

typedef struct athena_resource_lookup_t
{
    uint16_t resource_index;
    uint16_t record_index;
} athena_resource_lookup_t;

ATHENA_STATIC_ASSERT(sizeof(athena_resource_lookup_t) == 4u,
    "athena_resource_lookup_t must remain exactly 4 bytes");

typedef struct athena_resource_file_header_t
{
    uint8_t magic[4];
    uint16_t format_version;
    uint16_t resource_count;
    uint32_t payload_size;
    uint32_t reserved;
} athena_resource_file_header_t;

ATHENA_STATIC_ASSERT(sizeof(athena_resource_file_header_t) == 16u,
    "athena_resource_file_header_t must remain exactly 16 bytes");

typedef struct athena_resource_data_view_t
{
    const uint8_t* data;
    uint32_t size;
    uint16_t resource_index;
    uint16_t mode;
} athena_resource_data_view_t;

ATHENA_STATIC_ASSERT(sizeof(athena_resource_data_view_t) == sizeof(void*) + 8u,
    "athena_resource_data_view_t host ABI changed");

typedef size_t (*athena_resource_read_callback_t)(
    void* user_data,
    const athena_resource_record_t* resource,
    athena_text_view_t path,
    uint32_t offset,
    void* destination,
    uint32_t bytes);

/* ========================================================================== */
/* SECTION 07A1 — FROM-MEMORY SOURCE COMPILATION TYPES                          */
/*                                                                            */
/* Input descriptors borrow text only during add_source. The compiler copies  */
/* input bytes before returning. Scratch, callbacks, and output buffers remain */
/* caller-owned. Binary sections use the existing versioned package format.   */
/* ========================================================================== */

#define ATHENA_SOURCE_COMPILE_CONFIG_VERSION 1u
#define ATHENA_SOURCE_SESSION_VERSION 1u

enum
{
    ATHENA_SOURCE_COMPILE_SEMANTIC = 0x0001,
    ATHENA_SOURCE_COMPILE_LAYOUT = 0x0002,
    ATHENA_SOURCE_COMPILE_PAINT = 0x0004,
    ATHENA_SOURCE_COMPILE_DEBUG_SOURCES = 0x0008,
    ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES = 0x0010,
    ATHENA_SOURCE_COMPILE_STREAM = 0x0020,
    ATHENA_SOURCE_COMPILE_REALLOCATION = 0x0040,
    ATHENA_SOURCE_COMPILE_CANCELLED = 0x0080
};

typedef void* (*athena_source_allocate_callback_t)(void* user_data,
    uint32_t bytes, uint16_t alignment);
typedef void (*athena_source_deallocate_callback_t)(void* user_data,
    void* pointer, uint32_t bytes, uint16_t alignment);

typedef struct athena_source_input_t
{
    athena_text_view_t logical_path;
    athena_text_view_t bytes;
    uint32_t external_size;
    uint16_t kind;
    uint16_t resource_mode;
} athena_source_input_t;

typedef struct athena_source_document_t
{
    athena_text_view_t name;
} athena_source_document_t;

typedef struct athena_source_reference_t
{
    athena_text_view_t target;
} athena_source_reference_t;

typedef struct athena_source_dependency_t
{
    athena_text_view_t source;
    athena_text_view_t target;
    uint16_t relation;
    uint16_t reserved;
} athena_source_dependency_t;

typedef struct athena_source_compile_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t html_profile;
    uint16_t css_profile;
    uint16_t viewport_width;
    uint16_t viewport_height;
    uint16_t font_size;
    uint16_t flags;
    void* memory;
    uint32_t memory_size;
    athena_source_allocate_callback_t allocate;
    athena_source_deallocate_callback_t deallocate;
    void* user_data;
    uint16_t document_count;
    uint16_t default_document_id;
    uint16_t payload_alignment;
    uint16_t chunk_bytes;
} athena_source_compile_config_t;

typedef struct athena_source_output_t
{
    void* package;
    uint32_t package_capacity;
    uint32_t package_size;
    void* resources;
    uint32_t resource_capacity;
    uint32_t resource_size;
    void* chunks;
    uint32_t chunk_capacity;
    uint32_t chunk_size;
    uint32_t payload_alignment;
} athena_source_output_t;

typedef struct athena_source_compile_stats_t
{
    uint32_t output_size;
    uint32_t memory_high_water;
    uint32_t source_bytes;
    uint16_t source_count;
    uint16_t document_count;
    uint16_t section_count;
    uint16_t allocation_count;
} athena_source_compile_stats_t;

typedef struct athena_source_session_t
{
    void* state;
    athena_source_compile_stats_t stats;
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t flags;
    uint16_t reserved;
} athena_source_session_t;

/* ======================== END SECTION 07A1 ================================ */

typedef struct athena_bake_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t html_profile;
    uint16_t css_profile;
    uint16_t required_features[ATHENA_FEATURE_WORD_COUNT];
    uint16_t optional_features[ATHENA_FEATURE_WORD_COUNT];
    uint16_t document_count;
    uint16_t default_document_id;
    uint16_t payload_alignment;
    uint16_t environment_profile;
    uint16_t package_flags;
    uint8_t runtime_flags;
    uint8_t reserved[3];
} athena_bake_config_t;

typedef struct athena_bake_section_input_t
{
    athena_package_section_t section;
    const void* data;
} athena_bake_section_input_t;

typedef struct athena_bake_plan_t
{
    athena_binary_header_t header;
    uint32_t output_size;
    uint16_t struct_version;
    uint8_t initialized;
    uint8_t reserved;
} athena_bake_plan_t;

/* ======================== END SECTION 07A ================================= */

/* ========================================================================== */
/* SECTION 07B — SEMANTIC IMAGE TYPES                                         */
/*                                                                            */
/* Serialized records contain indices and offsets only. A document's nodes    */
/* are preorder and contiguous; subtree_end is an exclusive node index.       */
/* String IDs index a lexicographically sorted table with unique byte strings.*/
/* ========================================================================== */

#define ATHENA_SEMANTIC_IMAGE_VERSION 1u

enum
{
    ATHENA_DOM_NODE_KIND_MASK = 0x0003,
    ATHENA_DOM_NODE_DOCUMENT = 0x0001,
    ATHENA_DOM_NODE_ELEMENT = 0x0002,
    ATHENA_DOM_NODE_TEXT = 0x0003,
    ATHENA_DOM_NODE_SELF_CLOSING = 0x0004
};

enum
{
    ATHENA_CSS_SELECTOR_PART_LAST = 0x0001,
    ATHENA_CSS_SELECTOR_DESCENDANT_BEFORE = 0x0002
};

enum
{
    ATHENA_CSS_LOOKUP_TAG = 0x0001,
    ATHENA_CSS_LOOKUP_ID = 0x0002,
    ATHENA_CSS_LOOKUP_CLASS = 0x0004
};

enum
{
    ATHENA_CSS_DECLARATION_IMPORTANT = 0x0001,
    ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY = 0x0002
};

typedef struct athena_interned_string_t
{
    uint32_t offset;
    uint16_t size;
    uint16_t reserved;
} athena_interned_string_t;

ATHENA_STATIC_ASSERT(sizeof(athena_interned_string_t) == 8u,
    "athena_interned_string_t must remain exactly 8 bytes");

typedef struct athena_dom_node_t
{
    uint16_t name_id;
    uint16_t text_id;
    uint16_t parent;
    uint16_t first_child;
    uint16_t next_sibling;
    uint16_t previous_sibling;
    uint16_t subtree_end;
    uint16_t first_attribute;
    uint16_t attribute_count;
    uint16_t document_id;
    uint16_t source_index;
    uint16_t flags;
} athena_dom_node_t;

ATHENA_STATIC_ASSERT(sizeof(athena_dom_node_t) == 24u,
    "athena_dom_node_t must remain exactly 24 bytes");

typedef struct athena_dom_attribute_t
{
    uint16_t name_id;
    uint16_t value_id;
    uint16_t node_index;
    uint16_t flags;
} athena_dom_attribute_t;

ATHENA_STATIC_ASSERT(sizeof(athena_dom_attribute_t) == 8u,
    "athena_dom_attribute_t must remain exactly 8 bytes");

typedef struct athena_dom_id_lookup_t
{
    uint16_t string_id;
    uint16_t node_index;
} athena_dom_id_lookup_t;

ATHENA_STATIC_ASSERT(sizeof(athena_dom_id_lookup_t) == 4u,
    "athena_dom_id_lookup_t must remain exactly 4 bytes");

typedef struct athena_css_rule_t
{
    uint16_t selector_text_id;
    uint16_t source_index;
    uint16_t first_part;
    uint16_t part_count;
    uint16_t first_declaration;
    uint16_t declaration_count;
    uint16_t flags;
    uint16_t reserved;
} athena_css_rule_t;

ATHENA_STATIC_ASSERT(sizeof(athena_css_rule_t) == 16u,
    "athena_css_rule_t must remain exactly 16 bytes");

typedef struct athena_css_selector_part_t
{
    uint16_t rule_index;
    uint16_t part_index;
    uint16_t tag_name_id;
    uint16_t id_name_id;
    uint16_t first_class;
    uint16_t class_count;
    uint16_t flags;
    uint16_t reserved;
} athena_css_selector_part_t;

ATHENA_STATIC_ASSERT(sizeof(athena_css_selector_part_t) == 16u,
    "athena_css_selector_part_t must remain exactly 16 bytes");

typedef struct athena_css_declaration_t
{
    uint16_t rule_index;
    uint16_t property_name_id;
    uint16_t value_id;
    uint16_t flags;
} athena_css_declaration_t;

ATHENA_STATIC_ASSERT(sizeof(athena_css_declaration_t) == 8u,
    "athena_css_declaration_t must remain exactly 8 bytes");

typedef struct athena_css_lookup_t
{
    uint16_t string_id;
    uint16_t rule_index;
    uint16_t part_index;
    uint16_t kind;
} athena_css_lookup_t;

ATHENA_STATIC_ASSERT(sizeof(athena_css_lookup_t) == 8u,
    "athena_css_lookup_t must remain exactly 8 bytes");

typedef struct athena_semantic_image_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t flags;
    uint16_t reserved;
    athena_package_section_view_t strings;
    athena_package_section_view_t string_table;
    athena_package_section_view_t nodes;
    athena_package_section_view_t attributes;
    athena_package_section_view_t rules;
    athena_package_section_view_t parts;
    athena_package_section_view_t declarations;
    athena_package_section_view_t lookup;
    athena_package_section_view_t id_lookup;
    athena_package_section_view_t classes;
    const athena_package_t* package;
} athena_semantic_image_t;

/* ======================== END SECTION 07B ================================= */

/* ========================================================================== */
/* SECTION 07B1 — RFC 1866 FORM REQUEST TYPES                                  */
/*                                                                            */
/* Form requests borrow the loaded semantic image and caller output storage. */
/* No network operation, DOM mutation, source parsing, or allocation occurs.  */
/* ========================================================================== */

typedef uint8_t athena_html20_form_method_t;
enum
{
    ATHENA_HTML20_FORM_METHOD_GET = 1,
    ATHENA_HTML20_FORM_METHOD_POST = 2
};

typedef struct athena_html20_form_request_t
{
    athena_text_view_t target;
    athena_text_view_t body;
    athena_text_view_t content_type;
    athena_html20_form_method_t method;
    uint8_t reserved8;
    uint16_t field_count;
    uint32_t reserved;
} athena_html20_form_request_t;

/* ======================== END SECTION 07B1 ================================ */

/* ========================================================================== */
/* SECTION 07C — SEMANTIC CHUNK STREAMING TYPES                               */
/*                                                                            */
/* Chunk offsets are absolute in the ATCH sidecar. Main-package semantic      */
/* section offsets are external and never converted to payload pointers.      */
/* ========================================================================== */

typedef athena_status_t (*athena_cpu_stream_read_callback_t)(void* user_data,
    uint16_t resource_id, uint32_t offset, void* destination, uint32_t bytes);

#define ATHENA_SEMANTIC_STREAM_CONFIG_VERSION 1u
#define ATHENA_SEMANTIC_STREAM_HANDLE_VERSION 1u
#define ATHENA_CHUNK_FILE_VERSION 1u
#define ATHENA_SEMANTIC_CHUNK_BYTE_RANGE 0x0001u
#define ATHENA_SEMANTIC_STREAM_VIEW_RANGE 0x0001u

typedef struct athena_semantic_chunk_t
{
    uint32_t offset;
    uint32_t size;
    uint16_t section_id;
    uint16_t first_record;
    uint16_t record_count;
    uint16_t flags;
} athena_semantic_chunk_t;

ATHENA_STATIC_ASSERT(sizeof(athena_semantic_chunk_t) == 16u,
    "athena_semantic_chunk_t must remain exactly 16 bytes");

typedef struct athena_chunk_file_header_t
{
    uint8_t magic[4];
    uint16_t format_version;
    uint16_t chunk_count;
    uint32_t payload_size;
    uint32_t reserved;
} athena_chunk_file_header_t;

ATHENA_STATIC_ASSERT(sizeof(athena_chunk_file_header_t) == 16u,
    "athena_chunk_file_header_t must remain exactly 16 bytes");

typedef struct athena_semantic_stream_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t slot_count;
    uint16_t max_requests;
    uint32_t slot_bytes;
    uint32_t scratch_bytes;
    uint8_t runtime_flags;
    uint8_t reserved[3];
    uint16_t read_ahead;
    uint16_t reserved16;
} athena_semantic_stream_config_t;

typedef struct athena_semantic_stream_t
{
    void* state;
    uint32_t state_bytes;
    uint16_t struct_size;
    uint16_t struct_version;
} athena_semantic_stream_t;

typedef struct athena_semantic_stream_view_t
{
    const uint8_t* data;
    uint32_t offset;
    uint32_t bytes;
    uint16_t section_id;
    uint16_t first_record;
    uint16_t record_count;
    uint16_t slot;
    uint16_t generation;
    uint16_t flags;
    uint16_t reserved;
} athena_semantic_stream_view_t;

typedef struct athena_semantic_stream_range_t
{
    uint32_t next_offset;
    uint32_t remaining_bytes;
    uint16_t section_id;
    uint16_t slot;
    uint16_t generation;
    uint16_t flags;
    uint8_t priority;
    uint8_t hints;
    uint16_t reserved;
} athena_semantic_stream_range_t;

typedef struct athena_semantic_stream_stats_t
{
    uint32_t completed;
    uint32_t cancelled;
    uint32_t failures;
    uint32_t evictions;
    uint32_t hits;
    uint32_t misses;
    uint16_t resident_chunks;
    uint16_t leased_chunks;
    uint16_t pending_requests;
    uint16_t free_slots;
} athena_semantic_stream_stats_t;

/* ======================== END SECTION 07C ================================= */

/* ========================================================================== */
/* SECTION 07D — OFFLINE LAYOUT TYPES                                         */
/*                                                                            */
/* Boxes are preorder and use float CSS pixels. Glyph records are positioned  */
/* UTF-8 codepoints, not serialized font pointers or platform-dependent data. */
/* ========================================================================== */

#define ATHENA_LAYOUT_IMAGE_VERSION 1u
#define ATHENA_LAYOUT_PROFILE_BASIC 1u

enum
{
    ATHENA_LAYOUT_DISPLAY_BLOCK = 0x0001,
    ATHENA_LAYOUT_DISPLAY_INLINE = 0x0002,
    ATHENA_LAYOUT_DISPLAY_MASK = 0x0003
};

/* Whitespace marks retained collapsed spacing. LINE_BREAK marks the first
 * glyph of a word moved to a new line; FALLBACK requests a later font backend. */
enum
{
    ATHENA_LAYOUT_GLYPH_WHITESPACE = 0x0001,
    ATHENA_LAYOUT_GLYPH_LINE_BREAK = 0x0002,
    ATHENA_LAYOUT_GLYPH_FALLBACK = 0x0004
};

/* text.node_index is an INPUT/SELECT element rather than a TEXT node.
 * text_id is the visible label/value string; valid for HTML 2.0, 3.2, and 4.01. */
enum
{
    ATHENA_LAYOUT_TEXT_CONTROL = 0x0001
};

typedef struct athena_layout_profile_t
{
    uint16_t struct_version;
    uint16_t profile;
    uint16_t viewport_width;
    uint16_t viewport_height;
    uint16_t font_size;
    uint16_t flags;
    uint32_t reserved;
} athena_layout_profile_t;

ATHENA_STATIC_ASSERT(sizeof(athena_layout_profile_t) == 16u,
    "athena_layout_profile_t must remain exactly 16 bytes");

typedef struct athena_layout_box_t
{
    float x;
    float y;
    float width;
    float height;
    float padding[4];
    float margin[4];
    uint32_t background;
    uint32_t color;
    uint16_t node_index;
    uint16_t parent;
    uint16_t subtree_end;
    uint16_t first_text;
    uint16_t text_count;
    uint16_t flags;
    uint16_t font_size;
    uint16_t reserved;
} athena_layout_box_t;

ATHENA_STATIC_ASSERT(sizeof(athena_layout_box_t) == 72u,
    "athena_layout_box_t must remain exactly 72 bytes");

typedef struct athena_layout_text_t
{
    float x;
    float y;
    uint32_t color;
    uint16_t node_index;
    uint16_t text_id;
    uint16_t first_glyph;
    uint16_t glyph_count;
    uint16_t font_size;
    uint16_t flags;
    uint16_t reserved;
} athena_layout_text_t;

ATHENA_STATIC_ASSERT(sizeof(athena_layout_text_t) == 28u,
    "athena_layout_text_t must remain exactly 28 bytes");

typedef struct athena_layout_glyph_t
{
    float x;
    float y;
    uint32_t codepoint;
    uint16_t text_index;
    uint16_t flags;
} athena_layout_glyph_t;

ATHENA_STATIC_ASSERT(sizeof(athena_layout_glyph_t) == 16u,
    "athena_layout_glyph_t must remain exactly 16 bytes");

typedef struct athena_layout_image_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t flags;
    uint16_t reserved;
    athena_layout_profile_t profile;
    athena_package_section_view_t boxes;
    athena_package_section_view_t texts;
    athena_package_section_view_t glyphs;
    const athena_package_t* package;
} athena_layout_image_t;

/* ======================== END SECTION 07D ================================= */

/* ========================================================================== */
/* SECTION 07E — DISPLAY LIST AND BATCHING TYPES                              */
/*                                                                            */
/* Commands preserve source paint order. Batches are maximal consecutive runs */
/* with equal pipeline, atlas, clip and blend keys; no host pointers are baked. */
/* ========================================================================== */

#define ATHENA_PAINT_FRAME_VERSION 1u

enum
{
    ATHENA_PAINT_RECT = 0,
    ATHENA_PAINT_TEXT = 1,
    ATHENA_PAINT_IMAGE = 2
};

enum
{
    ATHENA_PAINT_BLEND_ALPHA = 0x01
};

typedef struct athena_paint_command_t
{
    float x;
    float y;
    float width;
    float height;
    uint32_t color;
    uint16_t source_index;
    uint16_t box_index;
    uint16_t clip_index;
    uint8_t kind;
    uint8_t flags;
    uint32_t reserved;
} athena_paint_command_t;

ATHENA_STATIC_ASSERT(sizeof(athena_paint_command_t) == 32u,
    "athena_paint_command_t must remain exactly 32 bytes");

typedef struct athena_paint_batch_t
{
    uint16_t first_command;
    uint16_t command_count;
    uint16_t clip_index;
    uint16_t atlas_page;
    uint8_t pipeline;
    uint8_t blend;
    uint16_t reserved;
} athena_paint_batch_t;

ATHENA_STATIC_ASSERT(sizeof(athena_paint_batch_t) == 12u,
    "athena_paint_batch_t must remain exactly 12 bytes");

typedef struct athena_paint_clip_t
{
    float x;
    float y;
    float width;
    float height;
    uint16_t box_index;
    uint16_t parent;
    uint16_t depth;
    uint16_t reserved;
} athena_paint_clip_t;

ATHENA_STATIC_ASSERT(sizeof(athena_paint_clip_t) == 24u,
    "athena_paint_clip_t must remain exactly 24 bytes");

typedef struct athena_paint_frame_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t flags;
    uint16_t reserved;
    athena_layout_image_t layout;
    athena_package_section_view_t commands;
    athena_package_section_view_t batches;
    athena_package_section_view_t clips;
} athena_paint_frame_t;

/* ========================================================================== */
/* SECTION 07E1 — PER-SESSION DOCUMENT ZOOM                                   */
/*                                                                            */
/* Percent and enable state belong to the caller's session. Variant lookup    */
/* uses only versioned, sorted package records; no global cache or relayout.  */
/* ========================================================================== */

#define ATHENA_ZOOM_CONFIG_VERSION 1u
#define ATHENA_ZOOM_MIN_PERCENT 25u
#define ATHENA_ZOOM_MAX_PERCENT 500u
#define ATHENA_ZOOM_VARIANT_VERSION 1u
#define ATHENA_PAINT_FRAME_ZOOMED 0x0001u

typedef struct athena_zoom_config_t
{
    uint16_t struct_version;
    uint16_t percent;
    uint8_t enabled;
    uint8_t reserved[3];
} athena_zoom_config_t;

ATHENA_STATIC_ASSERT(sizeof(athena_zoom_config_t) == 8u,
    "athena_zoom_config_t must remain exactly 8 bytes");

typedef struct athena_zoom_variant_t
{
    uint16_t base_viewport_width;
    uint16_t base_viewport_height;
    uint16_t percent;
    uint16_t document_id;
    uint32_t directory_offset;
    uint32_t directory_size;
} athena_zoom_variant_t;

ATHENA_STATIC_ASSERT(sizeof(athena_zoom_variant_t) == 16u,
    "athena_zoom_variant_t must remain exactly 16 bytes");

/* ======================== END SECTION 07E1 ================================ */

/* ======================== END SECTION 07E ================================= */

/* ========================================================================== */
/* SECTION 07F — REFERENCE RENDERING TYPES                                    */
/*                                                                            */
/* Caller storage owns contexts and RGBA8 pixels. Native offscreen handles are */
/* borrowed until target_release; no native pointer enters the binary package. */
/* ========================================================================== */

#define ATHENA_RENDER_CONFIG_VERSION 1u
#define ATHENA_RENDER_TARGET_VERSION 1u

typedef uint8_t athena_render_backend_t;
enum
{
    ATHENA_RENDER_BACKEND_REFERENCE = 1,
    ATHENA_RENDER_BACKEND_D3D11 = 2
};

enum
{
    ATHENA_RENDER_RUNTIME_ALLOW_WARP = 0x01,
    ATHENA_RENDER_RUNTIME_DIRECT_TARGET = 0x02,
    ATHENA_RENDER_RUNTIME_FORCE_WARP = 0x04,
    ATHENA_RENDER_RUNTIME_ZOOM = 0x08,
    ATHENA_RENDER_RUNTIME_BMP = 0x10
};

enum
{
    ATHENA_RENDER_TARGET_NATIVE_BORROWED = 0x0001,
    ATHENA_RENDER_TARGET_INTERNAL_NATIVE = 0x0002,
    ATHENA_RENDER_TARGET_ZOOMED = 0x0004
};

typedef struct athena_render_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    athena_render_backend_t backend;
    uint8_t runtime_flags;
    uint16_t max_vertices;
    uint16_t reserved;
    uint32_t clear_color;
    uint32_t scratch_bytes;
    const void* native_device;
    const void* native_device_context;
} athena_render_config_t;

typedef struct athena_render_target_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t width;
    uint16_t height;
    uint32_t stride_bytes;
    uint8_t* pixels;
    uint32_t pixels_size;
    uint16_t flags;
    uint16_t reserved;
    void* native_texture;
    void* native_render_target_view;
    void* native_shader_resource_view;
} athena_render_target_t;

typedef struct athena_render_context_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint8_t backend;
    uint8_t flags;
    uint16_t reserved;
    void* state;
} athena_render_context_t;

typedef struct athena_render_stats_t
{
    uint16_t batch_count;
    uint16_t command_count;
    uint16_t draw_call_count;
    uint16_t reserved;
} athena_render_stats_t;

/* ======================== END SECTION 07F ================================= */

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

/* Initializes a caller-owned policy. Runtime streaming is opt-in per domain. */
athena_streaming_config_t athena_streaming_config_create(void) ATHENA_NOEXCEPT;
athena_status_t athena_streaming_policy_init(
    athena_streaming_policy_t* policy,
    const athena_streaming_config_t* config,
    athena_stream_domain_t domain) ATHENA_NOEXCEPT;
athena_status_t athena_streaming_policy_set_runtime(
    athena_streaming_policy_t* policy,
    uint8_t runtime_flags) ATHENA_NOEXCEPT;
athena_status_t athena_streaming_policy_frame(
    athena_streaming_policy_t* policy,
    uint32_t regular_bytes,
    uint32_t reserved_bytes) ATHENA_NOEXCEPT;
athena_status_t athena_streaming_policy_admit(
    athena_streaming_policy_t* policy,
    uint32_t bytes,
    uint8_t hints,
    athena_stream_decision_t* decision) ATHENA_NOEXCEPT;
athena_status_t athena_streaming_policy_snapshot(
    const athena_streaming_policy_t* policy,
    athena_streaming_stats_t* stats) ATHENA_NOEXCEPT;

/* Validates and views a directory placed at the start of the payload. */
athena_status_t athena_package_directory_validate(
    const athena_binary_header_t* header,
    const void* payload,
    uint32_t payload_size) ATHENA_NOEXCEPT;
uint8_t athena_package_section_find(
    const athena_binary_header_t* header,
    const void* payload,
    uint16_t section_id,
    athena_package_section_t* section) ATHENA_NOEXCEPT;
athena_status_t athena_package_section_view(
    const athena_binary_header_t* header,
    const void* payload,
    const athena_package_section_t* section,
    athena_package_section_view_t* view) ATHENA_NOEXCEPT;
athena_status_t athena_package_load(
    athena_package_reader_t* reader,
    athena_package_t* package) ATHENA_NOEXCEPT;

/** Finds a document by stable 16-bit ID using binary lookup in the canonical
 * document section. package and all returned views remain caller-owned.
 * Returns zero for an absent/malformed section or unknown ID. Since 0.0.1. */
uint8_t athena_package_document_find(
    const athena_package_t* package,
    uint16_t document_id,
    athena_document_record_t* document) ATHENA_NOEXCEPT;

/** Returns a direct subview of one document's source mapping range. document
 * must exactly match a record in package. No allocation or pointer fixup occurs.
 * INVALID_ARGUMENT indicates stale, forged, or out-of-range metadata. */
athena_status_t athena_package_document_sources(
    const athena_package_t* package,
    const athena_document_record_t* document,
    athena_package_section_view_t* sources) ATHENA_NOEXCEPT;

/** Finds a navigation reference by source/target document IDs using binary
 * lookup. The returned source_index identifies the source document's HTML
 * source in the global source manifest. */
uint8_t athena_package_document_navigate(
    const athena_package_t* package,
    uint16_t source_document_id,
    uint16_t target_document_id,
    athena_document_reference_t* reference) ATHENA_NOEXCEPT;

/** Finds a resource by stable 16-bit index using binary lookup. The record is
 * copied to caller storage and contains offsets only. Since 0.0.1. */
uint8_t athena_resource_find(
    const athena_package_t* package,
    uint16_t resource_index,
    athena_resource_record_t* resource) ATHENA_NOEXCEPT;

/** Finds the lowest resource index for a 32-bit FNV-1a content ID. Content IDs
 * are deterministic change identifiers and may collide; no allocation occurs. */
uint8_t athena_resource_find_content(
    const athena_package_t* package,
    uint32_t content_id,
    athena_resource_record_t* resource) ATHENA_NOEXCEPT;

/** Returns the direct dependency range for a matching resource record. */
athena_status_t athena_resource_dependencies(
    const athena_package_t* package,
    const athena_resource_record_t* resource,
    athena_package_section_view_t* dependencies) ATHENA_NOEXCEPT;

/** Returns direct embedded bytes without I/O. External and metadata resources
 * return UNSUPPORTED_FEATURE. Ranges and record identity are validated. */
athena_status_t athena_resource_data(
    const athena_package_t* package,
    const athena_resource_record_t* resource,
    athena_resource_data_view_t* view) ATHENA_NOEXCEPT;

/** Reads an exact external-baked/external-runtime byte range through callback.
 * The callback runs on the caller's I/O thread, never internally on a render
 * thread. Short reads return IO_ERROR; zero-length reads make no callback. */
athena_status_t athena_resource_read(
    const athena_package_t* package,
    const athena_resource_record_t* resource,
    uint32_t offset,
    void* destination,
    uint32_t bytes,
    athena_resource_read_callback_t callback,
    void* user_data) ATHENA_NOEXCEPT;

/** Creates a source compilation configuration with semantic/layout/paint enabled.
 * memory and optional allocation callbacks are caller-owned and must outlive the
 * session. The compiler copies source bytes and needs no file input. */
athena_source_compile_config_t athena_source_compile_config_create(void) ATHENA_NOEXCEPT;

/** Initializes a bounded source session in caller-provided memory. Unsupported
 * profiles/features return NOT_COMPILED. Invalid descriptors return INVALID_ARGUMENT. */
athena_status_t athena_source_compile_init(athena_source_session_t* session,
    const athena_source_compile_config_t* config) ATHENA_NOEXCEPT;

/** Starts an explicit document and returns its stable pre-canonical 16-bit ID. */
athena_status_t athena_source_compile_add_document(athena_source_session_t* session,
    const athena_source_document_t* document, uint16_t* document_id) ATHENA_NOEXCEPT;

/** Selects the default document by logical name. */
athena_status_t athena_source_compile_set_default(athena_source_session_t* session,
    athena_text_view_t name) ATHENA_NOEXCEPT;

/** Copies and attaches HTML/CSS/resource bytes to the current or implicit document. */
athena_status_t athena_source_compile_add_source(athena_source_session_t* session,
    const athena_source_input_t* input, uint16_t* source_index) ATHENA_NOEXCEPT;

/** Adds a directed navigation reference to a document by logical name. */
athena_status_t athena_source_compile_add_reference(athena_source_session_t* session,
    const athena_source_reference_t* reference) ATHENA_NOEXCEPT;

/** Adds a source-to-target resource dependency with USES/PREFETCH bit flags. */
athena_status_t athena_source_compile_add_dependency(athena_source_session_t* session,
    const athena_source_dependency_t* dependency) ATHENA_NOEXCEPT;

/** Measures, compiles, and writes deterministic package and optional resource bytes.
 * Output buffers and alignment are supplied by the caller. */
athena_status_t athena_source_compile_finish(athena_source_session_t* session,
    athena_source_output_t* output) ATHENA_NOEXCEPT;

/** Stops the current compilation before finish; subsequent finish returns CANCELLED. */
athena_status_t athena_source_compile_cancel(athena_source_session_t* session)
    ATHENA_NOEXCEPT;

/** Releases compiler-owned state. Source and caller memory remain caller-owned. */
void athena_source_compile_release(athena_source_session_t* session) ATHENA_NOEXCEPT;

/** Creates a versioned bake configuration. The caller enables writing with
 * ATHENA_BAKE_RUNTIME_WRITE. No memory is allocated. Available since 0.0.1. */
athena_bake_config_t athena_bake_config_create(void) ATHENA_NOEXCEPT;

/** Computes a canonical package layout. inputs must be sorted by unique section
 * ID and remain caller-owned. plan receives the fixed header and exact output
 * size. Returns INVALID_ARGUMENT, UNSUPPORTED_FORMAT, OUT_OF_MEMORY or
 * NOT_COMPILED on failure. Thread-safe when inputs do not alias mutable state. */
athena_status_t athena_bake_measure(
    const athena_bake_config_t* config,
    const athena_bake_section_input_t* inputs,
    uint16_t section_count,
    athena_bake_plan_t* plan) ATHENA_NOEXCEPT;

/** Writes header and payload into caller-owned aligned output memory. output
 * must have plan.output_size bytes and plan.header.payload_alignment alignment.
 * No allocations, recursion or serialized pointers are used. */
athena_status_t athena_bake_write(
    const athena_bake_plan_t* plan,
    const athena_bake_section_input_t* inputs,
    void* output,
    uint32_t output_size) ATHENA_NOEXCEPT;

/** Returns the deterministic 32-bit FNV-1a content ID, or zero when the baker
 * feature is not compiled. data may be null only when size is zero. */
uint32_t athena_bake_content_id(const void* data, uint32_t size) ATHENA_NOEXCEPT;

/** Opens validated direct views of a baked semantic image. No allocation,
 * parsing, pointer fixup or DOM construction occurs. package must outlive image.
 * Requires ATHENA_SEMANTIC_ENABLED and ATHENA_PACKAGE_LOADER_ENABLED. */
athena_status_t athena_semantic_open(const athena_package_t* package,
    athena_semantic_image_t* image) ATHENA_NOEXCEPT;

/** Returns a borrowed UTF-8 string by 16-bit interned ID. */
uint8_t athena_semantic_string(const athena_semantic_image_t* image,
    uint16_t string_id, athena_text_view_t* text) ATHENA_NOEXCEPT;

/** Finds an exact byte string using binary lookup in the interned table. */
uint8_t athena_semantic_string_find(const athena_semantic_image_t* image,
    athena_text_view_t text, uint16_t* string_id) ATHENA_NOEXCEPT;

/** Copies a node after validating its index. Returned links remain 16-bit. */
uint8_t athena_dom_node(const athena_semantic_image_t* image,
    uint16_t node_index, athena_dom_node_t* node) ATHENA_NOEXCEPT;

/** Finds a document root by stable document ID using binary lookup. */
uint8_t athena_dom_document_root(const athena_semantic_image_t* image,
    uint16_t document_id, uint16_t* root_index) ATHENA_NOEXCEPT;

/** Returns a direct preorder subview; subtree_end is exclusive. */
athena_status_t athena_dom_subtree(const athena_semantic_image_t* image,
    uint16_t root_index, athena_package_section_view_t* nodes) ATHENA_NOEXCEPT;

/** Finds an attribute by node index and ASCII-insensitive HTML name. */
uint8_t athena_dom_attribute_find(const athena_semantic_image_t* image,
    uint16_t node_index, athena_text_view_t name,
    athena_dom_attribute_t* attribute) ATHENA_NOEXCEPT;

/** Returns the element language as a borrowed string. XHTML gives xml:lang
 * precedence over lang; other profiles use lang. An absent language returns an
 * empty view. XHTML images require ATHENA_XHTML_ENABLED. */
athena_status_t athena_dom_language(const athena_semantic_image_t* image,
    uint16_t node_index, athena_text_view_t* language) ATHENA_NOEXCEPT;

/** Finds the first element with an exact ID value using binary lookup. */
uint8_t athena_dom_find_id(const athena_semantic_image_t* image,
    athena_text_view_t id, athena_dom_node_t* node) ATHENA_NOEXCEPT;

/** Copies a CSS rule after validating its 16-bit rule index. */
uint8_t athena_css_rule(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_css_rule_t* rule) ATHENA_NOEXCEPT;

/** Returns the rule's direct selector-part range by 16-bit rule index. */
athena_status_t athena_css_selector_parts(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_package_section_view_t* parts)
    ATHENA_NOEXCEPT;

/** Returns the rule's direct declaration range in source order. */
athena_status_t athena_css_declarations(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_package_section_view_t* declarations)
    ATHENA_NOEXCEPT;

/** Finds all matching tag/ID/class lookup entries. Tag names use ASCII folding;
 * IDs and classes are case-sensitive. Returned records refer to rules/parts. */
athena_status_t athena_css_lookup(const athena_semantic_image_t* image,
    athena_text_view_t name, uint16_t kind,
    athena_package_section_view_t* matches) ATHENA_NOEXCEPT;

/** Encodes the initial RFC 1866 form data set in document order. GET appends
 * the encoded data to ACTION, BASE, or the document's logical path. POST returns
 * the same data as the body. Submit/reset controls and unchecked choices are
 * omitted. Output views borrow output; semantic strings are never mutated.
 * Requires ATHENA_HTML20_ENABLED, ATHENA_HTML32_ENABLED, ATHENA_HTML401_ENABLED,
 * or ATHENA_XHTML_ENABLED. XHTML 1.0/1.1 use the same initial FORM state.
 * A matching HTML 2.0, 3.2, 4.01, XHTML 1.0, or XHTML 1.1 image is required. */
athena_status_t athena_html20_form_encode(const athena_semantic_image_t* image,
    uint16_t form_node, athena_html20_form_method_t method,
    char* output, uint32_t output_size,
    athena_html20_form_request_t* request) ATHENA_NOEXCEPT;

typedef athena_html20_form_method_t athena_html50_form_method_t;
typedef athena_html20_form_request_t athena_html50_form_request_t;

/** Encodes the initial HTML 5.0 form data set without a submitter. The image,
 * configuration, form index and caller output remain owned by the caller.
 * Tree-order form ownership, disabled fieldsets, initial choices, selected
 * options, empty file state, direction entries, CRLF and urlencoding are
 * handled without allocation. Text/search/tel/url/email/password, hidden,
 * checkbox/radio, file, select and textarea states are supported. Date/time,
 * number, range and color values use bounded grammar and exact scaled decimal
 * arithmetic; excessive intermediate values return UNSUPPORTED_FEATURE.
 * A null submitter means buttons and image coordinates are omitted. Datalist
 * descendants follow the pinned W3C HTML 5.0 exclusion. No network, scripting,
 * constraint validation, DOM mutation or source parsing is performed. Output
 * views borrow output and remain valid only while that storage is alive. */
athena_status_t athena_html50_form_encode(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_node,
    athena_html50_form_method_t method, char* output, uint32_t output_size,
    athena_html50_form_request_t* request) ATHENA_NOEXCEPT;

typedef uint8_t athena_html50_control_kind_t;
enum
{
    ATHENA_HTML50_CONTROL_TEXT = 1,
    ATHENA_HTML50_CONTROL_SEARCH,
    ATHENA_HTML50_CONTROL_TEL,
    ATHENA_HTML50_CONTROL_URL,
    ATHENA_HTML50_CONTROL_EMAIL,
    ATHENA_HTML50_CONTROL_PASSWORD,
    ATHENA_HTML50_CONTROL_HIDDEN,
    ATHENA_HTML50_CONTROL_DATETIME,
    ATHENA_HTML50_CONTROL_DATE,
    ATHENA_HTML50_CONTROL_MONTH,
    ATHENA_HTML50_CONTROL_WEEK,
    ATHENA_HTML50_CONTROL_TIME,
    ATHENA_HTML50_CONTROL_DATETIME_LOCAL,
    ATHENA_HTML50_CONTROL_NUMBER,
    ATHENA_HTML50_CONTROL_RANGE,
    ATHENA_HTML50_CONTROL_COLOR,
    ATHENA_HTML50_CONTROL_CHECKBOX,
    ATHENA_HTML50_CONTROL_RADIO,
    ATHENA_HTML50_CONTROL_FILE,
    ATHENA_HTML50_CONTROL_SUBMIT,
    ATHENA_HTML50_CONTROL_IMAGE,
    ATHENA_HTML50_CONTROL_RESET,
    ATHENA_HTML50_CONTROL_BUTTON,
    ATHENA_HTML50_CONTROL_SELECT_ONE,
    ATHENA_HTML50_CONTROL_SELECT_MULTIPLE,
    ATHENA_HTML50_CONTROL_TEXTAREA,
    ATHENA_HTML50_CONTROL_BUTTON_ELEMENT,
    ATHENA_HTML50_CONTROL_KEYGEN,
    ATHENA_HTML50_CONTROL_OUTPUT,
    ATHENA_HTML50_CONTROL_OBJECT,
    ATHENA_HTML50_CONTROL_FIELDSET
};

enum
{
    ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING = 0x0001,
    ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH = 0x0002,
    ATHENA_HTML50_FORM_VALIDITY_PATTERN_MISMATCH = 0x0004,
    ATHENA_HTML50_FORM_VALIDITY_TOO_LONG = 0x0008,
    ATHENA_HTML50_FORM_VALIDITY_TOO_SHORT = 0x0010,
    ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW = 0x0020,
    ATHENA_HTML50_FORM_VALIDITY_RANGE_OVERFLOW = 0x0040,
    ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH = 0x0080,
    ATHENA_HTML50_FORM_VALIDITY_BAD_INPUT = 0x0100,
    ATHENA_HTML50_FORM_VALIDITY_CUSTOM_ERROR = 0x0200
};

enum
{
    ATHENA_HTML50_FORM_CONTROL_CANDIDATE = 0x0001,
    ATHENA_HTML50_FORM_CONTROL_BARRED = 0x0002,
    ATHENA_HTML50_FORM_CONTROL_DISABLED = 0x0004,
    ATHENA_HTML50_FORM_CONTROL_READONLY = 0x0008,
    ATHENA_HTML50_FORM_CONTROL_REQUIRED = 0x0010,
    ATHENA_HTML50_FORM_CONTROL_CHECKED = 0x0020,
    ATHENA_HTML50_FORM_CONTROL_MULTIPLE = 0x0040
};

typedef struct athena_html50_form_validity_t
{
    uint16_t validity;
    uint16_t flags;
    uint16_t form_node;
    uint8_t control_kind;
    uint8_t reserved;
} athena_html50_form_validity_t;

ATHENA_STATIC_ASSERT(sizeof(athena_html50_form_validity_t) == 8u,
    "athena_html50_form_validity_t must remain exactly 8 bytes");

/** Computes the initial control state without allocation or DOM mutation.
 * Barred controls expose BARRED; datalist descendants can still report
 * valueMissing while remaining ineligible for form-level invalid iteration.
 * Initial dirty-value, custom-error and bad-input flags are clear. Pattern uses a bounded
 * Thompson NFA for literals, classes, groups, alternation and quantifiers; unsupported
 * JavaScript constructs return UNSUPPORTED_FEATURE. Legacy datetime and HTML5.1
 * month/week/datetime-local types use the HTML 5.0 unknown-type text fallback. */
athena_status_t athena_html50_form_control_state(
    const athena_semantic_image_t* image, const athena_config_t* config,
    uint16_t control_node, athena_html50_form_validity_t* state) ATHENA_NOEXCEPT;

/** Statically validates a form in tree order. invalid_nodes is optional when
 * capacity is zero, enabling a size query. invalid_count receives the total
 * required entries and valid is nonzero only when no candidate is invalid.
 * OUT_OF_MEMORY reports insufficient caller capacity after validation. No
 * invalid events, focus changes, submission, allocation, or scripting occur. */
athena_status_t athena_html50_form_validate(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_node, uint16_t* invalid_nodes,
    uint16_t capacity, uint16_t* invalid_count, uint8_t* valid) ATHENA_NOEXCEPT;

/** Creates bounded CPU semantic-stream defaults. Runtime CPU is independent
 * from compile-time semantic streaming support. */
athena_semantic_stream_config_t athena_semantic_stream_config_create(void)
    ATHENA_NOEXCEPT;

/** Computes exact caller-memory layout, including CPU payload/scratch storage. */
athena_status_t athena_semantic_stream_layout(
    const athena_semantic_stream_config_t* config,
    uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT;

/** Validates an external semantic directory and an ATCH header without reading
 * the sidecar payload. file_header points to its first 16 bytes; file_size is
 * the actual sidecar size. I/O callbacks run only from explicit pump_io calls. */
athena_status_t athena_semantic_stream_open(const athena_package_t* package,
    const athena_chunk_file_header_t* file_header, uint32_t file_size,
    void* memory, uint32_t memory_bytes,
    const athena_semantic_stream_config_t* config,
    athena_cpu_stream_read_callback_t read_callback, void* user_data,
    athena_semantic_stream_t* stream) ATHENA_NOEXCEPT;

athena_status_t athena_semantic_stream_set_enabled(
    athena_semantic_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT;

/** Releases CPU/session state after I/O and all views have completed. */
void athena_semantic_stream_release(athena_semantic_stream_t* stream)
    ATHENA_NOEXCEPT;

/** Acquires a full semantic-record chunk. PENDING means I/O was queued; BUSY
 * means all slots are pending or leased. Views require release_view. */
athena_status_t athena_semantic_stream_acquire(
    athena_semantic_stream_t* stream, uint16_t section_id,
    uint16_t record_index, uint8_t priority,
    athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT;

/** Queues a chunk for bounded read-ahead without constructing semantic nodes. */
athena_status_t athena_semantic_stream_prefetch(
    athena_semantic_stream_t* stream, uint16_t chunk_id, uint8_t priority,
    uint8_t hints) ATHENA_NOEXCEPT;

/** Performs I/O only on the caller's selected thread and publishes ready slots. */
athena_status_t athena_semantic_stream_pump_io(
    athena_semantic_stream_t* stream, uint16_t max_requests,
    uint16_t* completed) ATHENA_NOEXCEPT;

athena_status_t athena_semantic_stream_release_view(
    athena_semantic_stream_t* stream,
    const athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT;

/** Cancels pending I/O or invalidates an unleased resident chunk. In-flight
 * memory is not recycled until the callback exits. */
athena_status_t athena_semantic_stream_cancel(
    athena_semantic_stream_t* stream, uint16_t chunk_id) ATHENA_NOEXCEPT;

/** Starts a sequential byte range across any number of chunks. One range per
 * session is active at a time; its view must be released before the next step. */
athena_status_t athena_semantic_stream_range_start(
    athena_semantic_stream_t* stream, uint16_t section_id, uint32_t offset,
    uint32_t total_bytes, uint8_t priority, uint8_t hints,
    athena_semantic_stream_range_t* range) ATHENA_NOEXCEPT;

athena_status_t athena_semantic_stream_range_next(
    athena_semantic_stream_t* stream, athena_semantic_stream_range_t* range,
    athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT;

athena_status_t athena_semantic_stream_range_cancel(
    athena_semantic_stream_t* stream, athena_semantic_stream_range_t* range)
    ATHENA_NOEXCEPT;

athena_status_t athena_semantic_stream_get_stats(
    const athena_semantic_stream_t* stream,
    athena_semantic_stream_stats_t* stats) ATHENA_NOEXCEPT;

/** Opens a validated precomputed layout image without allocating, parsing,
 * laying out or shaping. expected may be null to use the baked environment;
 * a non-null environment must match exactly or PROFILE_MISMATCH is returned.
 * image and its views borrow package storage and must not outlive it.
 * Requires layout, semantic and package-loader compile-time features; otherwise
 * returns NOT_COMPILED. Added with basic layout image version 1. */
athena_status_t athena_layout_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_layout_image_t* image)
    ATHENA_NOEXCEPT;

/** Copies a preorder layout box after validating its 16-bit index. */
uint8_t athena_layout_box(const athena_layout_image_t* image,
    uint16_t box_index, athena_layout_box_t* box) ATHENA_NOEXCEPT;

/** Copies a text run and its source string/glyph range metadata. */
uint8_t athena_layout_text(const athena_layout_image_t* image,
    uint16_t text_index, athena_layout_text_t* text) ATHENA_NOEXCEPT;

/** Returns the direct glyph range for a text run owned by this image. */
athena_status_t athena_layout_glyphs(const athena_layout_image_t* image,
    uint16_t text_index, athena_package_section_view_t* glyphs)
    ATHENA_NOEXCEPT;

/** Opens a validated precomputed display list and its batches. The optional
 * environment is matched through the layout image. The frame borrows package
 * storage and performs no painting, batching, allocation or recursive walk.
 * Missing compile-time support returns NOT_COMPILED. */
athena_status_t athena_paint_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_paint_frame_t* frame)
    ATHENA_NOEXCEPT;

/** Creates independent per-session zoom state: 100 percent and enabled.
 * Requires ATHENA_ZOOM_ENABLED for mutations and zoomed frame lookup. */
athena_zoom_config_t athena_zoom_create(void) ATHENA_NOEXCEPT;

/** Enables or disables application of the stored percent for this session only. */
athena_status_t athena_zoom_set_enabled(athena_zoom_config_t* zoom,
    uint8_t enabled) ATHENA_NOEXCEPT;

/** Stores a percent in 25..500. A disabled session still renders at 100. */
athena_status_t athena_zoom_set_percent(athena_zoom_config_t* zoom,
    uint16_t percent) ATHENA_NOEXCEPT;

/** Moves by one measured Chromium ladder step. direction is -1, 0 or +1;
 * endpoints saturate. Returns the selected percent, or zero for invalid input. */
uint16_t athena_zoom_step(athena_zoom_config_t* zoom, int8_t direction)
    ATHENA_NOEXCEPT;

/** Restores 100 percent without changing the independent enabled switch. */
athena_status_t athena_zoom_reset(athena_zoom_config_t* zoom) ATHENA_NOEXCEPT;

/** Computes the effective CSS viewport for the selected zoom. Ladder ratios
 * use measured thirds; other percents use integer floor division. */
athena_status_t athena_zoom_effective_viewport(const athena_zoom_config_t* zoom,
    uint16_t base_width, uint16_t base_height, uint16_t* width, uint16_t* height)
    ATHENA_NOEXCEPT;

/** Selects a precomputed variant by binary lookup. 100 percent uses the
 * original sections; no runtime layout, allocations or bitmap stretching is
 * performed. Missing percent/profile variants return PROFILE_MISMATCH. */
athena_status_t athena_paint_open_zoom(const athena_package_t* package,
    const athena_layout_profile_t* expected, const athena_zoom_config_t* zoom,
    athena_paint_frame_t* frame) ATHENA_NOEXCEPT;

/** Copies one paint command after validating its 16-bit index. */
uint8_t athena_paint_command(const athena_paint_frame_t* frame,
    uint16_t command_index, athena_paint_command_t* command) ATHENA_NOEXCEPT;

/** Copies one batch and its pipeline/atlas/clip/blend key. */
uint8_t athena_paint_batch(const athena_paint_frame_t* frame,
    uint16_t batch_index, athena_paint_batch_t* batch) ATHENA_NOEXCEPT;

/** Returns the maximal consecutive command range owned by one batch. */
athena_status_t athena_paint_commands(const athena_paint_frame_t* frame,
    uint16_t batch_index, athena_package_section_view_t* commands)
    ATHENA_NOEXCEPT;

/** Returns glyphs for a text command; other command kinds return
 * UNSUPPORTED_FEATURE. The direct view shares the package lifetime. */
athena_status_t athena_paint_glyphs(const athena_paint_frame_t* frame,
    uint16_t command_index, athena_package_section_view_t* glyphs)
    ATHENA_NOEXCEPT;

/** Copies one intersected clip record after validating its 16-bit index. */
uint8_t athena_paint_clip(const athena_paint_frame_t* frame,
    uint16_t clip_index, athena_paint_clip_t* clip) ATHENA_NOEXCEPT;

/** Creates an independent render configuration. The reference backend is the
 * default; ALLOW_WARP affects only D3D11 fallback selection. */
athena_render_config_t athena_render_config_create(void) ATHENA_NOEXCEPT;

/** Computes caller storage for a backend context. D3D11 includes its bounded
 * vertex scratch. No allocation is performed. */
athena_status_t athena_render_context_layout(const athena_render_config_t* config,
    uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT;

/** Initializes a context in aligned caller storage. Native D3D11 device/context
 * pointers are optional and borrowed with reference-counted lifetime. */
athena_status_t athena_render_init(athena_render_context_t* context,
    void* storage, uint32_t storage_size, const athena_render_config_t* config)
    ATHENA_NOEXCEPT;

/** Initializes an RGBA8 offscreen target. A zero stride selects width * 4.
 * pixels may be null when only native GPU output is required. */
athena_status_t athena_render_target_init(athena_render_target_t* target,
    uint16_t width, uint16_t height, uint8_t* pixels, uint32_t pixels_size,
    uint32_t stride_bytes) ATHENA_NOEXCEPT;

/** Executes precomputed batches into an offscreen target. A zoomed frame uses
 * its variant base dimensions and requires ATHENA_RENDER_TARGET_ZOOMED plus the
 * independent runtime zoom flag. The frame and target stay borrowed until
 * target_release. stats may be null. */
athena_status_t athena_render_draw(athena_render_context_t* context,
    const athena_paint_frame_t* frame, athena_render_target_t* target,
    athena_render_stats_t* stats) ATHENA_NOEXCEPT;

/** Reads the offscreen texture into caller pixels. The reference backend already
 * writes pixels during draw and therefore performs no copy. */
athena_status_t athena_render_readback(athena_render_context_t* context,
    athena_render_target_t* target) ATHENA_NOEXCEPT;

/** Releases native offscreen handles and detaches the target from its context. */
athena_status_t athena_render_target_release(athena_render_context_t* context,
    athena_render_target_t* target) ATHENA_NOEXCEPT;

/** Releases a context after all targets have been released. */
athena_status_t athena_render_release(athena_render_context_t* context)
    ATHENA_NOEXCEPT;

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
        virtual bool has_bounded_storage() const ATHENA_NOEXCEPT;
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
        bool has_bounded_storage() const ATHENA_NOEXCEPT override;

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
        athena_status_t enable_bounded_growth(uint8_t enabled) ATHENA_NOEXCEPT;
        uint8_t growth_enabled() const ATHENA_NOEXCEPT;
        uint16_t chunk_count() const ATHENA_NOEXCEPT;
        void reset() ATHENA_NOEXCEPT;
        const allocation_stats& stats() const ATHENA_NOEXCEPT;
        bool has_bounded_storage() const ATHENA_NOEXCEPT override;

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
        bool has_bounded_storage() const ATHENA_NOEXCEPT override;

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
        case ATHENA_STATUS_PENDING:
            return "pending";
        case ATHENA_STATUS_BUSY:
            return "busy";
        case ATHENA_STATUS_CANCELLED:
            return "cancelled";
        case ATHENA_STATUS_END_OF_STREAM:
            return "end of stream";
        default:
            return "unknown status";
    }
}

athena_feature_set_t athena_get_compiled_features(void) ATHENA_NOEXCEPT
{
    athena_feature_set_t set = {{0u, 0u, 0u, 0u}};
#if ATHENA_REALLOCATION_ENABLED
    set.words[ATHENA_FEATURE_REALLOCATION / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
            (ATHENA_FEATURE_REALLOCATION % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_CPU_STREAMING_ENABLED
    set.words[ATHENA_FEATURE_CPU_STREAMING / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_CPU_STREAMING % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_GPU_STREAMING_ENABLED
    set.words[ATHENA_FEATURE_GPU_STREAMING / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_GPU_STREAMING % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_STREAMING_POLICY_ENABLED
    set.words[ATHENA_FEATURE_STREAMING_POLICY / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_STREAMING_POLICY % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_PACKAGE_LOADER / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_PACKAGE_LOADER % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_BAKER_ENABLED
    set.words[ATHENA_FEATURE_BAKER / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_BAKER % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_SEMANTIC % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_SEMANTIC_STREAM_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_CPU_STREAMING_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_SEMANTIC_STREAM / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_SEMANTIC_STREAM % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_LAYOUT % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_PAINT % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_ZOOM_ENABLED && ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_ZOOM / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_ZOOM % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_BMP_ENABLED && (ATHENA_BACKEND_REFERENCE_ENABLED || \
    ATHENA_BACKEND_D3D11_ENABLED) && ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_BMP / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_BMP % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_HTML10_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_HTML_1_0 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_HTML_1_0 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_HTML20_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_HTML_2_0 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_2_0 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_HTML32_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_HTML_3_2 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_3_2 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_HTML401_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_HTML_4_01 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_4_01 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_XHTML_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_XHTML / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_XHTML % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_HTML50_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_STRING_ENABLED
    set.words[ATHENA_FEATURE_STRING / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_STRING % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_JSON_ENABLED
    set.words[ATHENA_FEATURE_JSON / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_JSON % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_JSON_ENABLED && ATHENA_JSON_PRECISE_ENABLED
    set.words[ATHENA_FEATURE_JSON_PRECISE / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_JSON_PRECISE % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_JSON_EXTERNAL_BOOST_ENABLED && defined(BOOST_JSON_STREAM_PARSER_HPP)
    set.words[ATHENA_FEATURE_JSON_EXTERNAL_BOOST / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_JSON_EXTERNAL_BOOST % ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_SOURCE_COMPILE_ENABLED && ATHENA_BAKER_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_PAINT_ENABLED
    set.words[ATHENA_FEATURE_SOURCE_COMPILER / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SOURCE_COMPILER %
            ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    set.words[ATHENA_FEATURE_REFERENCE_RENDERER / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_REFERENCE_RENDERER %
            ATHENA_FEATURE_BITS_PER_WORD));
#endif
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    set.words[ATHENA_FEATURE_BACKEND_D3D11 / ATHENA_FEATURE_BITS_PER_WORD] |=
        (uint16_t)((uint16_t)1u <<
                   (ATHENA_FEATURE_BACKEND_D3D11 % ATHENA_FEATURE_BITS_PER_WORD));
#endif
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
    const athena_feature_set_t compiled = athena_get_compiled_features();
    uint16_t index;

    config.struct_size = (uint16_t)sizeof(athena_config_t);
    config.struct_version = (uint16_t)ATHENA_CONFIG_VERSION;
    for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
    {
        config.enabled_features[index] = compiled.words[index];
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
        (header->format_minor > ATHENA_BINARY_FORMAT_MINOR) ||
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
        (header->reserved[1] != 0u))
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

#ifdef ATHENA_IMPLEMENTATION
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

    bool memory_resource::has_bounded_storage() const ATHENA_NOEXCEPT
    {
        return false;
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

    bool fixed_buffer_resource::has_bounded_storage() const ATHENA_NOEXCEPT
    {
        return true;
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

    bool monotonic_buffer_resource::has_bounded_storage() const ATHENA_NOEXCEPT
    {
        return upstream_ == 0;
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

    bool pool_resource::has_bounded_storage() const ATHENA_NOEXCEPT
    {
        return true;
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
    struct vector_counters
    {
        uint32_t reallocations;
        uint32_t invalidations;
        uint16_t peak_size;
        uint8_t enabled;
    };

    struct vector_handle
    {
        uint16_t index;
        uint16_t generation;
    };

    namespace detail
    {
        template <size_t Size, uint16_t Alignment>
        struct inplace_storage_base;

        template <size_t Size>
        struct ATHENA_ALIGNAS(1) inplace_storage_base<Size, 1u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(2) inplace_storage_base<Size, 2u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(4) inplace_storage_base<Size, 4u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(8) inplace_storage_base<Size, 8u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(16) inplace_storage_base<Size, 16u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(32) inplace_storage_base<Size, 32u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(64) inplace_storage_base<Size, 64u>
        {
            uint8_t data[Size];
        };
        template <size_t Size>
        struct ATHENA_ALIGNAS(128) inplace_storage_base<Size, 128u>
        {
            uint8_t data[Size];
        };

        template <typename T, size_t Size,
            uint16_t Alignment = (uint16_t)ATHENA_ALIGNOF(T)>
        struct inplace_storage : inplace_storage_base<Size, Alignment>
        {
        };

        template <typename T>
        struct vector_operations
        {
            static void move_construct_impl(
                T* destination, T* source, uint16_t count, std::true_type)
            {
                memcpy((void*)destination, (const void*)source, (size_t)count * sizeof(T));
            }

            static void move_construct_impl(
                T* destination, T* source, uint16_t count, std::false_type)
            {
                for (uint16_t index = 0u; index < count; ++index)
                {
                    new (destination + index) T(std::move(source[index]));
                }
            }

            static void move_construct(
                T* destination, T* source, uint16_t count)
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
        athena_status_t enable_bounded_growth(uint8_t enabled) ATHENA_NOEXCEPT;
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

        athena_status_t enable_counters(uint8_t enabled) ATHENA_NOEXCEPT;
        uint8_t counters_enabled() const ATHENA_NOEXCEPT;
        vector_counters counters() const ATHENA_NOEXCEPT;
        void reset_counters() ATHENA_NOEXCEPT;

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
        void initialize_counters() ATHENA_NOEXCEPT;
        void copy_counters_from(const vector& other) ATHENA_NOEXCEPT;
        void swap_counters(vector& other) ATHENA_NOEXCEPT;
        void record_invalidations(uint16_t count) ATHENA_NOEXCEPT;
        void record_size() ATHENA_NOEXCEPT;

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
#if ATHENA_CONTAINER_COUNTERS_ENABLED
        uint32_t invalidations_;
        uint16_t peak_size_;
        uint8_t counters_enabled_;
#endif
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
        initialize_counters();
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
        initialize_counters();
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
        initialize_counters();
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
        copy_counters_from(other);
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
        other.initialize_counters();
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
			copy_counters_from(other);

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
			other.initialize_counters();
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
    athena_status_t vector<T>::enable_bounded_growth(uint8_t enabled) ATHENA_NOEXCEPT
    {
#if ATHENA_REALLOCATION_ENABLED
        return enable_growth(enabled);
#else
        growth_enabled_ = (enabled != 0u && resource_ != 0 &&
            resource_->has_bounded_storage()) ? 1u : 0u;
        return (enabled == 0u || growth_enabled_ != 0u)
                   ? (athena_status_t)ATHENA_STATUS_SUCCESS
                   : (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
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
            record_invalidations((uint16_t)(size_ - new_size));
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
        record_size();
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
        record_size();
    }

    template <typename T>
    void vector<T>::pop_back() ATHENA_NOEXCEPT
    {
        if (size_ == 0u)
        {
            return;
        }
        record_invalidations(1u);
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
        record_invalidations(size_);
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
        initialize_counters();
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
		swap_counters(other);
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
	athena_status_t vector<T>::enable_counters(uint8_t enabled) ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		counters_enabled_ = enabled != 0u ? 1u : 0u;
		record_size();
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
		(void)enabled;
		return enabled != 0u ? (athena_status_t)ATHENA_STATUS_NOT_COMPILED
							 : (athena_status_t)ATHENA_STATUS_SUCCESS;
	#endif
	}

	template <typename T>
	uint8_t vector<T>::counters_enabled() const ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		return counters_enabled_;
	#else
		return 0u;
	#endif
	}

	template <typename T>
	vector_counters vector<T>::counters() const ATHENA_NOEXCEPT
	{
		vector_counters result;
		result.reallocations = reallocations_;
		result.invalidations = 0u;
		result.peak_size = 0u;
		result.enabled = 0u;
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		if (counters_enabled_ != 0u)
		{
			result.invalidations = invalidations_;
			result.peak_size = peak_size_;
			result.enabled = 1u;
		}
	#endif
		return result;
	}

	template <typename T>
	void vector<T>::reset_counters() ATHENA_NOEXCEPT
	{
		reallocations_ = 0u;
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		invalidations_ = 0u;
		peak_size_ = size_;
	#endif
	}

	template <typename T>
	void vector<T>::initialize_counters() ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		invalidations_ = 0u;
		peak_size_ = 0u;
		counters_enabled_ = 0u;
	#endif
	}

	template <typename T>
	void vector<T>::copy_counters_from(const vector& other) ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		invalidations_ = other.invalidations_;
		peak_size_ = other.peak_size_;
		counters_enabled_ = other.counters_enabled_;
	#else
		(void)other;
	#endif
	}

	template <typename T>
	void vector<T>::swap_counters(vector& other) ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		const uint32_t invalidations = invalidations_;
		const uint16_t peak_size = peak_size_;
		const uint8_t enabled = counters_enabled_;
		invalidations_ = other.invalidations_;
		peak_size_ = other.peak_size_;
		counters_enabled_ = other.counters_enabled_;
		other.invalidations_ = invalidations;
		other.peak_size_ = peak_size;
		other.counters_enabled_ = enabled;
	#else
		(void)other;
	#endif
	}

	template <typename T>
	void vector<T>::record_invalidations(uint16_t count) ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		if (counters_enabled_ != 0u)
		{
			const uint32_t amount = (uint32_t)count;
			invalidations_ = invalidations_ > 0xFFFFFFFFu - amount
				? 0xFFFFFFFFu
				: invalidations_ + amount;
		}
	#else
		(void)count;
	#endif
	}

	template <typename T>
	void vector<T>::record_size() ATHENA_NOEXCEPT
	{
	#if ATHENA_CONTAINER_COUNTERS_ENABLED
		if ((counters_enabled_ != 0u) && (size_ > peak_size_))
		{
			peak_size_ = size_;
		}
	#endif
	}

	template <typename T>
	athena_status_t vector<T>::enable_generations(
		uint8_t enabled) ATHENA_NOEXCEPT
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
					(handle.generation == generations_[handle.index])
				? 1u
				: 0u;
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
		return (T*)resource_->allocate(
			(uint32_t)capacity * sizeof(T), ATHENA_ALIGNOF(T));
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
} // namespace athena

/* ======================== END SECTION 16 ================================== */

/* ========================================================================== */
/* SECTION 16A — C++ PMR STRING                                               */
/*                                                                            */
/* Inline storage covers 15 bytes. Larger contiguous buffers use an explicit  */
/* caller resource and opt-in growth. No implicit interning or global default  */
/* resource exists. Fallible operations return athena_status_t.               */
/* ========================================================================== */

#if defined(__cplusplus) && ATHENA_STRING_ENABLED
namespace athena
{
    namespace pmr
    {
        class string
        {
        public:
            typedef uint32_t size_type;
            typedef char* iterator;
            typedef const char* const_iterator;
            static const size_type npos = (size_type)-1;
            static const size_type inline_capacity = 15u;

            explicit string(memory_resource* resource = 0) ATHENA_NOEXCEPT
            {
                initialize(resource);
            }

            string(const char* source, memory_resource* resource = 0) ATHENA_NOEXCEPT
            {
                initialize(resource);
                status_ = assign(source);
            }

            string(const char* source, size_type count,
                memory_resource* resource = 0) ATHENA_NOEXCEPT
            {
                initialize(resource);
                status_ = assign(source, count);
            }

            string(size_type count, char value,
                memory_resource* resource = 0) ATHENA_NOEXCEPT
            {
                initialize(resource);
                status_ = assign(count, value);
            }

            string(const string& other) ATHENA_NOEXCEPT
            {
                initialize(other.resource_);
                growth_ = other.growth_;
                status_ = assign(other);
            }

            string(const string& other, memory_resource& resource) ATHENA_NOEXCEPT
            {
                initialize(&resource);
                growth_ = other.growth_;
                status_ = assign(other);
            }

            string(string&& other) ATHENA_NOEXCEPT
            {
                initialize(other.resource_);
                move_from(other);
            }

            string(string&& other, memory_resource& resource) ATHENA_NOEXCEPT
            {
                initialize(&resource);
                growth_ = other.growth_;
                if (resource_ == other.resource_) move_from(other);
                else
                {
                    status_ = assign(other);
                    if (status_ == ATHENA_STATUS_SUCCESS) other.clear();
                }
            }

            ~string() ATHENA_NOEXCEPT
            {
                release();
            }

            string& operator=(const string& other) ATHENA_NOEXCEPT
            {
                status_ = assign(other);
                return *this;
            }

            string& operator=(string&& other) ATHENA_NOEXCEPT
            {
                if (this != &other)
                {
                    if (resource_ == other.resource_)
                    {
                        release();
                        move_from(other);
                    }
                    else
                    {
                        status_ = assign(other);
                        if (status_ == ATHENA_STATUS_SUCCESS) other.clear();
                    }
                }
                return *this;
            }

            string& operator=(const char* source) ATHENA_NOEXCEPT
            {
                status_ = assign(source);
                return *this;
            }

            string& operator=(char value) ATHENA_NOEXCEPT
            {
                status_ = assign(1u, value);
                return *this;
            }

            athena_status_t assign(const string& other) ATHENA_NOEXCEPT
            {
                return this == &other ? report(ATHENA_STATUS_SUCCESS) : assign(other.data(), other.size_);
            }

            athena_status_t assign(const char* source) ATHENA_NOEXCEPT
            {
                return source != 0 ? assign(source, (size_type)strlen(source)) :
                    report(ATHENA_STATUS_INVALID_ARGUMENT);
            }

            athena_status_t assign(const char* source, size_type count) ATHENA_NOEXCEPT
            {
                if (source == 0 && count != 0u) return report(ATHENA_STATUS_INVALID_ARGUMENT);
                const uint8_t alias = aliases(source);
                const size_type offset = alias ? (size_type)(source - data()) : 0u;
                const athena_status_t status = reserve(count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                if (alias) source = data() + offset;
                if (count != 0u) memmove(data(), source, count);
                size_ = count;
                terminate();
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t assign(size_type count, char value) ATHENA_NOEXCEPT
            {
                const athena_status_t status = reserve(count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                if (count > capacity_) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                if (count != 0u) memset(data(), (int)(uint8_t)value, count);
                size_ = count;
                terminate();
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t append(const string& other) ATHENA_NOEXCEPT
            {
                return append(other.data(), other.size_);
            }

            athena_status_t append(const char* source) ATHENA_NOEXCEPT
            {
                return source != 0 ? append(source, (size_type)strlen(source)) :
                    report(ATHENA_STATUS_INVALID_ARGUMENT);
            }

            athena_status_t append(const_iterator first, const_iterator last) ATHENA_NOEXCEPT
            {
                return first != 0 && last >= first ? append(first, (size_type)(last - first)) :
                    report(ATHENA_STATUS_INVALID_ARGUMENT);
            }

            athena_status_t append(const char* source, size_type count) ATHENA_NOEXCEPT
            {
                if (source == 0 && count != 0u) return report(ATHENA_STATUS_INVALID_ARGUMENT);
                if (count > npos - size_) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                const uint8_t alias = aliases(source);
                const size_type offset = alias ? (size_type)(source - data()) : 0u;
                const athena_status_t status = reserve(size_ + count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                if (alias) source = data() + offset;
                if (count != 0u) memmove(data() + size_, source, count);
                size_ += count;
                terminate();
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t append(size_type count, char value) ATHENA_NOEXCEPT
            {
                if (count > npos - size_) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                const athena_status_t status = reserve(size_ + count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                if (count != 0u) memset(data() + size_, (int)(uint8_t)value, count);
                size_ += count;
                terminate();
                return report(ATHENA_STATUS_SUCCESS);
            }

            string& operator+=(const string& other) ATHENA_NOEXCEPT
            {
                status_ = append(other);
                return *this;
            }

            string& operator+=(const char* source) ATHENA_NOEXCEPT
            {
                status_ = append(source);
                return *this;
            }

            string& operator+=(char value) ATHENA_NOEXCEPT
            {
                status_ = append(1u, value);
                return *this;
            }

            athena_status_t push_back(char value) ATHENA_NOEXCEPT
            {
                return append(1u, value);
            }

            void pop_back() ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(size_ != 0u);
                if (size_ != 0u)
                {
                    --size_;
                    terminate();
                }
                status_ = ATHENA_STATUS_SUCCESS;
            }

            athena_status_t insert(size_type position, const string& other) ATHENA_NOEXCEPT
            {
                return insert(position, other.data(), other.size_);
            }

            athena_status_t insert(size_type position, const char* source) ATHENA_NOEXCEPT
            {
                return source != 0 ? insert(position, source, (size_type)strlen(source)) :
                    report(ATHENA_STATUS_INVALID_ARGUMENT);
            }

            athena_status_t insert(size_type position, size_type count, char value) ATHENA_NOEXCEPT
            {
                if (position > size_) return report(ATHENA_STATUS_INVALID_ARGUMENT);
                if (count > npos - size_) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                const athena_status_t status = reserve(size_ + count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                memmove(data() + position + count, data() + position, size_ - position + 1u);
                if (count != 0u) memset(data() + position, (int)(uint8_t)value, count);
                size_ += count;
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t insert(size_type position, const char* source,
                size_type count) ATHENA_NOEXCEPT
            {
                if (position > size_ || (source == 0 && count != 0u))
                    return report(ATHENA_STATUS_INVALID_ARGUMENT);
                if (aliases(source))
                {
                    string temporary(resource_);
                    temporary.growth_ = growth_;
                    const athena_status_t copied = temporary.assign(source, count);
                    if (copied != ATHENA_STATUS_SUCCESS) return report(copied);
                    return insert(position, temporary.data(), temporary.size_);
                }
                if (count > npos - size_) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                const athena_status_t status = reserve(size_ + count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                memmove(data() + position + count, data() + position, size_ - position + 1u);
                if (count != 0u) memmove(data() + position, source, count);
                size_ += count;
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t erase(size_type position = 0u, size_type count = npos) ATHENA_NOEXCEPT
            {
                if (position > size_) return report(ATHENA_STATUS_INVALID_ARGUMENT);
                const size_type remaining = size_ - position;
                if (count > remaining) count = remaining;
                memmove(data() + position, data() + position + count, remaining - count + 1u);
                size_ -= count;
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t replace(size_type position, size_type count,
                const string& other) ATHENA_NOEXCEPT
            {
                return replace(position, count, other.data(), other.size_);
            }

            athena_status_t replace(size_type position, size_type count,
                const char* source) ATHENA_NOEXCEPT
            {
                return source != 0 ? replace(position, count, source, (size_type)strlen(source)) :
                    report(ATHENA_STATUS_INVALID_ARGUMENT);
            }

            athena_status_t replace(size_type position, size_type count,
                const char* source, size_type source_count) ATHENA_NOEXCEPT
            {
                if (position > size_ || (source == 0 && source_count != 0u))
                    return report(ATHENA_STATUS_INVALID_ARGUMENT);
                const size_type remaining = size_ - position;
                if (count > remaining) count = remaining;
                if (aliases(source))
                {
                    string temporary(resource_);
                    temporary.growth_ = growth_;
                    const athena_status_t copied = temporary.assign(source, source_count);
                    if (copied != ATHENA_STATUS_SUCCESS) return report(copied);
                    return replace(position, count, temporary.data(), temporary.size_);
                }
                if (source_count > npos - (size_ - count))
                    return report(ATHENA_STATUS_OUT_OF_MEMORY);
                const size_type final_size = size_ - count + source_count;
                const athena_status_t status = reserve(final_size);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                memmove(data() + position + source_count, data() + position + count,
                    remaining - count + 1u);
                if (source_count != 0u) memmove(data() + position, source, source_count);
                size_ = final_size;
                return report(ATHENA_STATUS_SUCCESS);
            }

            void clear() ATHENA_NOEXCEPT
            {
                size_ = 0u;
                terminate();
                status_ = ATHENA_STATUS_SUCCESS;
            }

            athena_status_t reserve(size_type requested) ATHENA_NOEXCEPT
            {
                if (requested <= capacity_) return report(ATHENA_STATUS_SUCCESS);
                if (resource_ == 0 || growth_ == 0u || requested == npos)
                    return report(ATHENA_STATUS_OUT_OF_MEMORY);
                size_type next = inline_capacity * 2u + 1u;
                while (next < requested)
                {
                    if (next > 0x7FFFFFFFu)
                    {
                        next = requested;
                        break;
                    }
                    next = next * 2u + 1u;
                }
                if (next == npos) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                char* replacement = (char*)resource_->allocate(next + 1u, 1u);
                if (replacement == 0) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                memcpy(replacement, data(), size_ + 1u);
                if (capacity_ > inline_capacity)
                    resource_->deallocate(storage_.heap, capacity_ + 1u, 1u);
                storage_.heap = replacement;
                capacity_ = next;
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t resize(size_type count, char value = '\0') ATHENA_NOEXCEPT
            {
                const athena_status_t status = reserve(count);
                if (status != ATHENA_STATUS_SUCCESS) return report(status);
                if (count > size_) memset(data() + size_, (int)(uint8_t)value, count - size_);
                size_ = count;
                terminate();
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t shrink_to_fit() ATHENA_NOEXCEPT
            {
                if (size_ == capacity_) return report(ATHENA_STATUS_SUCCESS);
                if (size_ <= inline_capacity)
                {
                    char small[inline_capacity + 1u];
                    memcpy(small, data(), size_ + 1u);
                    if (capacity_ > inline_capacity)
                        resource_->deallocate(storage_.heap, capacity_ + 1u, 1u);
                    memcpy(storage_.local, small, size_ + 1u);
                    storage_.heap = 0;
                    capacity_ = inline_capacity;
                    return report(ATHENA_STATUS_SUCCESS);
                }
                if (resource_ == 0 || growth_ == 0u) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                char* replacement = (char*)resource_->allocate(size_ + 1u, 1u);
                if (replacement == 0) return report(ATHENA_STATUS_OUT_OF_MEMORY);
                memcpy(replacement, data(), size_ + 1u);
                resource_->deallocate(storage_.heap, capacity_ + 1u, 1u);
                storage_.heap = replacement;
                capacity_ = size_;
                return report(ATHENA_STATUS_SUCCESS);
            }

            athena_status_t enable_growth(uint8_t enabled) ATHENA_NOEXCEPT
            {
#if ATHENA_REALLOCATION_ENABLED
                growth_ = enabled != 0u ? 1u : 0u;
                return report(ATHENA_STATUS_SUCCESS);
#else
                (void)enabled;
                growth_ = 0u;
                return report(ATHENA_STATUS_NOT_COMPILED);
#endif
            }

            uint8_t growth_enabled() const ATHENA_NOEXCEPT
            {
                return growth_;
            }

            memory_resource* resource() const ATHENA_NOEXCEPT
            {
                return resource_;
            }

            memory_resource* get_allocator() const ATHENA_NOEXCEPT
            {
                return resource_;
            }

            athena_status_t status() const ATHENA_NOEXCEPT
            {
                return status_;
            }

            size_type size() const ATHENA_NOEXCEPT { return size_; }
            size_type length() const ATHENA_NOEXCEPT { return size_; }
            size_type capacity() const ATHENA_NOEXCEPT { return capacity_; }
            size_type max_size() const ATHENA_NOEXCEPT { return npos - 1u; }
            uint8_t empty() const ATHENA_NOEXCEPT { return size_ == 0u ? 1u : 0u; }

            char* data() ATHENA_NOEXCEPT
            {
                return capacity_ <= inline_capacity ? storage_.local : storage_.heap;
            }

            const char* data() const ATHENA_NOEXCEPT
            {
                return capacity_ <= inline_capacity ? storage_.local : storage_.heap;
            }

            const char* c_str() const ATHENA_NOEXCEPT { return data(); }
            iterator begin() ATHENA_NOEXCEPT { return data(); }
            iterator end() ATHENA_NOEXCEPT { return data() + size_; }
            const_iterator begin() const ATHENA_NOEXCEPT { return data(); }
            const_iterator end() const ATHENA_NOEXCEPT { return data() + size_; }
            const_iterator cbegin() const ATHENA_NOEXCEPT { return begin(); }
            const_iterator cend() const ATHENA_NOEXCEPT { return end(); }

            char& operator[](size_type position) ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position < size_);
                return data()[position];
            }

            const char& operator[](size_type position) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position < size_);
                return data()[position];
            }

            char& at(size_type position) ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position < size_);
                return data()[position];
            }

            const char& at(size_type position) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position < size_);
                return data()[position];
            }

            char* try_at(size_type position, athena_status_t* status = 0) ATHENA_NOEXCEPT
            {
                if (status != 0) *status = position < size_ ? (athena_status_t)ATHENA_STATUS_SUCCESS :
                    (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
                return position < size_ ? data() + position : 0;
            }

            const char* try_at(size_type position, athena_status_t* status = 0) const ATHENA_NOEXCEPT
            {
                if (status != 0) *status = position < size_ ? (athena_status_t)ATHENA_STATUS_SUCCESS :
                    (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
                return position < size_ ? data() + position : 0;
            }

            char& front() ATHENA_NOEXCEPT { return (*this)[0u]; }
            const char& front() const ATHENA_NOEXCEPT { return (*this)[0u]; }
            char& back() ATHENA_NOEXCEPT { return (*this)[size_ - 1u]; }
            const char& back() const ATHENA_NOEXCEPT { return (*this)[size_ - 1u]; }

            int compare(const string& other) const ATHENA_NOEXCEPT
            {
                return compare(other.data(), other.size_);
            }

            int compare(size_type position, size_type count, const string& other) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position <= size_);
                const size_type remaining = position <= size_ ? size_ - position : 0u;
                if (count > remaining) count = remaining;
                return compare_range(data() + position, count, other.data(), other.size_);
            }

            int compare(size_type position, size_type count, const string& other,
                size_type other_position, size_type other_count) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position <= size_ && other_position <= other.size_);
                const size_type left_size = position <= size_ ? size_ - position : 0u;
                const size_type right_size = other_position <= other.size_ ?
                    other.size_ - other_position : 0u;
                if (count > left_size) count = left_size;
                if (other_count > right_size) other_count = right_size;
                return compare_range(data() + position, count,
                    other.data() + other_position, other_count);
            }

            int compare(size_type position, size_type count, const char* other) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position <= size_ && other != 0);
                const size_type remaining = position <= size_ ? size_ - position : 0u;
                if (count > remaining) count = remaining;
                return compare_range(data() + position, count, other, (size_type)strlen(other));
            }

            int compare(size_type position, size_type count, const char* other,
                size_type other_count) const ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(position <= size_ && other != 0);
                const size_type remaining = position <= size_ ? size_ - position : 0u;
                if (count > remaining) count = remaining;
                return compare_range(data() + position, count, other, other_count);
            }

            int compare(const char* other) const ATHENA_NOEXCEPT
            {
                return other != 0 ? compare(other, (size_type)strlen(other)) : -1;
            }

            int compare(const char* other, size_type count) const ATHENA_NOEXCEPT
            {
                return compare_range(data(), size_, other, count);
            }

            size_type find(const string& needle, size_type position = 0u) const ATHENA_NOEXCEPT
            {
                return find(needle.data(), position, needle.size_);
            }

            size_type find(const char* needle, size_type position = 0u) const ATHENA_NOEXCEPT
            {
                return needle != 0 ? find(needle, position, (size_type)strlen(needle)) : npos;
            }

            size_type find(const char* needle, size_type position,
                size_type count) const ATHENA_NOEXCEPT
            {
                if (position > size_ || (needle == 0 && count != 0u)) return npos;
                if (count == 0u) return position;
                if (count > size_ - position) return npos;
                for (size_type index = position; index + count <= size_; ++index)
                    if (memcmp(data() + index, needle, count) == 0) return index;
                return npos;
            }

            size_type find(char value, size_type position = 0u) const ATHENA_NOEXCEPT
            {
                for (size_type index = position; index < size_; ++index)
                    if (data()[index] == value) return index;
                return npos;
            }

            size_type rfind(const string& needle, size_type position = npos) const ATHENA_NOEXCEPT
            {
                return rfind(needle.data(), position, needle.size_);
            }

            size_type rfind(const char* needle, size_type position = npos) const ATHENA_NOEXCEPT
            {
                return needle != 0 ? rfind(needle, position, (size_type)strlen(needle)) : npos;
            }

            size_type rfind(const char* needle, size_type position,
                size_type count) const ATHENA_NOEXCEPT
            {
                if (count == 0u) return position < size_ ? position : size_;
                if (count > size_ || (needle == 0 && count != 0u)) return npos;
                size_type index = position < size_ - count ? position : size_ - count;
                for (++index; index != 0u; --index)
                    if (memcmp(data() + index - 1u, needle, count) == 0)
                        return index - 1u;
                return npos;
            }

            size_type rfind(char value, size_type position = npos) const ATHENA_NOEXCEPT
            {
                if (size_ == 0u) return npos;
                size_type index = position < size_ ? position + 1u : size_;
                while (index != 0u)
                {
                    --index;
                    if (data()[index] == value) return index;
                }
                return npos;
            }

            size_type find_first_of(const char* characters,
                size_type position = 0u) const ATHENA_NOEXCEPT
            {
                if (characters == 0) return npos;
                for (size_type index = position; index < size_; ++index)
                    if (character_in(data()[index], characters)) return index;
                return npos;
            }

            size_type find_last_of(const char* characters,
                size_type position = npos) const ATHENA_NOEXCEPT
            {
                if (characters == 0 || size_ == 0u) return npos;
                size_type index = position < size_ ? position + 1u : size_;
                while (index != 0u)
                {
                    --index;
                    if (character_in(data()[index], characters)) return index;
                }
                return npos;
            }

            size_type find_first_not_of(const char* characters,
                size_type position = 0u) const ATHENA_NOEXCEPT
            {
                if (characters == 0) return position < size_ ? position : npos;
                for (size_type index = position; index < size_; ++index)
                    if (!character_in(data()[index], characters)) return index;
                return npos;
            }

            size_type find_last_not_of(const char* characters,
                size_type position = npos) const ATHENA_NOEXCEPT
            {
                if (size_ == 0u) return npos;
                size_type index = position < size_ ? position + 1u : size_;
                while (index != 0u)
                {
                    --index;
                    if (characters == 0 || !character_in(data()[index], characters)) return index;
                }
                return npos;
            }

#if ATHENA_HAS_CHAR8_T
            bool starts_with(const string& prefix) const ATHENA_NOEXCEPT
            {
                return size_ >= prefix.size_ && compare_range(data(), prefix.size_,
                    prefix.data(), prefix.size_) == 0;
            }

            bool starts_with(const char* prefix) const ATHENA_NOEXCEPT
            {
                if (prefix == 0) return false;
                const size_type count = (size_type)strlen(prefix);
                return size_ >= count && compare_range(data(), count, prefix, count) == 0;
            }

            bool starts_with(char value) const ATHENA_NOEXCEPT
            {
                return size_ != 0u && data()[0] == value;
            }

            bool ends_with(const string& suffix) const ATHENA_NOEXCEPT
            {
                return size_ >= suffix.size_ &&
                    compare_range(data() + size_ - suffix.size_, suffix.size_,
                        suffix.data(), suffix.size_) == 0;
            }

            bool ends_with(const char* suffix) const ATHENA_NOEXCEPT
            {
                if (suffix == 0) return false;
                const size_type count = (size_type)strlen(suffix);
                return size_ >= count && compare_range(data() + size_ - count, count,
                    suffix, count) == 0;
            }

            bool ends_with(char value) const ATHENA_NOEXCEPT
            {
                return size_ != 0u && data()[size_ - 1u] == value;
            }

            bool contains(const string& needle) const ATHENA_NOEXCEPT
            {
                return find(needle) != npos;
            }

            bool contains(const char* needle) const ATHENA_NOEXCEPT
            {
                return find(needle) != npos;
            }

            bool contains(char value) const ATHENA_NOEXCEPT
            {
                return find(value) != npos;
            }
#endif

            string substr(size_type position = 0u, size_type count = npos) const ATHENA_NOEXCEPT
            {
                string result(resource_);
                result.growth_ = growth_;
                if (position > size_)
                {
                    result.status_ = ATHENA_STATUS_INVALID_ARGUMENT;
                    return result;
                }
                const size_type remaining = size_ - position;
                if (count > remaining) count = remaining;
                result.status_ = result.assign(data() + position, count);
                return result;
            }

            athena_text_view_t view() const ATHENA_NOEXCEPT
            {
                return athena_text_view_make(data(), size_);
            }

            void swap(string& other) ATHENA_NOEXCEPT
            {
                ATHENA_ASSERT(resource_ == other.resource_);
                storage temporary = storage_;
                storage_ = other.storage_;
                other.storage_ = temporary;
                const size_type saved_size = size_;
                size_ = other.size_;
                other.size_ = saved_size;
                const size_type saved_capacity = capacity_;
                capacity_ = other.capacity_;
                other.capacity_ = saved_capacity;
                const athena_status_t saved_status = status_;
                status_ = other.status_;
                other.status_ = saved_status;
                const uint8_t saved_growth = growth_;
                growth_ = other.growth_;
                other.growth_ = saved_growth;
            }

        private:
            struct storage
            {
                char* heap;
                char local[inline_capacity + 1u];
            };

            storage storage_;
            memory_resource* resource_;
            size_type size_;
            size_type capacity_;
            athena_status_t status_;
            uint8_t growth_;

            void initialize(memory_resource* resource) ATHENA_NOEXCEPT
            {
                storage_.heap = 0;
                storage_.local[0] = '\0';
                resource_ = resource;
                size_ = 0u;
                capacity_ = inline_capacity;
                status_ = ATHENA_STATUS_SUCCESS;
                growth_ = 0u;
            }

            void release() ATHENA_NOEXCEPT
            {
                if (capacity_ > inline_capacity && resource_ != 0)
                    resource_->deallocate(storage_.heap, capacity_ + 1u, 1u);
                storage_.heap = 0;
                storage_.local[0] = '\0';
                size_ = 0u;
                capacity_ = inline_capacity;
                status_ = ATHENA_STATUS_SUCCESS;
            }

            void move_from(string& other) ATHENA_NOEXCEPT
            {
                resource_ = other.resource_;
                size_ = other.size_;
                capacity_ = other.capacity_;
                status_ = other.status_;
                growth_ = other.growth_;
                if (other.capacity_ <= inline_capacity)
                    memcpy(storage_.local, other.storage_.local, other.size_ + 1u);
                else
                    storage_.heap = other.storage_.heap;
                other.storage_.heap = 0;
                other.storage_.local[0] = '\0';
                other.size_ = 0u;
                other.capacity_ = inline_capacity;
                other.status_ = ATHENA_STATUS_SUCCESS;
            }

            athena_status_t report(athena_status_t status) ATHENA_NOEXCEPT
            {
                status_ = status;
                return status;
            }

            void terminate() ATHENA_NOEXCEPT
            {
                if (size_ <= inline_capacity && capacity_ <= inline_capacity)
                    storage_.local[size_] = '\0';
                else
                    storage_.heap[size_] = '\0';
            }

            uint8_t aliases(const char* source) const ATHENA_NOEXCEPT
            {
                const uintptr_t address = (uintptr_t)source;
                const uintptr_t begin = (uintptr_t)data();
                const uintptr_t end = begin + size_;
                return source != 0 && address >= begin && address <= end ? 1u : 0u;
            }

            static int compare_range(const char* left, size_type left_size,
                const char* right, size_type right_size) ATHENA_NOEXCEPT
            {
                const size_type common = left_size < right_size ? left_size : right_size;
                for (size_type index = 0u; index < common; ++index)
                {
                    const uint8_t left_byte = (uint8_t)left[index];
                    const uint8_t right_byte = (uint8_t)right[index];
                    if (left_byte != right_byte) return left_byte < right_byte ? -1 : 1;
                }
                return left_size < right_size ? -1 : left_size > right_size ? 1 : 0;
            }

            static uint8_t character_in(char value, const char* characters) ATHENA_NOEXCEPT
            {
                for (size_type index = 0u; characters[index] != '\0'; ++index)
                    if (characters[index] == value) return 1u;
                return 0u;
            }
        };

        inline bool operator==(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return left.compare(right) == 0;
        }

        inline bool operator!=(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return !(left == right);
        }

        inline bool operator<(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return left.compare(right) < 0;
        }

        inline bool operator>(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return right < left;
        }

        inline bool operator<=(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return !(right < left);
        }

        inline bool operator>=(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            return !(left < right);
        }

        inline string operator+(const string& left, const string& right) ATHENA_NOEXCEPT
        {
            string result(left);
            result += right;
            return result;
        }

        inline string operator+(const char* left, const string& right) ATHENA_NOEXCEPT
        {
            string result(right.resource());
            result.enable_growth(right.growth_enabled());
            result.assign(left);
            result += right;
            return result;
        }

        inline string operator+(const string& left, const char* right) ATHENA_NOEXCEPT
        {
            string result(left);
            result += right;
            return result;
        }

        inline string operator+(char left, const string& right) ATHENA_NOEXCEPT
        {
            string result(right.resource());
            result.enable_growth(right.growth_enabled());
            result.assign(1u, left);
            result += right;
            return result;
        }

        inline string operator+(const string& left, char right) ATHENA_NOEXCEPT
        {
            string result(left);
            result += right;
            return result;
        }
    }
}
#endif

/* ======================== END SECTION 16A ================================= */

/* ========================================================================== */
/* SECTION 17 — C++ INPLACE VECTOR AND SPAN                                   */
/*                                                                            */
/* inplace_vector owns aligned inline storage and never allocates. span is a  */
/* non-owning bounded view. Both use 16-bit element counts. Containers must   */
/* outlive their views. Neither type synchronizes cross-thread access.        */
/* ========================================================================== */

namespace athena
{
	template <typename T>
	class span
	{
	public:
		typedef T element_type;
		typedef T* iterator;
		typedef const T* const_iterator;

		span() ATHENA_NOEXCEPT : data_(0), size_(0u) {}

		span(T* data, uint16_t size) ATHENA_NOEXCEPT
			: data_(data),
			  size_(data != 0 ? size : 0u)
		{
		}

		template <uint16_t Size>
		span(T (&elements)[Size]) ATHENA_NOEXCEPT : data_(elements), size_(Size)
		{
		}

		template <typename U>
		span(const span<U>& other,
			typename std::enable_if<std::is_convertible<U*, T*>::value,
				int>::type = 0) ATHENA_NOEXCEPT : data_(other.data()),
												  size_(other.size())
		{
		}

		template <typename U>
		span(vector<U>& values,
			typename std::enable_if<std::is_convertible<U*, T*>::value,
				int>::type = 0) ATHENA_NOEXCEPT : data_(values.data()),
												  size_(values.size())
		{
		}

		template <typename U>
		span(const vector<U>& values,
			typename std::enable_if<std::is_convertible<const U*, T*>::value,
				int>::type = 0) ATHENA_NOEXCEPT : data_(values.data()),
												  size_(values.size())
		{
		}

		uint16_t size() const ATHENA_NOEXCEPT { return size_; }
		uint32_t size_bytes() const ATHENA_NOEXCEPT
		{
			return (uint32_t)size_ * (uint32_t)sizeof(T);
		}
		uint8_t empty() const ATHENA_NOEXCEPT { return size_ == 0u ? 1u : 0u; }
		T* data() const ATHENA_NOEXCEPT { return data_; }
		iterator begin() const ATHENA_NOEXCEPT { return data_; }
		iterator end() const ATHENA_NOEXCEPT
		{
			return size_ == 0u ? data_ : data_ + size_;
		}

		T& operator[](uint16_t index) const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(index < size_);
			return data_[index];
		}
		T& front() const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data_[0];
		}
		T& back() const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data_[size_ - 1u];
		}

		span first(uint16_t count) const ATHENA_NOEXCEPT
		{
			return subspan(0u, count);
		}
		span last(uint16_t count) const ATHENA_NOEXCEPT
		{
			if (count > size_)
			{
				count = size_;
			}
			return subspan((uint16_t)(size_ - count), count);
		}
		span subspan(uint16_t offset,
			uint16_t count = (uint16_t)ATHENA_INVALID_ID16) const
			ATHENA_NOEXCEPT
		{
			if (offset >= size_)
			{
				return span();
			}
			const uint16_t available = (uint16_t)(size_ - offset);
			if ((count == (uint16_t)ATHENA_INVALID_ID16) || (count > available))
			{
				count = available;
			}
			return span(data_ + offset, count);
		}

	private:
		T* data_;
		uint16_t size_;
	};

	template <typename T, uint16_t Capacity>
	class inplace_vector
	{
	public:
		typedef T value_type;
		typedef T* iterator;
		typedef const T* const_iterator;

		inplace_vector() ATHENA_NOEXCEPT : size_(0u) {}
		inplace_vector(const inplace_vector& other) ATHENA_NOEXCEPT : size_(0u)
		{
			detail::vector_operations<T>::copy_construct(
				data(), other.data(), other.size_);
			size_ = other.size_;
		}
		inplace_vector(inplace_vector&& other) ATHENA_NOEXCEPT : size_(0u)
		{
			detail::vector_operations<T>::move_construct(
				data(), other.data(), other.size_);
			size_ = other.size_;
			other.clear();
		}
		~inplace_vector() ATHENA_NOEXCEPT { clear(); }

		inplace_vector& operator=(const inplace_vector& other) ATHENA_NOEXCEPT
		{
			if (this != &other)
			{
				clear();
				detail::vector_operations<T>::copy_construct(
					data(), other.data(), other.size_);
				size_ = other.size_;
			}
			return *this;
		}
		inplace_vector& operator=(inplace_vector&& other) ATHENA_NOEXCEPT
		{
			if (this != &other)
			{
				clear();
				detail::vector_operations<T>::move_construct(
					data(), other.data(), other.size_);
				size_ = other.size_;
				other.clear();
			}
			return *this;
		}

		uint16_t size() const ATHENA_NOEXCEPT { return size_; }
		uint16_t capacity() const ATHENA_NOEXCEPT { return Capacity; }
		uint8_t empty() const ATHENA_NOEXCEPT { return size_ == 0u ? 1u : 0u; }
		T* data() ATHENA_NOEXCEPT { return (T*)storage_.data; }
		const T* data() const ATHENA_NOEXCEPT
		{
			return (const T*)storage_.data;
		}
		iterator begin() ATHENA_NOEXCEPT { return data(); }
		iterator end() ATHENA_NOEXCEPT { return data() + size_; }
		const_iterator begin() const ATHENA_NOEXCEPT { return data(); }
		const_iterator end() const ATHENA_NOEXCEPT { return data() + size_; }
		T& operator[](uint16_t index) ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(index < size_);
			return data()[index];
		}
		const T& operator[](uint16_t index) const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(index < size_);
			return data()[index];
		}
		T& front() ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data()[0];
		}
		T& back() ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data()[size_ - 1u];
		}
		const T& front() const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data()[0];
		}
		const T& back() const ATHENA_NOEXCEPT
		{
			ATHENA_ASSERT(size_ != 0u);
			return data()[size_ - 1u];
		}

		athena_status_t push_back(const T& value) ATHENA_NOEXCEPT
		{
			if (size_ == Capacity)
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			new (data() + size_) T(value);
			++size_;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		athena_status_t push_back(T&& value) ATHENA_NOEXCEPT
		{
			if (size_ == Capacity)
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			new (data() + size_) T(std::move(value));
			++size_;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		template <typename... Arguments>
		athena_status_t emplace_back(Arguments&&... arguments) ATHENA_NOEXCEPT
		{
			if (size_ == Capacity)
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			new (data() + size_) T(std::forward<Arguments>(arguments)...);
			++size_;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		athena_status_t resize(uint16_t new_size) ATHENA_NOEXCEPT
		{
			if (new_size > Capacity)
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			while (size_ > new_size)
			{
				pop_back();
			}
			while (size_ < new_size)
			{
				new (data() + size_) T();
				++size_;
			}
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		void pop_back() ATHENA_NOEXCEPT
		{
			if (size_ != 0u)
			{
				--size_;
				data()[size_].~T();
			}
		}
		void clear() ATHENA_NOEXCEPT
		{
			detail::vector_operations<T>::destroy(data(), size_);
			size_ = 0u;
		}
		void swap(inplace_vector& other) ATHENA_NOEXCEPT
		{
			if (this == &other)
			{
				return;
			}
			const uint16_t shared = size_ < other.size_ ? size_ : other.size_;
			for (uint16_t index = 0u; index < shared; ++index)
			{
				std::swap(data()[index], other.data()[index]);
			}
			if (size_ < other.size_)
			{
				const uint16_t count = (uint16_t)(other.size_ - size_);
				detail::vector_operations<T>::move_construct(
					data() + size_, other.data() + size_, count);
				detail::vector_operations<T>::destroy(
					other.data() + size_, count);
				size_ = other.size_;
				other.size_ = shared;
			}
			else if (other.size_ < size_)
			{
				const uint16_t count = (uint16_t)(size_ - other.size_);
				detail::vector_operations<T>::move_construct(
					other.data() + other.size_, data() + other.size_, count);
				detail::vector_operations<T>::destroy(
					data() + other.size_, count);
				other.size_ = size_;
				size_ = shared;
			}
		}

	private:
		ATHENA_STATIC_ASSERT(
			Capacity != 0u, "inplace_vector capacity must be positive");

		detail::inplace_storage<T, sizeof(T) * (size_t)Capacity> storage_;
		uint16_t size_;
	};

	template <typename T, uint16_t Size>
	inline span<T> make_span(T (&elements)[Size]) ATHENA_NOEXCEPT
	{
		return span<T>(elements);
	}
} // namespace athena

/* ======================== END SECTION 17 ================================== */

/* ========================================================================== */
/* SECTION 17A — STREAMING JSON SAX PARSER                                    */
/*                                                                            */
/* Adapted from Boost.JSON revision                                            */
/* 926b8eda434bf76d0beb7ab2c49a9102cc60faf9.                                 */
/* Copyright (c) 2019 Vinnie Falco (vinnie.falco@gmail.com).                  */
/* Copyright (c) 2020 Krystian Stasiowski (sdkrystian@gmail.com).             */
/* Distributed under the Boost Software License, Version 1.0.                 */
/* https://www.boost.org/LICENSE_1_0.txt                                       */
/*                                                                            */
/* Athena owns no input bytes or global parser state. Handler callbacks are   */
/* synchronous and receive transient views. A parser uses inline container    */
/* frames for the default depth, then caller scratch or an explicit resource. */
/* Fallible operations report error_code and never throw.                     */
/* ========================================================================== */

#if ATHENA_JSON_ENABLED && defined(__cplusplus)
namespace athena { namespace json {

class string_view
{
public:
    string_view() ATHENA_NOEXCEPT : data_(0), size_(0u) {}
    string_view(const char* data, size_t size) ATHENA_NOEXCEPT
        : data_(data), size_(data != 0 ? size : 0u) {}
    template<size_t N>
    string_view(const char (&text)[N]) ATHENA_NOEXCEPT
        : data_(text), size_(N - 1u) {}
    const char* data() const ATHENA_NOEXCEPT { return data_; }
    size_t size() const ATHENA_NOEXCEPT { return size_; }
    bool empty() const ATHENA_NOEXCEPT { return size_ == 0u; }
    char operator[](size_t index) const ATHENA_NOEXCEPT { return data_[index]; }
    string_view substr(size_t offset, size_t count = (size_t)-1) const ATHENA_NOEXCEPT
    {
        if (offset > size_) return string_view();
        if (count > size_ - offset) count = size_ - offset;
        return string_view(data_ + offset, count);
    }
private:
    const char* data_;
    size_t size_;
};

enum class number_precision : uint8_t
{
    imprecise = 0,
    precise = 1,
    none = 2
};

struct parse_options
{
    parse_options() ATHENA_NOEXCEPT
        : max_depth(32u), numbers(number_precision::imprecise),
          allow_comments(false), allow_trailing_commas(false),
          allow_invalid_utf8(false), allow_invalid_utf16(false),
          allow_infinity_and_nan(false) {}
    size_t max_depth;
    number_precision numbers;
    bool allow_comments;
    bool allow_trailing_commas;
    bool allow_invalid_utf8;
    bool allow_invalid_utf16;
    bool allow_infinity_and_nan;
};

enum class error : uint8_t
{
    success = 0,
    syntax = 1,
    extra_data = 2,
    incomplete = 3,
    exponent_overflow = 4,
    too_deep = 5,
    illegal_leading_surrogate = 6,
    illegal_trailing_surrogate = 7,
    expected_hex_digit = 8,
    expected_utf16_escape = 9,
    object_too_large = 10,
    array_too_large = 11,
    key_too_large = 12,
    string_too_large = 13,
    number_too_large = 14,
    input_error = 15,
    out_of_memory = 16,
    out_of_range = 17,
    test_failure = 18,
    invalid_state = 19,
    disabled = 20
};

class error_code
{
public:
    error_code() ATHENA_NOEXCEPT : value_(0u) {}
    error_code(error value) ATHENA_NOEXCEPT : value_((uint16_t)value) {}
    void assign(error value) ATHENA_NOEXCEPT { value_ = (uint16_t)value; }
    void clear() ATHENA_NOEXCEPT { value_ = 0u; }
    int value() const ATHENA_NOEXCEPT { return (int)value_; }
    bool failed() const ATHENA_NOEXCEPT { return value_ != 0u; }
    explicit operator bool() const ATHENA_NOEXCEPT { return failed(); }
    const char* message() const ATHENA_NOEXCEPT;
private:
    uint16_t value_;
};

inline bool operator==(const error_code& left, error right) ATHENA_NOEXCEPT
{
    return left.value() == (int)right;
}
inline bool operator==(error left, const error_code& right) ATHENA_NOEXCEPT
{
    return right == left;
}
inline bool operator!=(const error_code& left, error right) ATHENA_NOEXCEPT
{
    return !(left == right);
}
inline bool operator!=(error left, const error_code& right) ATHENA_NOEXCEPT
{
    return !(right == left);
}

inline const char* error_code::message() const ATHENA_NOEXCEPT
{
    static const char* const names[] = {
        "success", "syntax", "extra data", "incomplete JSON",
        "exponent overflow", "too deep", "illegal leading surrogate",
        "illegal trailing surrogate", "expected hex digit", "expected UTF-16 escape",
        "object too large", "array too large", "key too large", "string too large",
        "number too large", "input error", "out of memory", "out of range",
        "test failure", "invalid state", "disabled"
    };
    return names[value_ < (uint16_t)(sizeof(names) / sizeof(names[0])) ? value_ : 19u];
}

namespace detail
{
    enum { json_inline_depth = 32, json_bigint_limbs = 80, json_digit_limit = 768 };

    struct json_frame
    {
        uint32_t count;
        uint8_t phase;
    };

    enum json_phase : uint8_t
    {
        json_array_first = 0,
        json_array_value = 1,
        json_array_comma = 2,
        json_object_first = 3,
        json_object_key = 4,
        json_object_colon = 5,
        json_object_value = 6,
        json_object_comma = 7
    };

    enum json_token : uint8_t
    {
        json_token_none = 0,
        json_token_string = 1,
        json_token_key = 2,
        json_token_number = 3,
        json_token_literal = 4,
        json_token_comment = 5
    };

    enum json_string_state : uint8_t
    {
        json_string_run = 0,
        json_string_escape = 1,
        json_string_hex = 2,
        json_string_surrogate_slash = 3,
        json_string_surrogate_u = 4,
        json_string_surrogate_hex = 5,
        json_string_utf8 = 6
    };

    enum json_number_state : uint8_t
    {
        json_number_sign = 0,
        json_number_zero = 1,
        json_number_integer = 2,
        json_number_dot = 3,
        json_number_fraction = 4,
        json_number_exponent = 5,
        json_number_exponent_sign = 6,
        json_number_exponent_digits = 7
    };

    struct json_bigint
    {
        uint64_t limbs[json_bigint_limbs];
        uint16_t used;

        void clear() ATHENA_NOEXCEPT
        {
            memset(limbs, 0, sizeof(limbs));
            used = 0u;
        }
        uint16_t bits() const ATHENA_NOEXCEPT
        {
            if (used == 0u) return 0u;
            uint64_t top = limbs[used - 1u];
            uint16_t result = (uint16_t)((used - 1u) * 64u);
            while (top != 0u) { ++result; top >>= 1; }
            return result;
        }
        uint8_t bit(uint16_t index) const ATHENA_NOEXCEPT
        {
            const uint16_t word = (uint16_t)(index / 64u);
            return word < used ? (uint8_t)((limbs[word] >> (index % 64u)) & 1u) : 0u;
        }
        bool multiply_small(uint32_t value) ATHENA_NOEXCEPT
        {
            uint64_t carry = 0u;
            uint16_t index;
            for (index = 0u; index < used; ++index)
            {
                const uint64_t low = (limbs[index] & 0xFFFFFFFFu) * (uint64_t)value + carry;
                const uint64_t high = (limbs[index] >> 32) * (uint64_t)value + (low >> 32);
                limbs[index] = (high << 32) | (low & 0xFFFFFFFFu);
                carry = (high >> 32);
            }
            if (carry != 0u)
            {
                if (used == json_bigint_limbs) return false;
                limbs[used++] = carry;
            }
            return true;
        }
        bool add_small(uint32_t value) ATHENA_NOEXCEPT
        {
            uint64_t carry = value;
            uint16_t index = 0u;
            while (carry != 0u && index < used)
            {
                const uint64_t previous = limbs[index];
                limbs[index] += carry;
                carry = limbs[index] < previous ? 1u : 0u;
                ++index;
            }
            if (carry != 0u)
            {
                if (used == json_bigint_limbs) return false;
                limbs[used++] = carry;
            }
            return true;
        }
        bool shift_left(uint16_t count) ATHENA_NOEXCEPT
        {
            if (used == 0u || count == 0u) return true;
            const uint16_t words = (uint16_t)(count / 64u);
            const uint16_t remainder = (uint16_t)(count % 64u);
            const uint64_t carry = remainder != 0u ? limbs[used - 1u] >> (64u - remainder) : 0u;
            uint16_t index = used;
            if ((uint32_t)used + words + (remainder != 0u ? 1u : 0u) > json_bigint_limbs)
                return false;
            while (index-- > 0u)
            {
                const uint16_t destination = (uint16_t)(index + words);
                uint64_t value = limbs[index] << remainder;
                if (remainder != 0u && index != 0u)
                    value |= limbs[index - 1u] >> (64u - remainder);
                limbs[destination] = value;
            }
            for (index = 0u; index < words; ++index) limbs[index] = 0u;
            used = (uint16_t)(used + words);
            if (remainder != 0u)
            {
                limbs[used] = carry;
                ++used;
            }
            while (used != 0u && limbs[used - 1u] == 0u) --used;
            return true;
        }
        static int compare(const json_bigint& left, const json_bigint& right) ATHENA_NOEXCEPT
        {
            uint16_t index;
            if (left.used != right.used) return left.used < right.used ? -1 : 1;
            index = left.used;
            while (index-- > 0u)
            {
                if (left.limbs[index] != right.limbs[index])
                    return left.limbs[index] < right.limbs[index] ? -1 : 1;
            }
            return 0;
        }
        void subtract(const json_bigint& other) ATHENA_NOEXCEPT
        {
            uint64_t borrow = 0u;
            uint16_t index;
            for (index = 0u; index < used; ++index)
            {
                const uint64_t right = index < other.used ? other.limbs[index] : 0u;
                const uint64_t previous = limbs[index];
                const uint64_t next = previous - right - borrow;
                borrow = previous < right || (borrow != 0u && previous == right) ? 1u : 0u;
                limbs[index] = next;
            }
            while (used != 0u && limbs[used - 1u] == 0u) --used;
        }
    };

    inline bool json_multiply_pow10(json_bigint& value, uint32_t exponent) ATHENA_NOEXCEPT
    {
        while (exponent-- != 0u)
            if (!value.multiply_small(10u)) return false;
        return true;
    }

    inline int json_compare_shifted(const json_bigint& left, uint16_t left_shift,
        const json_bigint& right, uint16_t right_shift) ATHENA_NOEXCEPT
    {
        json_bigint a = left;
        json_bigint b = right;
        if (!a.shift_left(left_shift) || !b.shift_left(right_shift)) return 0;
        return json_bigint::compare(a, b);
    }

    inline bool json_divide_ratio(const json_bigint& numerator, uint16_t numerator_shift,
        const json_bigint& denominator, uint16_t denominator_shift,
        uint64_t& quotient, bool& round_up, bool sticky) ATHENA_NOEXCEPT
    {
        json_bigint a = numerator;
        json_bigint b = denominator;
        json_bigint remainder;
        uint16_t bit;
        quotient = 0u;
        if (!a.shift_left(numerator_shift) || !b.shift_left(denominator_shift)) return false;
        remainder.clear();
        bit = a.bits();
        while (bit-- > 0u)
        {
            if (!remainder.shift_left(1u)) return false;
            if (a.bit(bit) != 0u && !remainder.add_small(1u)) return false;
            if (json_bigint::compare(remainder, b) >= 0)
            {
                remainder.subtract(b);
                if (bit < 64u) quotient |= (uint64_t)1u << bit;
            }
        }
        round_up = false;
        if (remainder.used != 0u)
        {
            if (!remainder.shift_left(1u)) return false;
            const int comparison = json_bigint::compare(remainder, b);
            round_up = comparison > 0 || (comparison == 0 && (sticky || (quotient & 1u) != 0u));
        }
        else if (sticky)
        {
            round_up = true;
        }
        return true;
    }

    inline double json_double_from_bits(uint64_t bits) ATHENA_NOEXCEPT
    {
        double result;
        memcpy(&result, &bits, sizeof(result));
        return result;
    }

    inline double json_make_double(bool negative, uint16_t exponent, uint64_t fraction) ATHENA_NOEXCEPT
    {
        const uint64_t bits = ((uint64_t)(negative ? 1u : 0u) << 63) |
            ((uint64_t)exponent << 52) | fraction;
        return json_double_from_bits(bits);
    }

    inline double json_fast_double(uint64_t mantissa, int32_t exponent, bool negative) ATHENA_NOEXCEPT
    {
        double result = (double)mantissa;
        if (result == 0.0) return json_make_double(negative, 0u, 0u);
        if (exponent > 308) return json_make_double(negative, 0x7FFu, 0u);
        if (exponent < -400) return json_make_double(negative, 0u, 0u);
        if (exponent < -308)
        {
            const int32_t shift = exponent < -330 ? 22 : -308 - exponent;
            result /= pow(10.0, (double)shift);
            exponent += shift;
        }
        if (exponent > 308) return json_make_double(negative, 0x7FFu, 0u);
        result *= pow(10.0, (double)exponent);
        return negative ? -result : result;
    }

#if ATHENA_JSON_PRECISE_ENABLED
    inline double json_precise_double(const json_bigint& integer, int32_t exponent,
        uint32_t significant_digits, bool sticky, bool negative) ATHENA_NOEXCEPT
    {
        json_bigint numerator = integer;
        json_bigint denominator;
        uint64_t quotient;
        bool round_up;
        int32_t scientific;
        int32_t binary_exponent;
        int32_t shift;
        denominator.clear();
        denominator.add_small(1u);
        if (integer.used == 0u) return json_make_double(negative, 0u, 0u);
        scientific = exponent > 1000000 || exponent < -1000000 ||
            significant_digits > 1000000u ? 1000001 :
            (int32_t)significant_digits + exponent;
        if (scientific > 309) return json_make_double(negative, 0x7FFu, 0u);
        if (scientific < -324) return json_make_double(negative, 0u, 0u);
        if (exponent >= 0)
        {
            if (!json_multiply_pow10(numerator, (uint32_t)exponent))
                return json_make_double(negative, 0x7FFu, 0u);
        }
        else if (!json_multiply_pow10(denominator, (uint32_t)(-exponent)))
        {
            return json_make_double(negative, 0u, 0u);
        }
        binary_exponent = (int32_t)numerator.bits() - (int32_t)denominator.bits();
        if (binary_exponent >= 0)
        {
            if (json_compare_shifted(numerator, 0u, denominator, (uint16_t)binary_exponent) < 0)
                --binary_exponent;
        }
        else if (json_compare_shifted(numerator, (uint16_t)(-binary_exponent), denominator, 0u) < 0)
        {
            --binary_exponent;
        }
        if (binary_exponent > 1023) return json_make_double(negative, 0x7FFu, 0u);
        if (binary_exponent < -1075) return json_make_double(negative, 0u, 0u);
        shift = binary_exponent >= -1022 ? 52 - binary_exponent : 1074;
        if (!json_divide_ratio(numerator, shift > 0 ? (uint16_t)shift : 0u,
            denominator, shift < 0 ? (uint16_t)(-shift) : 0u, quotient, round_up, sticky))
            return json_make_double(negative, 0x7FFu, 0u);
        if (round_up) ++quotient;
        if (binary_exponent >= -1022)
        {
            if (quotient == ((uint64_t)1u << 53))
            {
                quotient >>= 1;
                ++binary_exponent;
            }
            if (binary_exponent > 1023) return json_make_double(negative, 0x7FFu, 0u);
            return json_make_double(negative, (uint16_t)(binary_exponent + 1023),
                quotient - ((uint64_t)1u << 52));
        }
        if (quotient >= ((uint64_t)1u << 52))
            return json_make_double(negative, 1u, 0u);
        return json_make_double(negative, 0u, quotient);
    }
#endif
}

template<class Handler>
class basic_parser
{
public:
    template<class... Args>
    explicit basic_parser(const parse_options& options, Args&&... args) ATHENA_NOEXCEPT
        : h_(std::forward<Args>(args)...), saved_options_(options),
          frames_(inline_frames_), resource_(0),
          frame_capacity_(detail::json_inline_depth), owns_frames_(false), enabled_(true)
    {
        reset();
        prepare_frames(0, 0u);
    }

    template<class... Args>
    basic_parser(const parse_options& options, memory_resource* resource,
        unsigned char* scratch, size_t scratch_size, Args&&... args) ATHENA_NOEXCEPT
        : h_(std::forward<Args>(args)...), saved_options_(options),
          frames_(inline_frames_), resource_(resource),
          frame_capacity_(detail::json_inline_depth), owns_frames_(false), enabled_(true)
    {
        reset();
        prepare_frames(scratch, scratch_size);
    }

    ~basic_parser() ATHENA_NOEXCEPT
    {
        if (owns_frames_ && resource_ != 0)
            resource_->deallocate(frames_, (uint32_t)(opt_.max_depth * sizeof(detail::json_frame)),
                (uint16_t)ATHENA_ALIGNOF(detail::json_frame));
    }

    basic_parser(const basic_parser&) = delete;
    basic_parser& operator=(const basic_parser&) = delete;

    Handler& handler() ATHENA_NOEXCEPT { return h_; }
    const Handler& handler() const ATHENA_NOEXCEPT { return h_; }
    error_code last_error() const ATHENA_NOEXCEPT { return ec_; }
    bool done() const ATHENA_NOEXCEPT { return (flags_ & json_flag_done) != 0u; }
    uint16_t depth() const ATHENA_NOEXCEPT { return depth_; }
    uint16_t frame_capacity() const ATHENA_NOEXCEPT { return frame_capacity_; }
    bool enabled() const ATHENA_NOEXCEPT { return enabled_; }
    void enable(bool enabled) ATHENA_NOEXCEPT
    {
        if (enabled_ == enabled) return;
        reset();
        enabled_ = enabled;
    }
    uint32_t scratch_bytes() const ATHENA_NOEXCEPT
    {
        return (uint32_t)(frame_capacity_ * sizeof(detail::json_frame));
    }

    void reset() ATHENA_NOEXCEPT
    {
        ec_.clear();
        opt_ = saved_options_;
        flags_ = 0u;
        token_ = detail::json_token_none;
        string_state_ = detail::json_string_run;
        number_state_ = detail::json_number_sign;
        literal_kind_ = 0u;
        literal_offset_ = 0u;
        utf8_need_ = 0u;
        utf8_have_ = 0u;
        utf8_first_ = 0u;
        hex_index_ = 0u;
        depth_ = 0u;
        token_total_ = 0u;
        unicode_ = 0u;
        surrogate_ = 0u;
        number_fast_ = 0u;
        number_bias_ = 0;
        number_exponent_ = 0;
        number_digits_ = 0u;
        number_fast_digits_ = 0u;
#if ATHENA_JSON_PRECISE_ENABLED
        number_integer_.clear();
#endif
    }

    void fail(error_code code) ATHENA_NOEXCEPT
    {
        ec_ = code.failed() ? code : error_code(error::incomplete);
        flags_ &= (uint16_t)~json_flag_done;
    }

    size_t write_some(bool more, const char* data, size_t size, error_code& error) ATHENA_NOEXCEPT;
    size_t write(bool more, const char* data, size_t size, error_code& error) ATHENA_NOEXCEPT
    {
        return write_some(more, data, size, error);
    }
    size_t write_some(bool more, string_view input, error_code& error) ATHENA_NOEXCEPT
    {
        return write_some(more, input.data(), input.size(), error);
    }

private:
    enum json_flags : uint16_t
    {
        json_flag_started = 0x001u,
        json_flag_done = 0x002u,
        json_flag_negative = 0x004u,
        json_flag_fraction = 0x008u,
        json_flag_exponent = 0x010u,
        json_flag_exponent_negative = 0x020u,
        json_flag_sticky = 0x040u,
        json_flag_comment_block = 0x080u,
        json_flag_comment_star = 0x100u,
        json_flag_final = 0x200u,
        json_flag_number_overflow = 0x400u,
        json_flag_exponent_overflow = 0x800u,
        json_flag_comment_open = 0x1000u
    };

    Handler h_;
    parse_options saved_options_;
    parse_options opt_;
#if ATHENA_JSON_PRECISE_ENABLED
    detail::json_bigint number_integer_;
#endif
    detail::json_frame inline_frames_[detail::json_inline_depth];
    detail::json_frame* frames_;
    memory_resource* resource_;
    error_code ec_;
    size_t token_total_;
    uint64_t number_fast_;
    int32_t number_bias_;
    int32_t number_exponent_;
    uint32_t number_digits_;
    uint16_t frame_capacity_;
    uint16_t flags_;
    uint16_t depth_;
    uint16_t unicode_;
    uint16_t surrogate_;
    uint8_t number_fast_digits_;
    uint8_t token_;
    uint8_t string_state_;
    uint8_t number_state_;
    uint8_t literal_kind_;
    uint8_t literal_offset_;
    uint8_t utf8_need_;
    uint8_t utf8_have_;
    uint8_t utf8_first_;
    uint8_t hex_index_;
    char utf8_bytes_[4];
    bool owns_frames_;
    bool enabled_;

    void prepare_frames(unsigned char* scratch, size_t size) ATHENA_NOEXCEPT;
    bool set_error(error value) ATHENA_NOEXCEPT;
    bool check_handler(bool result) ATHENA_NOEXCEPT;
    bool begin_document() ATHENA_NOEXCEPT;
    bool finish_document() ATHENA_NOEXCEPT;
    bool finish_scalar() ATHENA_NOEXCEPT;
    bool begin_container(uint8_t c) ATHENA_NOEXCEPT;
    bool end_container(uint8_t c) ATHENA_NOEXCEPT;
    bool begin_value(uint8_t c) ATHENA_NOEXCEPT;
    bool begin_literal(uint8_t c, bool negative) ATHENA_NOEXCEPT;
    bool consume_literal(uint8_t c, bool& complete) ATHENA_NOEXCEPT;
    bool finish_literal() ATHENA_NOEXCEPT;
    bool begin_number(bool negative) ATHENA_NOEXCEPT;
    bool number_digit(uint8_t digit, bool fraction) ATHENA_NOEXCEPT;
    bool consume_number(uint8_t c, bool& accept, bool& consumed) ATHENA_NOEXCEPT;
    bool finish_number(string_view trailing) ATHENA_NOEXCEPT;
    bool emit_string(const char* data, size_t size, bool final) ATHENA_NOEXCEPT;
    bool emit_unicode(uint32_t codepoint) ATHENA_NOEXCEPT;
    bool finish_unicode(bool second) ATHENA_NOEXCEPT;
    bool consume_string(uint8_t c, bool& consumed) ATHENA_NOEXCEPT;
    size_t consume_comment(const char* data, size_t size) ATHENA_NOEXCEPT;
    bool complete_token(string_view trailing) ATHENA_NOEXCEPT;
};

template<class Handler>
void basic_parser<Handler>::prepare_frames(unsigned char* scratch, size_t size) ATHENA_NOEXCEPT
{
    const size_t bytes = opt_.max_depth * sizeof(detail::json_frame);
    if (opt_.max_depth <= detail::json_inline_depth) return;
    frames_ = 0;
    frame_capacity_ = 0u;
    if (opt_.max_depth > 65535u || bytes / sizeof(detail::json_frame) != opt_.max_depth) return;
    if (scratch != 0)
    {
        const uintptr_t alignment = ATHENA_ALIGNOF(detail::json_frame);
        const uintptr_t address = (uintptr_t)scratch;
        const uintptr_t aligned = (address + alignment - 1u) & ~(alignment - 1u);
        if (aligned >= address && aligned - address <= size && bytes <= size - (aligned - address))
        {
            frames_ = (detail::json_frame*)aligned;
            frame_capacity_ = (uint16_t)opt_.max_depth;
            return;
        }
    }
    if (resource_ != 0 && bytes <= 0xFFFFFFFFu)
    {
        frames_ = (detail::json_frame*)resource_->allocate((uint32_t)bytes,
            (uint16_t)ATHENA_ALIGNOF(detail::json_frame));
        if (frames_ != 0)
        {
            frame_capacity_ = (uint16_t)opt_.max_depth;
            owns_frames_ = true;
        }
    }
}

template<class Handler>
bool basic_parser<Handler>::set_error(error value) ATHENA_NOEXCEPT
{
    if (!ec_) ec_ = value;
    flags_ &= (uint16_t)~json_flag_done;
    return false;
}

template<class Handler>
bool basic_parser<Handler>::check_handler(bool result) ATHENA_NOEXCEPT
{
    return result ? true : set_error(ec_ ? error::syntax : error::test_failure);
}

template<class Handler>
bool basic_parser<Handler>::begin_document() ATHENA_NOEXCEPT
{
    if ((flags_ & json_flag_started) != 0u) return true;
    if (!enabled_) return set_error(error::disabled);
    if (opt_.max_depth > detail::json_inline_depth && frames_ == 0)
        return set_error(error::out_of_memory);
    if (!check_handler(h_.on_document_begin(ec_))) return false;
    flags_ |= json_flag_started;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::finish_document() ATHENA_NOEXCEPT
{
    if (!check_handler(h_.on_document_end(ec_))) return false;
    flags_ |= json_flag_done;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::finish_scalar() ATHENA_NOEXCEPT
{
    token_ = detail::json_token_none;
    if (depth_ == 0u) return finish_document();
    if (frames_[depth_ - 1u].phase <= detail::json_array_comma)
        frames_[depth_ - 1u].phase = detail::json_array_comma;
    else
        frames_[depth_ - 1u].phase = detail::json_object_comma;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::begin_value(uint8_t c) ATHENA_NOEXCEPT
{
    (void)c;
    if (depth_ == 0u) return true;
    detail::json_frame& frame = frames_[depth_ - 1u];
    if (frame.phase <= detail::json_array_comma)
    {
        if (frame.phase != detail::json_array_first && frame.phase != detail::json_array_value)
            return set_error(error::syntax);
        if (frame.count >= Handler::max_array_size) return set_error(error::array_too_large);
        ++frame.count;
        return true;
    }
    if (frame.phase != detail::json_object_value) return set_error(error::syntax);
    if (frame.count >= Handler::max_object_size) return set_error(error::object_too_large);
    ++frame.count;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::begin_container(uint8_t c) ATHENA_NOEXCEPT
{
    if (!begin_value(c)) return false;
    if ((size_t)depth_ >= opt_.max_depth || depth_ >= frame_capacity_)
        return set_error(error::too_deep);
    if (c == (uint8_t)'[')
    {
        if (!check_handler(h_.on_array_begin(ec_))) return false;
        frames_[depth_].phase = detail::json_array_first;
    }
    else
    {
        if (!check_handler(h_.on_object_begin(ec_))) return false;
        frames_[depth_].phase = detail::json_object_first;
    }
    frames_[depth_].count = 0u;
    ++depth_;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::end_container(uint8_t c) ATHENA_NOEXCEPT
{
    if (depth_ == 0u) return set_error(error::syntax);
    detail::json_frame& frame = frames_[depth_ - 1u];
    const bool array = frame.phase <= detail::json_array_comma;
    const bool trailing = array ? frame.phase == detail::json_array_value :
        frame.phase == detail::json_object_key;
    const bool allowed = array ? (frame.phase == detail::json_array_first ||
        frame.phase == detail::json_array_comma || trailing) :
        (frame.phase == detail::json_object_first || frame.phase == detail::json_object_comma || trailing);
    if ((array && c != (uint8_t)']') || (!array && c != (uint8_t)'}') || !allowed ||
        (trailing && !opt_.allow_trailing_commas)) return set_error(error::syntax);
    const uint32_t count = frame.count;
    --depth_;
    const bool result = array ? h_.on_array_end(count, ec_) : h_.on_object_end(count, ec_);
    if (!check_handler(result)) return false;
    return finish_scalar();
}

template<class Handler>
bool basic_parser<Handler>::begin_literal(uint8_t c, bool negative) ATHENA_NOEXCEPT
{
    if (!begin_value(c)) return false;
    token_ = detail::json_token_literal;
    literal_offset_ = negative ? 2u : 1u;
    literal_kind_ = c == (uint8_t)'n' ? 0u : c == (uint8_t)'t' ? 1u :
        c == (uint8_t)'f' ? 2u : c == (uint8_t)'I' ? (negative ? 5u : 3u) : 4u;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::consume_literal(uint8_t c, bool& complete) ATHENA_NOEXCEPT
{
    static const char null_text[] = "null";
    static const char true_text[] = "true";
    static const char false_text[] = "false";
    static const char infinity_text[] = "Infinity";
    static const char nan_text[] = "NaN";
    static const char negative_infinity_text[] = "-Infinity";
    const char* text = literal_kind_ == 0u ? null_text : literal_kind_ == 1u ? true_text :
        literal_kind_ == 2u ? false_text : literal_kind_ == 3u ? infinity_text :
        literal_kind_ == 4u ? nan_text : negative_infinity_text;
    const uint8_t size = literal_kind_ == 0u ? 4u : literal_kind_ == 1u ? 4u :
        literal_kind_ == 2u ? 5u : literal_kind_ == 4u ? 3u :
        literal_kind_ == 5u ? 9u : 8u;
    complete = false;
    if (literal_offset_ >= size || c != (uint8_t)text[literal_offset_])
        return set_error(error::syntax);
    ++literal_offset_;
    complete = literal_offset_ == size;
    return true;
}

template<class Handler>
bool basic_parser<Handler>::finish_literal() ATHENA_NOEXCEPT
{
    bool result;
    token_ = detail::json_token_none;
    if (literal_kind_ == 0u) result = h_.on_null(ec_);
    else if (literal_kind_ == 1u) result = h_.on_bool(true, ec_);
    else if (literal_kind_ == 2u) result = h_.on_bool(false, ec_);
    else
    {
        const bool infinity = literal_kind_ != 4u;
        const bool negative = literal_kind_ == 5u;
        const double value = infinity ? detail::json_make_double(negative, 0x7FFu, 0u) :
            detail::json_make_double(false, 0x7FFu, (uint64_t)1u << 51);
        const char* text = literal_kind_ == 3u ? "Infinity" : literal_kind_ == 4u ? "NaN" : "-Infinity";
        const size_t size = literal_kind_ == 3u ? 8u : literal_kind_ == 4u ? 3u : 9u;
        result = h_.on_double(value, string_view(text, size), ec_);
    }
    return check_handler(result) && finish_scalar();
}

template<class Handler>
bool basic_parser<Handler>::begin_number(bool negative) ATHENA_NOEXCEPT
{
    if (!begin_value((uint8_t)'0')) return false;
    token_ = detail::json_token_number;
    number_state_ = negative ? detail::json_number_sign : detail::json_number_integer;
    if (negative) flags_ |= json_flag_negative;
    else flags_ &= (uint16_t)~json_flag_negative;
    number_fast_ = 0u;
    number_bias_ = 0;
    number_exponent_ = 0;
    number_digits_ = 0u;
    number_fast_digits_ = 0u;
    flags_ &= (uint16_t)~(json_flag_fraction | json_flag_exponent |
        json_flag_exponent_negative | json_flag_sticky |
        json_flag_number_overflow | json_flag_exponent_overflow);
#if ATHENA_JSON_PRECISE_ENABLED
    number_integer_.clear();
#endif
    return true;
}

template<class Handler>
bool basic_parser<Handler>::number_digit(uint8_t digit, bool fraction) ATHENA_NOEXCEPT
{
    if (fraction && number_bias_ > -1000000) --number_bias_;
    if (digit != 0u || number_digits_ != 0u)
    {
        if (number_digits_ < 1000000u) ++number_digits_;
        if (number_fast_digits_ < 20u && (flags_ & json_flag_number_overflow) == 0u)
        {
            if (number_fast_ > (UINT64_MAX - digit) / 10u)
                flags_ |= json_flag_number_overflow;
            else
            {
                number_fast_ = number_fast_ * 10u + digit;
                ++number_fast_digits_;
            }
        }
#if ATHENA_JSON_PRECISE_ENABLED
        if (number_digits_ <= detail::json_digit_limit)
        {
            if (!number_integer_.multiply_small(10u) || !number_integer_.add_small(digit))
                return set_error(error::number_too_large);
        }
        else
        {
            if (!fraction && number_bias_ < 1000000) ++number_bias_;
            if (digit != 0u) flags_ |= json_flag_sticky;
        }
#else
        if (number_digits_ > detail::json_digit_limit && digit != 0u)
            flags_ |= json_flag_sticky;
#endif
    }
    return true;
}

template<class Handler>
bool basic_parser<Handler>::consume_number(uint8_t c, bool& accept, bool& consumed) ATHENA_NOEXCEPT
{
    accept = false;
    consumed = false;
    const uint8_t digit = c >= (uint8_t)'0' && c <= (uint8_t)'9' ?
        (uint8_t)(c - (uint8_t)'0') : 0xFFu;
    if (number_state_ == detail::json_number_sign)
    {
        if (c == (uint8_t)'I' && opt_.allow_infinity_and_nan)
        {
            token_ = detail::json_token_literal;
            literal_kind_ = 5u;
            literal_offset_ = 2u;
            consumed = true;
            return true;
        }
        if (digit == 0xFFu) return set_error(error::syntax);
        number_state_ = digit == 0u ? detail::json_number_zero : detail::json_number_integer;
        consumed = true;
        return number_digit(digit, false);
    }
    if ((number_state_ == detail::json_number_exponent ||
        number_state_ == detail::json_number_exponent_sign) && digit == 0xFFu)
    {
        if (number_state_ == detail::json_number_exponent && (c == (uint8_t)'+' || c == (uint8_t)'-'))
        {
            if (c == (uint8_t)'-') flags_ |= json_flag_exponent_negative;
            number_state_ = detail::json_number_exponent_sign;
            consumed = true;
            return true;
        }
        return set_error(error::syntax);
    }
    if (number_state_ == detail::json_number_dot && digit == 0xFFu)
        return set_error(error::syntax);
    if (digit != 0xFFu)
    {
        if (number_state_ == detail::json_number_zero) return set_error(error::syntax);
        if (number_state_ == detail::json_number_dot)
        {
            number_state_ = detail::json_number_fraction;
            flags_ |= json_flag_fraction;
        }
        else if (number_state_ == detail::json_number_exponent ||
            number_state_ == detail::json_number_exponent_sign)
        {
            number_state_ = detail::json_number_exponent_digits;
            number_exponent_ = digit;
            consumed = true;
            return true;
        }
        if (number_state_ == detail::json_number_exponent_digits)
        {
            if (number_exponent_ >= 1000000) flags_ |= json_flag_exponent_overflow;
            else
            {
                number_exponent_ = number_exponent_ * 10 + digit;
                if (number_exponent_ > 1000000)
                {
                    number_exponent_ = 1000000;
                    flags_ |= json_flag_exponent_overflow;
                }
            }
            consumed = true;
            return true;
        }
        consumed = true;
        return number_digit(digit, number_state_ == detail::json_number_fraction);
    }
    if (c == (uint8_t)'.' && (number_state_ == detail::json_number_zero ||
        number_state_ == detail::json_number_integer))
    {
        number_state_ = detail::json_number_dot;
        flags_ |= json_flag_fraction;
        consumed = true;
        return true;
    }
    if ((c == (uint8_t)'e' || c == (uint8_t)'E') &&
        (number_state_ == detail::json_number_zero ||
        number_state_ == detail::json_number_integer ||
        number_state_ == detail::json_number_fraction))
    {
        number_state_ = detail::json_number_exponent;
        flags_ |= json_flag_exponent;
        consumed = true;
        return true;
    }
    if (number_state_ == detail::json_number_zero ||
        number_state_ == detail::json_number_integer ||
        number_state_ == detail::json_number_fraction ||
        number_state_ == detail::json_number_exponent_digits)
    {
        accept = true;
        return true;
    }
    return set_error(error::syntax);
}

template<class Handler>
bool basic_parser<Handler>::finish_number(string_view trailing) ATHENA_NOEXCEPT
{
    const int32_t exponent = (flags_ & json_flag_exponent_negative) != 0u ?
        -number_exponent_ : number_exponent_;
    const int32_t scientific = (int32_t)number_digits_ + number_bias_ + exponent;
    bool result;
    double value;
    token_ = detail::json_token_none;
    if ((flags_ & json_flag_exponent_overflow) != 0u && number_digits_ != 0u &&
        scientific <= 309 && scientific >= -324) return set_error(error::exponent_overflow);
    if (opt_.numbers == number_precision::none)
        return check_handler(h_.on_double(0.0, trailing, ec_)) && finish_scalar();
    if ((flags_ & (json_flag_fraction | json_flag_exponent | json_flag_number_overflow)) == 0u &&
        number_fast_digits_ == number_digits_)
    {
        if ((flags_ & json_flag_negative) != 0u && number_fast_ <= ((uint64_t)1u << 63))
        {
            const int64_t integer = number_fast_ == ((uint64_t)1u << 63) ?
                (-9223372036854775807LL - 1LL) : -(int64_t)number_fast_;
            return check_handler(h_.on_int64(integer, trailing, ec_)) && finish_scalar();
        }
        if ((flags_ & json_flag_negative) == 0u)
        {
            if (number_fast_ <= 9223372036854775807ULL)
                result = h_.on_int64((int64_t)number_fast_, trailing, ec_);
            else
                result = h_.on_uint64(number_fast_, trailing, ec_);
            return check_handler(result) && finish_scalar();
        }
    }
#if ATHENA_JSON_PRECISE_ENABLED
    if (opt_.numbers == number_precision::precise)
        value = detail::json_precise_double(number_integer_, number_bias_ + exponent,
            number_digits_, (flags_ & json_flag_sticky) != 0u,
            (flags_ & json_flag_negative) != 0u);
    else
#endif
    {
        const int32_t fast_exponent = scientific - (int32_t)number_fast_digits_;
        value = detail::json_fast_double(number_fast_, fast_exponent,
            (flags_ & json_flag_negative) != 0u);
    }
    return check_handler(h_.on_double(value, trailing, ec_)) && finish_scalar();
}

template<class Handler>
bool basic_parser<Handler>::emit_string(const char* data, size_t size, bool final) ATHENA_NOEXCEPT
{
    const bool key = token_ == detail::json_token_key;
    const size_t maximum = key ? Handler::max_key_size : Handler::max_string_size;
    if (size > maximum - (token_total_ <= maximum ? token_total_ : maximum))
        return set_error(key ? error::key_too_large : error::string_too_large);
    token_total_ += size;
    const bool result = key ? (final ? h_.on_key(string_view(data, size), token_total_, ec_) :
        h_.on_key_part(string_view(data, size), token_total_, ec_)) :
        (final ? h_.on_string(string_view(data, size), token_total_, ec_) :
        h_.on_string_part(string_view(data, size), token_total_, ec_));
    if (!check_handler(result)) return false;
    if (final)
    {
        token_ = detail::json_token_none;
        if (key)
        {
            if (depth_ == 0u) return set_error(error::syntax);
            frames_[depth_ - 1u].phase = detail::json_object_colon;
        }
        else
            return finish_scalar();
    }
    return true;
}

template<class Handler>
bool basic_parser<Handler>::emit_unicode(uint32_t codepoint) ATHENA_NOEXCEPT
{
    char bytes[4];
    size_t size;
    if (codepoint <= 0x7Fu)
    {
        bytes[0] = (char)codepoint;
        size = 1u;
    }
    else if (codepoint <= 0x7FFu)
    {
        bytes[0] = (char)(0xC0u | (codepoint >> 6));
        bytes[1] = (char)(0x80u | (codepoint & 0x3Fu));
        size = 2u;
    }
    else if (codepoint <= 0xFFFFu)
    {
        bytes[0] = (char)(0xE0u | (codepoint >> 12));
        bytes[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        bytes[2] = (char)(0x80u | (codepoint & 0x3Fu));
        size = 3u;
    }
    else
    {
        bytes[0] = (char)(0xF0u | (codepoint >> 18));
        bytes[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
        bytes[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        bytes[3] = (char)(0x80u | (codepoint & 0x3Fu));
        size = 4u;
    }
    return emit_string(bytes, size, false);
}

template<class Handler>
bool basic_parser<Handler>::finish_unicode(bool second) ATHENA_NOEXCEPT
{
    if (second && unicode_ >= 0xDC00u && unicode_ <= 0xDFFFu)
    {
        const uint32_t codepoint = 0x10000u +
            (((uint32_t)surrogate_ - 0xD800u) << 10) + ((uint32_t)unicode_ - 0xDC00u);
        string_state_ = detail::json_string_run;
        return emit_unicode(codepoint);
    }
    if (second)
    {
        if (!opt_.allow_invalid_utf16) return set_error(error::illegal_trailing_surrogate);
        if (!emit_unicode(0xFFFDu)) return false;
    }
    if (unicode_ >= 0xD800u && unicode_ <= 0xDBFFu)
    {
        surrogate_ = unicode_;
        string_state_ = detail::json_string_surrogate_slash;
        return true;
    }
    string_state_ = detail::json_string_run;
    if (unicode_ >= 0xDC00u && unicode_ <= 0xDFFFu)
    {
        if (!opt_.allow_invalid_utf16) return set_error(error::illegal_leading_surrogate);
        return emit_unicode(0xFFFDu);
    }
    return emit_unicode(unicode_);
}

template<class Handler>
bool basic_parser<Handler>::consume_string(uint8_t c, bool& consumed) ATHENA_NOEXCEPT
{
    consumed = true;
    if (string_state_ == detail::json_string_utf8)
    {
        const bool second = utf8_have_ == 1u;
        const bool range_valid = second && utf8_first_ == 0xE0u ? c >= 0xA0u && c <= 0xBFu :
            second && utf8_first_ == 0xEDu ? c >= 0x80u && c <= 0x9Fu :
            second && utf8_first_ == 0xF0u ? c >= 0x90u && c <= 0xBFu :
            second && utf8_first_ == 0xF4u ? c >= 0x80u && c <= 0x8Fu :
            c >= 0x80u && c <= 0xBFu;
        if (!range_valid) return set_error(error::syntax);
        utf8_bytes_[utf8_have_++] = (char)c;
        if (utf8_have_ == utf8_need_)
        {
            const size_t size = utf8_first_ < 0xE0u ? 2u : utf8_first_ < 0xF0u ? 3u : 4u;
            utf8_need_ = 0u;
            utf8_have_ = 0u;
            string_state_ = detail::json_string_run;
            return emit_string(utf8_bytes_, size, false);
        }
        return true;
    }
    if (string_state_ == detail::json_string_escape)
    {
        if (c == (uint8_t)'u')
        {
            unicode_ = 0u;
            hex_index_ = 0u;
            string_state_ = detail::json_string_hex;
            return true;
        }
        uint8_t value;
        switch (c)
        {
            case (uint8_t)'\"': case (uint8_t)'\\': case (uint8_t)'/': value = c; break;
            case (uint8_t)'b': value = 0x08u; break;
            case (uint8_t)'f': value = 0x0Cu; break;
            case (uint8_t)'n': value = 0x0Au; break;
            case (uint8_t)'r': value = 0x0Du; break;
            case (uint8_t)'t': value = 0x09u; break;
            default: return set_error(error::syntax);
        }
        string_state_ = detail::json_string_run;
        const char byte = (char)value;
        return emit_string(&byte, 1u, false);
    }
    if (string_state_ == detail::json_string_hex ||
        string_state_ == detail::json_string_surrogate_hex)
    {
        const uint8_t digit = c >= (uint8_t)'0' && c <= (uint8_t)'9' ? (uint8_t)(c - '0') :
            c >= (uint8_t)'a' && c <= (uint8_t)'f' ? (uint8_t)(c - 'a' + 10u) :
            c >= (uint8_t)'A' && c <= (uint8_t)'F' ? (uint8_t)(c - 'A' + 10u) : 0xFFu;
        if (digit == 0xFFu) return set_error(error::expected_hex_digit);
        unicode_ = (uint16_t)((unicode_ << 4) | digit);
        ++hex_index_;
        if (hex_index_ == 4u)
            return finish_unicode(string_state_ == detail::json_string_surrogate_hex);
        return true;
    }
    if (string_state_ == detail::json_string_surrogate_slash)
    {
        if (c == (uint8_t)'\\')
        {
            string_state_ = detail::json_string_surrogate_u;
            return true;
        }
        if (!opt_.allow_invalid_utf16) return set_error(error::syntax);
        if (!emit_unicode(0xFFFDu)) return false;
        string_state_ = detail::json_string_run;
        consumed = false;
        return true;
    }
    if (string_state_ == detail::json_string_surrogate_u)
    {
        if (c == (uint8_t)'u')
        {
            unicode_ = 0u;
            hex_index_ = 0u;
            string_state_ = detail::json_string_surrogate_hex;
            return true;
        }
        if (!opt_.allow_invalid_utf16) return set_error(error::syntax);
        if (!emit_unicode(0xFFFDu)) return false;
        string_state_ = detail::json_string_escape;
        consumed = false;
        return true;
    }
    if (c == (uint8_t)'\"') return emit_string("", 0u, true);
    if (c == (uint8_t)'\\')
    {
        string_state_ = detail::json_string_escape;
        return true;
    }
    if (c >= 0x80u && !opt_.allow_invalid_utf8)
    {
        if (c >= 0xC2u && c <= 0xDFu) utf8_need_ = 2u;
        else if (c >= 0xE0u && c <= 0xEFu) utf8_need_ = 3u;
        else if (c >= 0xF0u && c <= 0xF4u) utf8_need_ = 4u;
        else return set_error(error::syntax);
        utf8_first_ = c;
        utf8_bytes_[0] = (char)c;
        utf8_have_ = 1u;
        string_state_ = detail::json_string_utf8;
        return true;
    }
    return set_error(error::syntax);
}

template<class Handler>
size_t basic_parser<Handler>::consume_comment(const char* data, size_t size) ATHENA_NOEXCEPT
{
    if ((flags_ & json_flag_comment_open) != 0u)
    {
        if (size == 0u) return 0u;
        if (data[0] != '/' && data[0] != '*') { set_error(error::syntax); return 0u; }
        if (data[0] == '*') flags_ |= json_flag_comment_block;
        flags_ &= (uint16_t)~json_flag_comment_open;
        return 1u;
    }
    if ((flags_ & json_flag_comment_star) != 0u)
    {
        if (size == 0u) return 0u;
        flags_ &= (uint16_t)~json_flag_comment_star;
        if (data[0] == '/')
        {
            token_ = detail::json_token_none;
            check_handler(h_.on_comment(string_view(data, 0u), ec_));
            return 1u;
        }
        const char star = '*';
        check_handler(h_.on_comment_part(string_view(&star, 1u), ec_));
        return 0u;
    }
    if (size != 0u && (flags_ & json_flag_comment_block) == 0u &&
        (data[0] == '\r' || data[0] == '\n'))
    {
        token_ = detail::json_token_none;
        check_handler(h_.on_comment(string_view(data, 0u), ec_));
        return 0u;
    }
    size_t count = 0u;
    while (count < size)
    {
        const char c = data[count];
        if ((flags_ & json_flag_comment_block) != 0u)
        {
            if (c == '*') break;
        }
        else if (c == '\r' || c == '\n') break;
        ++count;
    }
    if (count != 0u)
    {
        check_handler(h_.on_comment_part(string_view(data, count), ec_));
        return count;
    }
    if (size != 0u && (flags_ & json_flag_comment_block) != 0u && data[0] == '*')
    {
        flags_ |= json_flag_comment_star;
        return 1u;
    }
    return 0u;
}

template<class Handler>
bool basic_parser<Handler>::complete_token(string_view trailing) ATHENA_NOEXCEPT
{
    if (token_ == detail::json_token_number)
    {
        if (number_state_ != detail::json_number_zero &&
            number_state_ != detail::json_number_integer &&
            number_state_ != detail::json_number_fraction &&
            number_state_ != detail::json_number_exponent_digits)
            return set_error(error::syntax);
        return finish_number(trailing);
    }
    if (token_ == detail::json_token_comment &&
        (flags_ & (json_flag_comment_open | json_flag_comment_block | json_flag_comment_star)) == 0u)
    {
        token_ = detail::json_token_none;
        return check_handler(h_.on_comment(trailing, ec_));
    }
    return token_ == detail::json_token_none ? true : set_error(error::incomplete);
}

template<class Handler>
size_t basic_parser<Handler>::write_some(bool more, const char* data, size_t size,
    error_code& error) ATHENA_NOEXCEPT
{
    size_t index = 0u;
    error.clear();
    if (ec_) { error = ec_; return 0u; }
    if (data == 0 && size != 0u)
    {
        error = error_code(json::error::input_error);
        ec_ = error;
        return 0u;
    }
    if (!begin_document()) { error = ec_; return 0u; }
    if (more) flags_ &= (uint16_t)~json_flag_final;
    else flags_ |= json_flag_final;
    while (index < size)
    {
        const uint8_t current = (uint8_t)data[index];
        if (token_ == detail::json_token_comment)
        {
            const size_t used = consume_comment(data + index, size - index);
            index += used;
            if (ec_) break;
            continue;
        }
        if (done())
        {
            if (current == (uint8_t)' ' || current == (uint8_t)'\t' ||
                current == (uint8_t)'\r' || current == (uint8_t)'\n')
            {
                ++index;
                continue;
            }
            if (current == (uint8_t)'/' && opt_.allow_comments)
            {
                token_ = detail::json_token_comment;
                flags_ |= json_flag_comment_open;
                flags_ &= (uint16_t)~(json_flag_comment_block | json_flag_comment_star);
                ++index;
                continue;
            }
            break;
        }
        if (token_ == detail::json_token_literal)
        {
            bool complete;
            if (!consume_literal(current, complete)) break;
            ++index;
            if (complete && !finish_literal()) break;
            continue;
        }
        if (token_ == detail::json_token_number)
        {
            const size_t start = index;
            bool accept = false;
            while (index < size && !accept)
            {
                bool consumed;
                if (!consume_number((uint8_t)data[index], accept, consumed)) break;
                if (consumed) ++index;
                if (token_ != detail::json_token_number) break;
            }
            if (ec_) break;
            if (token_ != detail::json_token_number) continue;
            if (accept)
            {
                if (!finish_number(string_view(data + start, index - start))) break;
                continue;
            }
            if (more)
            {
                if (index != start)
                    check_handler(h_.on_number_part(string_view(data + start, index - start), ec_));
            }
            else if (number_state_ != detail::json_number_zero &&
                number_state_ != detail::json_number_integer &&
                number_state_ != detail::json_number_fraction &&
                number_state_ != detail::json_number_exponent_digits)
            {
                set_error(error::syntax);
                break;
            }
            else if (!finish_number(string_view(data + start, index - start))) break;
            break;
        }
        if (token_ == detail::json_token_string || token_ == detail::json_token_key)
        {
            const size_t start = index;
            while (index < size && string_state_ == detail::json_string_run)
            {
                const uint8_t c = (uint8_t)data[index];
                if (c == (uint8_t)'\"' || c == (uint8_t)'\\' ||
                    (c >= 0x80u && !opt_.allow_invalid_utf8)) break;
                if (c < 0x20u) { set_error(error::syntax); break; }
                ++index;
            }
            if (index != start && !emit_string(data + start, index - start, false)) break;
            if (ec_ || index == size) break;
            bool consumed;
            if (!consume_string((uint8_t)data[index], consumed)) break;
            if (consumed) ++index;
            continue;
        }

        if (current == (uint8_t)' ' || current == (uint8_t)'\t' ||
            current == (uint8_t)'\r' || current == (uint8_t)'\n')
        {
            ++index;
            continue;
        }
        if (current == (uint8_t)'/' && opt_.allow_comments)
        {
            token_ = detail::json_token_comment;
            flags_ |= json_flag_comment_open;
            flags_ &= (uint16_t)~(json_flag_comment_block | json_flag_comment_star);
            ++index;
            continue;
        }
        const uint8_t c = (uint8_t)data[index];
        bool value_expected = depth_ == 0u;
        if (depth_ != 0u)
        {
            const uint8_t phase = frames_[depth_ - 1u].phase;
            if (phase == detail::json_array_comma || phase == detail::json_object_comma)
            {
                if (c == (uint8_t)',')
                {
                    frames_[depth_ - 1u].phase = phase == detail::json_array_comma ?
                        detail::json_array_value : detail::json_object_key;
                    ++index;
                }
                else if (!end_container(c)) break;
                else ++index;
                continue;
            }
            if (phase == detail::json_object_colon)
            {
                if (c != (uint8_t)':') { set_error(error::syntax); break; }
                frames_[depth_ - 1u].phase = detail::json_object_value;
                ++index;
                continue;
            }
            if (phase == detail::json_object_first || phase == detail::json_object_key)
            {
                if (c == (uint8_t)'}')
                {
                    if (!end_container(c)) break;
                    ++index;
                    continue;
                }
                if (c != (uint8_t)'\"') { set_error(error::syntax); break; }
                token_ = detail::json_token_key;
                token_total_ = 0u;
                string_state_ = detail::json_string_run;
                ++index;
                continue;
            }
            value_expected = phase == detail::json_array_first ||
                phase == detail::json_array_value || phase == detail::json_object_value;
            if ((phase == detail::json_array_first || phase == detail::json_array_value) &&
                c == (uint8_t)']')
            {
                if (!end_container(c)) break;
                ++index;
                continue;
            }
        }
        if (!value_expected) { set_error(error::syntax); break; }
        if (c == (uint8_t)'[' || c == (uint8_t)'{')
        {
            if (!begin_container(c)) break;
            ++index;
        }
        else if (c == (uint8_t)'\"')
        {
            if (!begin_value(c)) break;
            token_ = detail::json_token_string;
            token_total_ = 0u;
            string_state_ = detail::json_string_run;
            ++index;
        }
        else if (c == (uint8_t)'n' || c == (uint8_t)'t' || c == (uint8_t)'f' ||
            ((c == (uint8_t)'I' || c == (uint8_t)'N') && opt_.allow_infinity_and_nan))
        {
            if (!begin_literal(c, false)) break;
            ++index;
        }
        else if (c == (uint8_t)'-' || (c >= (uint8_t)'0' && c <= (uint8_t)'9'))
        {
            if (!begin_number(c == (uint8_t)'-')) break;
            ++index;
            if (c != (uint8_t)'-')
            {
                const uint8_t digit = (uint8_t)(c - (uint8_t)'0');
                if (digit == 0u) number_state_ = detail::json_number_zero;
                if (!number_digit(digit, false)) break;
            }
        }
        else
        {
            set_error(error::syntax);
            break;
        }
    }
    if (!more && !ec_)
    {
        if (!complete_token(string_view()) || !done())
        {
            if (!ec_) set_error(error::incomplete);
        }
    }
    error = ec_;
    return index;
}

enum class kind : uint8_t
{
    null = 0,
    bool_ = 1,
    boolean = bool_,
    int64 = 2,
    uint64 = 3,
    double_ = 4,
    string = 5,
    array = 6,
    object = 7
};

class value;
class array;
class object;
class stream_parser;
class serializer;

namespace detail
{
    enum : uint32_t { json_invalid_index = 0xFFFFFFFFu, json_superseded = 1u };

    struct json_node
    {
        uint64_t scalar;
        uint32_t key_offset;
        uint32_t key_size;
        uint32_t text_offset;
        uint32_t text_size;
        uint32_t first_child;
        uint32_t last_child;
        uint32_t next_sibling;
        uint32_t parent;
        uint32_t count;
        uint8_t type;
        uint8_t flags;
        uint16_t reserved;
    };

    struct json_document
    {
        memory_resource* resource;
        json_node* nodes;
        char* chars;
        uint32_t node_count;
        uint32_t node_capacity;
        uint32_t char_count;
        uint32_t char_capacity;
        uint32_t references;
        uint8_t growth;

        explicit json_document(memory_resource* memory) ATHENA_NOEXCEPT
            : resource(memory), nodes(0), chars(0), node_count(0u), node_capacity(0u),
              char_count(0u), char_capacity(0u), references(1u), growth(0u) {}
    };

    inline bool json_fail(error_code& ec, error value) ATHENA_NOEXCEPT
    {
        ec = value;
        return false;
    }

    inline json_document* json_create_document(memory_resource* resource, error_code& ec) ATHENA_NOEXCEPT
    {
        if (resource == 0)
        {
            json_fail(ec, error::out_of_memory);
            return 0;
        }
        void* memory = resource->allocate((uint32_t)sizeof(json_document),
            (uint16_t)ATHENA_ALIGNOF(json_document));
        if (memory == 0)
        {
            json_fail(ec, error::out_of_memory);
            return 0;
        }
        return new (memory) json_document(resource);
    }

    inline void json_destroy_document(json_document* document) ATHENA_NOEXCEPT
    {
        if (document == 0) return;
        memory_resource* resource = document->resource;
        if (document->nodes != 0)
            resource->deallocate(document->nodes, document->node_capacity * (uint32_t)sizeof(json_node),
                (uint16_t)ATHENA_ALIGNOF(json_node));
        if (document->chars != 0)
            resource->deallocate(document->chars, document->char_capacity, 1u);
        resource->deallocate(document, (uint32_t)sizeof(json_document),
            (uint16_t)ATHENA_ALIGNOF(json_document));
    }

    inline void json_acquire_document(json_document* document) ATHENA_NOEXCEPT
    {
        if (document != 0)
        {
            ATHENA_ASSERT(document->references != 0xFFFFFFFFu);
            ++document->references;
        }
    }

    inline void json_release_document(json_document* document) ATHENA_NOEXCEPT
    {
        if (document != 0 && --document->references == 0u) json_destroy_document(document);
    }

    template<class T>
    bool json_reserve_array(memory_resource* resource, T*& data, uint32_t& capacity,
        uint32_t used, uint32_t needed, uint32_t minimum, bool growth, error_code& ec) ATHENA_NOEXCEPT
    {
        if (needed <= capacity) return true;
        if (resource == 0 || (capacity != 0u && !growth))
            return json_fail(ec, error::out_of_memory);
        const uint32_t maximum = 0xFFFFFFFFu / (uint32_t)sizeof(T);
        if (needed > maximum) return json_fail(ec, error::out_of_memory);
        uint32_t next = capacity == 0u ? minimum : capacity;
        if (next < needed)
        {
            if (capacity == 0u) next = needed;
            while (next < needed)
            {
                if (next > maximum / 2u) { next = needed; break; }
                next *= 2u;
            }
        }
        T* replacement = (T*)resource->allocate(next * (uint32_t)sizeof(T),
            (uint16_t)ATHENA_ALIGNOF(T));
        if (replacement == 0) return json_fail(ec, error::out_of_memory);
        if (used != 0u) memcpy(replacement, data, used * (uint32_t)sizeof(T));
        if (data != 0)
            resource->deallocate(data, capacity * (uint32_t)sizeof(T), (uint16_t)ATHENA_ALIGNOF(T));
        data = replacement;
        capacity = next;
        return true;
    }

    inline bool json_reserve_nodes(json_document* document, uint32_t needed, error_code& ec) ATHENA_NOEXCEPT
    {
        const bool growth = document->growth != 0u && ATHENA_REALLOCATION_ENABLED != 0;
        return json_reserve_array(document->resource, document->nodes, document->node_capacity,
            document->node_count, needed, 32u, growth, ec);
    }

    inline bool json_reserve_chars(json_document* document, uint32_t needed, error_code& ec) ATHENA_NOEXCEPT
    {
        const bool growth = document->growth != 0u && ATHENA_REALLOCATION_ENABLED != 0;
        return json_reserve_array(document->resource, document->chars, document->char_capacity,
            document->char_count, needed, 256u, growth, ec);
    }

    inline uint32_t json_add_node(json_document* document, kind type, uint32_t parent,
        error_code& ec) ATHENA_NOEXCEPT
    {
        if (document == 0 || document->node_count == 0xFFFFFFFFu ||
            !json_reserve_nodes(document, document->node_count + 1u, ec))
        {
            json_fail(ec, error::out_of_memory);
            return json_invalid_index;
        }
        const uint32_t index = document->node_count++;
        json_node& node = document->nodes[index];
        memset(&node, 0, sizeof(node));
        node.type = (uint8_t)type;
        node.parent = parent;
        node.next_sibling = json_invalid_index;
        node.first_child = json_invalid_index;
        node.last_child = json_invalid_index;
        if (parent != json_invalid_index)
        {
            json_node& container = document->nodes[parent];
            if (container.first_child == json_invalid_index) container.first_child = index;
            else document->nodes[container.last_child].next_sibling = index;
            container.last_child = index;
            ++container.count;
        }
        return index;
    }

    inline uint32_t json_append_text(json_document* document, const char* data,
        size_t size, error_code& ec) ATHENA_NOEXCEPT
    {
        if (size > 0xFFFFFFFFu - document->char_count ||
            !json_reserve_chars(document, document->char_count + (uint32_t)size, ec))
        {
            json_fail(ec, error::out_of_memory);
            return 0u;
        }
        const uint32_t offset = document->char_count;
        if (size != 0u) memcpy(document->chars + offset, data, size);
        document->char_count += (uint32_t)size;
        return offset;
    }

    inline const json_node& json_node_at(const json_document* document, uint32_t index) ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(document != 0 && index < document->node_count);
        return document->nodes[index];
    }

    inline string_view json_key(const json_document* document, const json_node& node) ATHENA_NOEXCEPT
    {
        return node.key_size == 0u ? string_view("", 0u) :
            string_view(document->chars + node.key_offset, node.key_size);
    }

    inline uint32_t json_visible_child(const json_document* document, uint32_t index) ATHENA_NOEXCEPT
    {
        while (index != json_invalid_index && (json_node_at(document, index).flags & json_superseded) != 0u)
            index = json_node_at(document, index).next_sibling;
        return index;
    }

    struct json_access;
}

class value
{
public:
    value() ATHENA_NOEXCEPT : document_(0), index_(detail::json_invalid_index) {}
    value(const value& other) ATHENA_NOEXCEPT : document_(other.document_), index_(other.index_)
    {
        detail::json_acquire_document(document_);
    }
    value(value&& other) ATHENA_NOEXCEPT : document_(other.document_), index_(other.index_)
    {
        other.document_ = 0;
        other.index_ = detail::json_invalid_index;
    }
    value& operator=(const value& other) ATHENA_NOEXCEPT
    {
        if (this != &other)
        {
            detail::json_acquire_document(other.document_);
            detail::json_release_document(document_);
            document_ = other.document_;
            index_ = other.index_;
        }
        return *this;
    }
    value& operator=(value&& other) ATHENA_NOEXCEPT
    {
        if (this != &other)
        {
            detail::json_release_document(document_);
            document_ = other.document_;
            index_ = other.index_;
            other.document_ = 0;
            other.index_ = detail::json_invalid_index;
        }
        return *this;
    }
    ~value() ATHENA_NOEXCEPT { detail::json_release_document(document_); }

    json::kind type() const ATHENA_NOEXCEPT
    {
        return document_ == 0 ? json::kind::null : (json::kind)detail::json_node_at(document_, index_).type;
    }
    bool is_null() const ATHENA_NOEXCEPT { return type() == json::kind::null; }
    json::kind kind() const ATHENA_NOEXCEPT { return type(); }
    bool is_bool() const ATHENA_NOEXCEPT { return type() == json::kind::bool_; }
    bool is_int64() const ATHENA_NOEXCEPT { return type() == json::kind::int64; }
    bool is_uint64() const ATHENA_NOEXCEPT { return type() == json::kind::uint64; }
    bool is_double() const ATHENA_NOEXCEPT { return type() == json::kind::double_; }
    bool is_string() const ATHENA_NOEXCEPT { return type() == json::kind::string; }
    bool is_array() const ATHENA_NOEXCEPT { return type() == json::kind::array; }
    bool is_object() const ATHENA_NOEXCEPT { return type() == json::kind::object; }
    bool is_number() const ATHENA_NOEXCEPT { return is_int64() || is_uint64() || is_double(); }
    bool as_bool() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(is_bool());
        return detail::json_node_at(document_, index_).scalar != 0u;
    }
    int64_t as_int64() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(is_int64());
        int64_t result;
        const uint64_t bits = detail::json_node_at(document_, index_).scalar;
        memcpy(&result, &bits, sizeof(result));
        return result;
    }
    uint64_t as_uint64() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(is_uint64());
        return detail::json_node_at(document_, index_).scalar;
    }
    double as_double() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(is_double());
        double result;
        const uint64_t bits = detail::json_node_at(document_, index_).scalar;
        memcpy(&result, &bits, sizeof(result));
        return result;
    }
    string_view as_string() const ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(is_string());
        const detail::json_node& node = detail::json_node_at(document_, index_);
        return node.text_size == 0u ? string_view("", 0u) :
            string_view(document_->chars + node.text_offset, node.text_size);
    }
    array as_array() const ATHENA_NOEXCEPT;
    object as_object() const ATHENA_NOEXCEPT;
    value try_at(size_t index, error_code& ec) const ATHENA_NOEXCEPT;
    value try_at(string_view key, error_code& ec) const ATHENA_NOEXCEPT;
    value operator[](size_t index) const ATHENA_NOEXCEPT
    {
        error_code ec;
        return try_at(index, ec);
    }
    value operator[](string_view key) const ATHENA_NOEXCEPT
    {
        error_code ec;
        return try_at(key, ec);
    }
    memory_resource* resource() const ATHENA_NOEXCEPT
    {
        return document_ != 0 ? document_->resource : 0;
    }

private:
    value(detail::json_document* document, uint32_t index, bool acquire) ATHENA_NOEXCEPT
        : document_(document), index_(index)
    {
        if (acquire) detail::json_acquire_document(document_);
    }
    detail::json_document* document_;
    uint32_t index_;
    friend struct detail::json_access;
};

namespace detail
{
    struct json_access
    {
        static value make(json_document* document, uint32_t index) ATHENA_NOEXCEPT
        {
            return value(document, index, true);
        }
        static value own(json_document* document, uint32_t index) ATHENA_NOEXCEPT
        {
            return value(document, index, false);
        }
        static json_document* document(const value& value) ATHENA_NOEXCEPT { return value.document_; }
        static uint32_t index(const value& value) ATHENA_NOEXCEPT { return value.index_; }
    };
}

class key_value_pair
{
public:
    key_value_pair(string_view key, const json::value& value) ATHENA_NOEXCEPT
        : key_(key), value_(value) {}
    string_view key() const ATHENA_NOEXCEPT { return key_; }
    const json::value& value() const ATHENA_NOEXCEPT { return value_; }
private:
    string_view key_;
    json::value value_;
};

class array
{
public:
    class const_iterator
    {
    public:
        typedef json::value value_type;
        const_iterator() ATHENA_NOEXCEPT : document_(0), index_(detail::json_invalid_index) {}
        const_iterator(const detail::json_document* document, uint32_t index) ATHENA_NOEXCEPT
            : document_(document), index_(index) {}
        json::value operator*() const ATHENA_NOEXCEPT
        {
            return detail::json_access::make((detail::json_document*)document_, index_);
        }
        const_iterator& operator++() ATHENA_NOEXCEPT
        {
            if (index_ != detail::json_invalid_index)
                index_ = detail::json_node_at(document_, index_).next_sibling;
            return *this;
        }
        bool operator==(const const_iterator& other) const ATHENA_NOEXCEPT
        {
            return document_ == other.document_ && index_ == other.index_;
        }
        bool operator!=(const const_iterator& other) const ATHENA_NOEXCEPT { return !(*this == other); }
    private:
        const detail::json_document* document_;
        uint32_t index_;
    };
    typedef const_iterator iterator;

    array() ATHENA_NOEXCEPT {}
    explicit array(const json::value& root) ATHENA_NOEXCEPT : root_(root)
    {
        ATHENA_ASSERT(root_.is_array());
    }
    size_t size() const ATHENA_NOEXCEPT
    {
        return root_.is_array() ? detail::json_node_at(detail::json_access::document(root_),
            detail::json_access::index(root_)).count : 0u;
    }
    bool empty() const ATHENA_NOEXCEPT { return size() == 0u; }
    const_iterator begin() const ATHENA_NOEXCEPT
    {
        if (!root_.is_array()) return const_iterator();
        const detail::json_document* document = detail::json_access::document(root_);
        return const_iterator(document, detail::json_node_at(document,
            detail::json_access::index(root_)).first_child);
    }
    const_iterator end() const ATHENA_NOEXCEPT
    {
        return const_iterator(root_.is_array() ? detail::json_access::document(root_) : 0,
            detail::json_invalid_index);
    }
    json::value at(size_t position, error_code& ec) const ATHENA_NOEXCEPT
    {
        ec.clear();
        if (position >= size())
        {
            detail::json_fail(ec, error::out_of_range);
            return json::value();
        }
        const_iterator iterator = begin();
        while (position-- != 0u) ++iterator;
        return *iterator;
    }
    json::value operator[](size_t position) const ATHENA_NOEXCEPT
    {
        error_code ec;
        return at(position, ec);
    }
private:
    json::value root_;
};

class object
{
public:
    class const_iterator
    {
    public:
        typedef json::key_value_pair value_type;
        const_iterator() ATHENA_NOEXCEPT : document_(0), index_(detail::json_invalid_index) {}
        const_iterator(const detail::json_document* document, uint32_t index) ATHENA_NOEXCEPT
            : document_(document), index_(index) {}
        json::key_value_pair operator*() const ATHENA_NOEXCEPT
        {
            const detail::json_node& node = detail::json_node_at(document_, index_);
            return json::key_value_pair(detail::json_key(document_, node),
                detail::json_access::make((detail::json_document*)document_, index_));
        }
        const_iterator& operator++() ATHENA_NOEXCEPT
        {
            if (index_ != detail::json_invalid_index)
                index_ = detail::json_visible_child(document_,
                    detail::json_node_at(document_, index_).next_sibling);
            return *this;
        }
        bool operator==(const const_iterator& other) const ATHENA_NOEXCEPT
        {
            return document_ == other.document_ && index_ == other.index_;
        }
        bool operator!=(const const_iterator& other) const ATHENA_NOEXCEPT { return !(*this == other); }
    private:
        const detail::json_document* document_;
        uint32_t index_;
    };
    typedef const_iterator iterator;

    object() ATHENA_NOEXCEPT {}
    explicit object(const json::value& root) ATHENA_NOEXCEPT : root_(root)
    {
        ATHENA_ASSERT(root_.is_object());
    }
    size_t size() const ATHENA_NOEXCEPT
    {
        return root_.is_object() ? detail::json_node_at(detail::json_access::document(root_),
            detail::json_access::index(root_)).count : 0u;
    }
    bool empty() const ATHENA_NOEXCEPT { return size() == 0u; }
    const_iterator begin() const ATHENA_NOEXCEPT
    {
        if (!root_.is_object()) return const_iterator();
        const detail::json_document* document = detail::json_access::document(root_);
        const uint32_t first = detail::json_node_at(document,
            detail::json_access::index(root_)).first_child;
        return const_iterator(document, detail::json_visible_child(document, first));
    }
    const_iterator end() const ATHENA_NOEXCEPT
    {
        return const_iterator(root_.is_object() ? detail::json_access::document(root_) : 0,
            detail::json_invalid_index);
    }
    const_iterator find(string_view key) const ATHENA_NOEXCEPT
    {
        const_iterator iterator = begin();
        const_iterator last = end();
        for (; iterator != last; ++iterator)
        {
            const json::key_value_pair pair = *iterator;
            const string_view candidate = pair.key();
            if (candidate.size() == key.size() &&
                (key.size() == 0u || memcmp(candidate.data(), key.data(), key.size()) == 0))
                break;
        }
        return iterator;
    }
    json::value at(string_view key, error_code& ec) const ATHENA_NOEXCEPT
    {
        ec.clear();
        const_iterator iterator = find(key);
        if (iterator == end())
        {
            detail::json_fail(ec, error::out_of_range);
            return json::value();
        }
        return (*iterator).value();
    }
private:
    json::value root_;
};

inline array value::as_array() const ATHENA_NOEXCEPT
{
    ATHENA_ASSERT(is_array());
    return array(*this);
}

inline object value::as_object() const ATHENA_NOEXCEPT
{
    ATHENA_ASSERT(is_object());
    return object(*this);
}

inline value value::try_at(size_t index, error_code& ec) const ATHENA_NOEXCEPT
{
    if (!is_array())
    {
        ec = error::out_of_range;
        return value();
    }
    return as_array().at(index, ec);
}

inline value value::try_at(string_view key, error_code& ec) const ATHENA_NOEXCEPT
{
    if (!is_object())
    {
        ec = error::out_of_range;
        return value();
    }
    return as_object().at(key, ec);
}

namespace detail
{
    class dom_handler
    {
    public:
        enum : uint32_t
        {
            max_array_size = 0xFFFFFFFFu,
            max_object_size = 0xFFFFFFFFu,
            max_string_size = 0xFFFFFFFFu,
            max_key_size = 0xFFFFFFFFu
        };

        explicit dom_handler(memory_resource* resource = 0) ATHENA_NOEXCEPT
            : document_(0), current_parent_(json_invalid_index), active_string_(json_invalid_index),
              pending_key_offset_(0u), pending_key_size_(0u),
              growth_(ATHENA_REALLOCATION_ENABLED != 0 ? 1u : 0u)
        {
            reset(resource);
        }
        ~dom_handler() ATHENA_NOEXCEPT { json_release_document(document_); }

        void reset(memory_resource* resource) ATHENA_NOEXCEPT
        {
            json_release_document(document_);
            document_ = 0;
            initial_error_.clear();
            if (resource != 0)
            {
                document_ = json_create_document(resource, initial_error_);
                if (document_ != 0) document_->growth = growth_;
            }
            else
                initial_error_ = error::out_of_memory;
            current_parent_ = json_invalid_index;
            active_string_ = json_invalid_index;
            pending_key_offset_ = 0u;
            pending_key_size_ = 0u;
        }
        value release_value() ATHENA_NOEXCEPT
        {
            json_document* document = document_;
            document_ = 0;
            return json_access::own(document, 0u);
        }
        json_document* document() ATHENA_NOEXCEPT { return document_; }
        void set_growth(bool enabled) ATHENA_NOEXCEPT
        {
            growth_ = enabled ? 1u : 0u;
            if (document_ != 0) document_->growth = growth_;
        }
        bool reserve(uint32_t nodes, uint32_t chars, error_code& ec) ATHENA_NOEXCEPT
        {
            ec.clear();
            if (document_ == 0) return json_fail(ec, error::out_of_memory);
            return json_reserve_nodes(document_, nodes, ec) && json_reserve_chars(document_, chars, ec);
        }
        bool on_document_begin(error_code& ec) ATHENA_NOEXCEPT
        {
            current_parent_ = json_invalid_index;
            active_string_ = json_invalid_index;
            pending_key_size_ = 0u;
            if (document_ == 0)
            {
                ec = initial_error_.failed() ? initial_error_ : error_code(error::out_of_memory);
                return false;
            }
            document_->node_count = 0u;
            document_->char_count = 0u;
            return true;
        }
        bool on_document_end(error_code& ec) ATHENA_NOEXCEPT
        {
            if (document_ != 0 && document_->node_count != 0u) return true;
            return json_fail(ec, error::invalid_state);
        }
        bool on_array_begin(error_code& ec) ATHENA_NOEXCEPT
        {
            const uint32_t index = json_add_node(document_, kind::array, current_parent_, ec);
            if (index == json_invalid_index) return false;
            assign_key(index);
            current_parent_ = index;
            return true;
        }
        bool on_array_end(size_t, error_code& ec) ATHENA_NOEXCEPT { return end_container(kind::array, ec); }
        bool on_object_begin(error_code& ec) ATHENA_NOEXCEPT
        {
            const uint32_t index = json_add_node(document_, kind::object, current_parent_, ec);
            if (index == json_invalid_index) return false;
            assign_key(index);
            current_parent_ = index;
            return true;
        }
        bool on_object_end(size_t, error_code& ec) ATHENA_NOEXCEPT { return end_container(kind::object, ec); }
        bool on_key_part(string_view value, size_t total, error_code& ec) ATHENA_NOEXCEPT
        {
            if (document_ == 0) return json_fail(ec, error::out_of_memory);
            if (value.size() == total)
            {
                pending_key_offset_ = document_->char_count;
                pending_key_size_ = 0u;
            }
            json_append_text(document_, value.data(), value.size(), ec);
            if (ec) return false;
            pending_key_size_ += (uint32_t)value.size();
            return true;
        }
        bool on_key(string_view value, size_t total, error_code& ec) ATHENA_NOEXCEPT
        {
            if (!on_key_part(value, total, ec)) return false;
            if (current_parent_ == json_invalid_index ||
                json_node_at(document_, current_parent_).type != (uint8_t)kind::object)
                return json_fail(ec, error::syntax);
            json_node& parent = document_->nodes[current_parent_];
            uint32_t child = parent.first_child;
            while (child != json_invalid_index)
            {
                json_node& node = document_->nodes[child];
                if ((node.flags & json_superseded) == 0u && node.key_size == pending_key_size_)
                {
                    const string_view key = json_key(document_, node);
                    if (pending_key_size_ == 0u || memcmp(key.data(),
                        document_->chars + pending_key_offset_, pending_key_size_) == 0)
                    {
                        node.flags |= json_superseded;
                        if (parent.count != 0u) --parent.count;
                    }
                }
                child = node.next_sibling;
            }
            return true;
        }
        bool on_string_part(string_view value, size_t total, error_code& ec) ATHENA_NOEXCEPT
        {
            if (document_ == 0) return json_fail(ec, error::out_of_memory);
            if (value.size() == total)
            {
                active_string_ = json_add_node(document_, kind::string, current_parent_, ec);
                if (active_string_ == json_invalid_index) return false;
                json_node& node = document_->nodes[active_string_];
                node.text_offset = document_->char_count;
                node.text_size = 0u;
                assign_key(active_string_);
            }
            if (active_string_ == json_invalid_index) return json_fail(ec, error::invalid_state);
            json_append_text(document_, value.data(), value.size(), ec);
            if (ec) return false;
            document_->nodes[active_string_].text_size += (uint32_t)value.size();
            return true;
        }
        bool on_string(string_view value, size_t total, error_code& ec) ATHENA_NOEXCEPT
        {
            if (!on_string_part(value, total, ec)) return false;
            active_string_ = json_invalid_index;
            return true;
        }
        bool on_number_part(string_view, error_code&) ATHENA_NOEXCEPT { return true; }
        bool on_int64(int64_t value, string_view, error_code& ec) ATHENA_NOEXCEPT
        {
            uint64_t bits;
            memcpy(&bits, &value, sizeof(bits));
            return scalar(kind::int64, bits, ec);
        }
        bool on_uint64(uint64_t value, string_view, error_code& ec) ATHENA_NOEXCEPT
        {
            return scalar(kind::uint64, value, ec);
        }
        bool on_double(double value, string_view, error_code& ec) ATHENA_NOEXCEPT
        {
            uint64_t bits;
            memcpy(&bits, &value, sizeof(bits));
            return scalar(kind::double_, bits, ec);
        }
        bool on_bool(bool value, error_code& ec) ATHENA_NOEXCEPT
        {
            return scalar(kind::bool_, value ? 1u : 0u, ec);
        }
        bool on_null(error_code& ec) ATHENA_NOEXCEPT { return scalar(kind::null, 0u, ec); }
        bool on_comment_part(string_view, error_code&) ATHENA_NOEXCEPT { return true; }
        bool on_comment(string_view, error_code&) ATHENA_NOEXCEPT { return true; }

    private:
        json_document* document_;
        error_code initial_error_;
        uint32_t current_parent_;
        uint32_t active_string_;
        uint32_t pending_key_offset_;
        uint32_t pending_key_size_;
        uint8_t growth_;

        bool end_container(kind expected, error_code& ec) ATHENA_NOEXCEPT
        {
            if (document_ == 0 || current_parent_ == json_invalid_index ||
                json_node_at(document_, current_parent_).type != (uint8_t)expected)
                return json_fail(ec, error::syntax);
            current_parent_ = json_node_at(document_, current_parent_).parent;
            return true;
        }
        void assign_key(uint32_t index) ATHENA_NOEXCEPT
        {
            if (current_parent_ != json_invalid_index)
            {
                document_->nodes[index].key_offset = pending_key_offset_;
                document_->nodes[index].key_size = pending_key_size_;
            }
            pending_key_size_ = 0u;
        }
        bool scalar(kind type, uint64_t bits, error_code& ec) ATHENA_NOEXCEPT
        {
            const uint32_t index = json_add_node(document_, type, current_parent_, ec);
            if (index == json_invalid_index) return false;
            json_node& node = document_->nodes[index];
            node.scalar = bits;
            if (current_parent_ != json_invalid_index)
            {
                node.key_offset = pending_key_offset_;
                node.key_size = pending_key_size_;
            }
            pending_key_size_ = 0u;
            return true;
        }
    };
}

class stream_parser
{
public:
    typedef memory_resource* storage_ptr;

    stream_parser() ATHENA_NOEXCEPT
        : p_(parse_options(), static_cast<memory_resource*>(0), static_cast<unsigned char*>(0),
          static_cast<size_t>(0u), static_cast<memory_resource*>(0)),
          value_resource_(0), released_(false) {}
    explicit stream_parser(memory_resource* resource) ATHENA_NOEXCEPT
        : p_(parse_options(), resource, static_cast<unsigned char*>(0), static_cast<size_t>(0u), resource),
          value_resource_(resource), released_(false) {}
    stream_parser(memory_resource* resource, const parse_options& options) ATHENA_NOEXCEPT
        : p_(options, resource, static_cast<unsigned char*>(0), static_cast<size_t>(0u), resource),
          value_resource_(resource), released_(false) {}
    stream_parser(memory_resource* resource, const parse_options& options,
        unsigned char* scratch, size_t scratch_size, memory_resource* value_resource = 0) ATHENA_NOEXCEPT
        : p_(options, resource, scratch, scratch_size,
          value_resource != 0 ? value_resource : resource),
          value_resource_(value_resource != 0 ? value_resource : resource), released_(false) {}
    template<size_t N>
    stream_parser(memory_resource* resource, const parse_options& options,
        unsigned char (&scratch)[N], memory_resource* value_resource = 0) ATHENA_NOEXCEPT
        : stream_parser(resource, options, scratch, N, value_resource) {}
    ~stream_parser() ATHENA_NOEXCEPT {}
    stream_parser(const stream_parser&) = delete;
    stream_parser& operator=(const stream_parser&) = delete;

    void reset(memory_resource* resource = 0) ATHENA_NOEXCEPT
    {
        value_resource_ = resource;
        p_.reset();
        p_.handler().reset(resource);
        released_ = false;
    }
    bool done() const ATHENA_NOEXCEPT { return !released_ && p_.done(); }
    bool enabled() const ATHENA_NOEXCEPT { return p_.enabled(); }
    void enable(bool enabled) ATHENA_NOEXCEPT { p_.enable(enabled); }
    athena_status_t enable_growth(bool enabled) ATHENA_NOEXCEPT
    {
#if ATHENA_REALLOCATION_ENABLED
        p_.handler().set_growth(enabled);
        return ATHENA_STATUS_SUCCESS;
#else
        (void)enabled;
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
    }
    bool reserve(uint32_t nodes, uint32_t chars, error_code& ec) ATHENA_NOEXCEPT
    {
        return p_.handler().reserve(nodes, chars, ec);
    }
    error_code last_error() const ATHENA_NOEXCEPT { return p_.last_error(); }
    size_t write_some(const char* data, size_t size, error_code& ec) ATHENA_NOEXCEPT
    {
        if (released_)
        {
            ec = error::invalid_state;
            return 0u;
        }
        return p_.write_some(true, data, size, ec);
    }
    size_t write_some(string_view input, error_code& ec) ATHENA_NOEXCEPT
    {
        return write_some(input.data(), input.size(), ec);
    }
    size_t write(const char* data, size_t size, error_code& ec) ATHENA_NOEXCEPT
    {
        const size_t consumed = write_some(data, size, ec);
        if (!ec && p_.done() && consumed != size)
        {
            ec = error::extra_data;
            p_.fail(ec);
        }
        return consumed;
    }
    size_t write(string_view input, error_code& ec) ATHENA_NOEXCEPT
    {
        return write(input.data(), input.size(), ec);
    }
    void finish(error_code& ec) ATHENA_NOEXCEPT
    {
        if (released_) { ec = error::invalid_state; return; }
        p_.write_some(false, 0, 0u, ec);
    }
    value release(error_code& ec) ATHENA_NOEXCEPT
    {
        ec.clear();
        if (released_)
        {
            ec = error::invalid_state;
            return value();
        }
        if (!done()) finish(ec);
        if (ec || !done())
        {
            if (!ec) ec = error::incomplete;
            p_.fail(ec);
            return value();
        }
        released_ = true;
        return p_.handler().release_value();
    }
    value release() ATHENA_NOEXCEPT
    {
        error_code ec;
        value result = release(ec);
        if (ec) p_.fail(ec);
        return result;
    }
private:
    basic_parser<detail::dom_handler> p_;
    memory_resource* value_resource_;
    bool released_;
};

namespace detail
{
    inline uint8_t json_u64_chars(char* output, uint64_t value) ATHENA_NOEXCEPT
    {
        char reverse[20];
        uint8_t count = 0u;
        do
        {
            reverse[count++] = (char)('0' + value % 10u);
            value /= 10u;
        } while (value != 0u);
        for (uint8_t index = 0u; index < count; ++index)
            output[index] = reverse[count - index - 1u];
        return count;
    }

    inline uint8_t json_i64_chars(char* output, int64_t value) ATHENA_NOEXCEPT
    {
        const bool negative = value < 0;
        const uint64_t magnitude = negative ? (uint64_t)(-(value + 1)) + 1u : (uint64_t)value;
        if (negative)
        {
            output[0] = '-';
            return (uint8_t)(1u + json_u64_chars(output + 1, magnitude));
        }
        return json_u64_chars(output, magnitude);
    }

    inline void json_binary_ratio(uint64_t mantissa, int32_t exponent,
        json_bigint& numerator, json_bigint& denominator) ATHENA_NOEXCEPT
    {
        numerator.clear();
        denominator.clear();
        if (mantissa != 0u)
        {
            numerator.used = 1u;
            numerator.limbs[0] = mantissa;
        }
        denominator.used = 1u;
        denominator.limbs[0] = 1u;
        if (exponent >= 0) numerator.shift_left((uint16_t)exponent);
        else denominator.shift_left((uint16_t)(-exponent));
    }

    inline bool json_round_decimal(const json_bigint& numerator,
        const json_bigint& denominator, int32_t decimal_exponent,
        uint64_t& result) ATHENA_NOEXCEPT
    {
        json_bigint a = numerator;
        json_bigint b = denominator;
        bool round_up;
        if (decimal_exponent >= 0)
        {
            if (!json_multiply_pow10(a, (uint32_t)decimal_exponent)) return false;
        }
        else if (!json_multiply_pow10(b, (uint32_t)(-decimal_exponent))) return false;
        if (!json_divide_ratio(a, 0u, b, 0u, result, round_up, false)) return false;
        if (round_up) ++result;
        return true;
    }

    inline int32_t json_decimal_exponent(const json_bigint& numerator,
        const json_bigint& denominator, int32_t estimate) ATHENA_NOEXCEPT
    {
        int32_t exponent = estimate;
        json_bigint a = numerator;
        json_bigint b = denominator;
        if (exponent >= 0) json_multiply_pow10(b, (uint32_t)exponent);
        else json_multiply_pow10(a, (uint32_t)(-exponent));
        const int comparison = json_bigint::compare(a, b);
        if (comparison < 0) --exponent;
        else
        {
            json_bigint next_a = numerator;
            json_bigint next_b = denominator;
            if (exponent >= 0) json_multiply_pow10(next_b, (uint32_t)(exponent + 1));
            else json_multiply_pow10(next_a, (uint32_t)(-exponent - 1));
            if (json_bigint::compare(next_a, next_b) >= 0) ++exponent;
        }
        return exponent;
    }

    inline int32_t json_double_scientific_exponent(double value) ATHENA_NOEXCEPT
    {
        const double logarithm = log10(value);
        return logarithm >= 0.0 ? (int32_t)logarithm : (int32_t)logarithm - 1;
    }

#if ATHENA_JSON_PRECISE_ENABLED
    inline bool json_roundtrips(uint64_t significand, int32_t exponent,
        bool negative, uint64_t expected) ATHENA_NOEXCEPT
    {
        json_bigint integer;
        integer.clear();
        if (significand != 0u)
        {
            integer.used = 1u;
            integer.limbs[0] = significand;
        }
        uint8_t digits = 0u;
        uint64_t copy = significand;
        do { ++digits; copy /= 10u; } while (copy != 0u);
        uint64_t bits;
        const double value = json_precise_double(integer, exponent, digits, false, negative);
        memcpy(&bits, &value, sizeof(bits));
        return bits == expected;
    }
#endif

    inline uint8_t json_format_double(char* output, double value, bool allow_special) ATHENA_NOEXCEPT
    {
        uint64_t bits;
        memcpy(&bits, &value, sizeof(bits));
        const bool negative = (bits >> 63) != 0u;
        const uint16_t exponent_bits = (uint16_t)((bits >> 52) & 0x7FFu);
        const uint64_t fraction = bits & 0xFFFFFFFFFFFFFu;
        if (exponent_bits == 0x7FFu)
        {
            if (fraction != 0u)
            {
                if (allow_special) { memcpy(output, "NaN", 3u); return 3u; }
                memcpy(output, "null", 4u);
                return 4u;
            }
            if (allow_special)
            {
                if (negative) { memcpy(output, "-Infinity", 9u); return 9u; }
                memcpy(output, "Infinity", 8u);
                return 8u;
            }
            if (negative) { memcpy(output, "-1e99999", 8u); return 8u; }
            memcpy(output, "1e99999", 7u);
            return 7u;
        }
        uint8_t offset = 0u;
        if (negative) output[offset++] = '-';
        const uint64_t mantissa = exponent_bits == 0u ? fraction : fraction | ((uint64_t)1u << 52);
        if (mantissa == 0u)
        {
            memcpy(output + offset, "0e+00", 5u);
            return (uint8_t)(offset + 5u);
        }
        const int32_t binary_exponent = exponent_bits == 0u ? -1074 : (int32_t)exponent_bits - 1075;
        json_bigint numerator;
        json_bigint denominator;
        json_binary_ratio(mantissa, binary_exponent, numerator, denominator);
        const int32_t scientific = (int32_t)json_decimal_exponent(numerator, denominator,
            (int32_t)json_double_scientific_exponent(value < 0.0 ? -value : value));
        static const uint64_t powers[] = {
            1ULL, 10ULL, 100ULL, 1000ULL, 10000ULL, 100000ULL, 1000000ULL,
            10000000ULL, 100000000ULL, 1000000000ULL, 10000000000ULL,
            100000000000ULL, 1000000000000ULL, 10000000000000ULL,
            100000000000000ULL, 1000000000000000ULL, 10000000000000000ULL,
            100000000000000000ULL
        };
        uint64_t significand = 0u;
        int32_t decimal_exponent = 0;
#if ATHENA_JSON_PRECISE_ENABLED
        for (uint8_t precision = 1u; precision <= 17u; ++precision)
        {
            uint64_t candidate;
            if (!json_round_decimal(numerator, denominator, (int32_t)precision - 1 - scientific, candidate))
                continue;
            int32_t exponent = scientific - ((int32_t)precision - 1);
            if (candidate == powers[precision])
            {
                candidate /= 10u;
                ++exponent;
            }
            if (json_roundtrips(candidate, exponent, negative, bits))
            {
                significand = candidate;
                decimal_exponent = exponent;
                break;
            }
            if (candidate > powers[precision - 1u] &&
                json_roundtrips(candidate - 1u, exponent, negative, bits))
            {
                significand = candidate - 1u;
                decimal_exponent = exponent;
                break;
            }
            if (candidate + 1u < powers[precision] &&
                json_roundtrips(candidate + 1u, exponent, negative, bits))
            {
                significand = candidate + 1u;
                decimal_exponent = exponent;
                break;
            }
        }
#else
        return 0u;
#endif
        if (significand == 0u) return 0u;
        while (significand >= 10u && significand % 10u == 0u)
        {
            significand /= 10u;
            ++decimal_exponent;
        }
        char digits[20] = {0};
        const uint8_t count = json_u64_chars(digits, significand);
        output[offset++] = digits[0];
        if (count > 1u)
        {
            output[offset++] = '.';
            memcpy(output + offset, digits + 1, (size_t)(count - 1u));
            offset = (uint8_t)(offset + count - 1u);
        }
        output[offset++] = 'e';
        const int32_t scientific_exponent = decimal_exponent + (int32_t)count - 1;
        uint32_t magnitude;
        if (scientific_exponent < 0)
        {
            output[offset++] = '-';
            magnitude = (uint32_t)(-scientific_exponent);
        }
        else
        {
            output[offset++] = '+';
            magnitude = (uint32_t)scientific_exponent;
        }
        char exponent[10] = {0};
        const uint8_t exponent_count = json_u64_chars(exponent, magnitude);
        if (exponent_count == 1u) output[offset++] = '0';
        memcpy(output + offset, exponent, exponent_count);
        return (uint8_t)(offset + exponent_count);
    }

    struct json_write_frame
    {
        uint32_t node;
        uint32_t next;
        uint32_t emitted;
    };
}

struct serialize_options
{
    serialize_options() ATHENA_NOEXCEPT : allow_infinity_and_nan(false) {}
    bool allow_infinity_and_nan;
};

class serializer
{
public:
    explicit serializer(const serialize_options& options = serialize_options()) ATHENA_NOEXCEPT
        : serializer(0, 0u, options) {}
    serializer(unsigned char* scratch, size_t scratch_size,
        const serialize_options& options = serialize_options()) ATHENA_NOEXCEPT
        : options_(options), frames_(inline_frames_), root_(0), document_(0),
          current_(detail::json_invalid_index), text_data_(0), text_size_(0u),
          text_offset_(0u), depth_(0u), frame_capacity_(detail::json_inline_depth),
          pending_size_(0u), pending_offset_(0u), text_phase_(0u), flags_(0u)
    {
        if (scratch != 0)
        {
            const uintptr_t alignment = ATHENA_ALIGNOF(detail::json_write_frame);
            const uintptr_t address = (uintptr_t)scratch;
            const uintptr_t aligned = (address + alignment - 1u) & ~(alignment - 1u);
            if (aligned >= address && aligned - address < scratch_size)
            {
                const size_t capacity = (scratch_size - (aligned - address)) /
                    sizeof(detail::json_write_frame);
                if (capacity != 0u)
                {
                    frames_ = (detail::json_write_frame*)aligned;
                    frame_capacity_ = capacity > 65535u ? 65535u : (uint16_t)capacity;
                }
            }
        }
    }
    serializer(const serializer&) = delete;
    serializer& operator=(const serializer&) = delete;

    void reset() ATHENA_NOEXCEPT
    {
        root_ = 0;
        document_ = 0;
        current_ = detail::json_invalid_index;
        text_data_ = 0;
        text_size_ = 0u;
        text_offset_ = 0u;
        depth_ = 0u;
        pending_size_ = 0u;
        pending_offset_ = 0u;
        text_phase_ = 0u;
        flags_ = json_root_done;
        ec_.clear();
    }
    void reset(std::nullptr_t) ATHENA_NOEXCEPT
    {
        reset();
        set_pending("null", 4u);
    }
    void reset(const value* root) ATHENA_NOEXCEPT
    {
        if (root == 0) { reset(nullptr); return; }
        reset();
        root_ = root;
        document_ = detail::json_access::document(*root);
        current_ = 0u;
        flags_ = 0u;
    }
    void reset(const value& root) ATHENA_NOEXCEPT { reset(&root); }
    void reset(string_view text) ATHENA_NOEXCEPT
    {
        reset();
        if (text.size() > 0xFFFFFFFFu)
        {
            ec_ = error::string_too_large;
            return;
        }
        raw_string_ = text;
        flags_ = json_raw_string;
    }
    bool done() const ATHENA_NOEXCEPT
    {
        return !ec_ && (flags_ & json_root_done) != 0u && pending_offset_ == pending_size_ &&
            text_data_ == 0 && depth_ == 0u;
    }
    error_code last_error() const ATHENA_NOEXCEPT { return ec_; }

    string_view read(char* destination, size_t size) ATHENA_NOEXCEPT
    {
        size_t written = 0u;
        if (ec_ || (destination == 0 && size != 0u))
        {
            if (!ec_ && size != 0u) ec_ = error::input_error;
            return string_view(destination, 0u);
        }
        while (written < size && !done())
        {
            if (pending_offset_ != pending_size_)
            {
                const size_t remaining = (size_t)(pending_size_ - pending_offset_);
                const size_t available = size - written;
                const size_t count = remaining < available ? remaining : available;
                memcpy(destination + written, pending_ + pending_offset_, count);
                pending_offset_ = (uint16_t)(pending_offset_ + count);
                written += count;
                continue;
            }
            if (text_data_ != 0)
            {
                written += write_text(destination + written, size - written);
                if (ec_) break;
                continue;
            }
            if ((flags_ & json_raw_string) != 0u)
            {
                flags_ &= (uint16_t)~json_raw_string;
                begin_text(raw_string_.data(), (uint32_t)raw_string_.size(), false);
                continue;
            }
            if (current_ != detail::json_invalid_index)
            {
                write_current();
                if (ec_) break;
                continue;
            }
            if (depth_ != 0u)
            {
                write_container();
                if (ec_) break;
                continue;
            }
            flags_ |= json_root_done;
        }
        return string_view(destination, written);
    }
    template<size_t N>
    string_view read(char (&destination)[N]) ATHENA_NOEXCEPT
    {
        return read(destination, N);
    }

private:
    enum json_write_flags : uint16_t
    {
        json_root_done = 0x01u,
        json_raw_string = 0x02u,
        json_text_key = 0x04u
    };

    serialize_options options_;
    detail::json_write_frame inline_frames_[detail::json_inline_depth];
    detail::json_write_frame* frames_;
    const value* root_;
    detail::json_document* document_;
    string_view raw_string_;
    error_code ec_;
    uint32_t current_;
    const char* text_data_;
    uint32_t text_size_;
    uint32_t text_offset_;
    uint16_t depth_;
    uint16_t frame_capacity_;
    uint16_t pending_size_;
    uint16_t pending_offset_;
    uint8_t text_phase_;
    uint16_t flags_;
    char pending_[64];

    void set_pending(const char* data, size_t size) ATHENA_NOEXCEPT
    {
        ATHENA_ASSERT(size <= sizeof(pending_));
        memcpy(pending_, data, size);
        pending_size_ = (uint16_t)size;
        pending_offset_ = 0u;
    }
    void begin_text(const char* data, uint32_t size, bool key) ATHENA_NOEXCEPT
    {
        text_data_ = data != 0 ? data : "";
        text_size_ = size;
        text_offset_ = 0u;
        text_phase_ = 0u;
        if (key) flags_ |= json_text_key;
        else flags_ &= (uint16_t)~json_text_key;
    }
    json::kind current_kind() const ATHENA_NOEXCEPT
    {
        return document_ != 0 ? (json::kind)detail::json_node_at(document_, current_).type :
            (root_ != 0 ? root_->type() : json::kind::null);
    }
    void write_current() ATHENA_NOEXCEPT
    {
        const json::kind type = current_kind();
        if (type == json::kind::null)
        {
            set_pending("null", 4u);
            complete_scalar();
            return;
        }
        if (type == json::kind::bool_)
        {
            const bool boolean = detail::json_node_at(document_, current_).scalar != 0u;
            if (boolean) set_pending("true", 4u);
            else set_pending("false", 5u);
            complete_scalar();
            return;
        }
        if (type == json::kind::int64 || type == json::kind::uint64)
        {
            char number[24];
            uint8_t size;
            if (type == json::kind::int64)
            {
                int64_t integer;
                const uint64_t bits = detail::json_node_at(document_, current_).scalar;
                memcpy(&integer, &bits, sizeof(integer));
                size = detail::json_i64_chars(number, integer);
            }
            else
                size = detail::json_u64_chars(number, detail::json_node_at(document_, current_).scalar);
            set_pending(number, size);
            complete_scalar();
            return;
        }
        if (type == json::kind::double_)
        {
            double number;
            const uint64_t bits = detail::json_node_at(document_, current_).scalar;
            memcpy(&number, &bits, sizeof(number));
            char text[32];
            const uint8_t size = detail::json_format_double(text, number, options_.allow_infinity_and_nan);
            if (size == 0u) { ec_ = error::disabled; return; }
            set_pending(text, size);
            complete_scalar();
            return;
        }
        if (type == json::kind::string)
        {
            const detail::json_node& node = detail::json_node_at(document_, current_);
            begin_text(node.text_size == 0u ? "" : document_->chars + node.text_offset,
                node.text_size, false);
            current_ = detail::json_invalid_index;
            return;
        }
        if (depth_ == frame_capacity_)
        {
            ec_ = error::too_deep;
            return;
        }
        const detail::json_node& node = detail::json_node_at(document_, current_);
        set_pending(type == json::kind::array ? "[" : "{", 1u);
        detail::json_write_frame& frame = frames_[depth_++];
        frame.node = current_;
        frame.next = type == json::kind::object ? detail::json_visible_child(document_, node.first_child) :
            node.first_child;
        frame.emitted = 0u;
        current_ = detail::json_invalid_index;
    }
    void complete_scalar() ATHENA_NOEXCEPT
    {
        current_ = detail::json_invalid_index;
        if (depth_ == 0u) flags_ |= json_root_done;
    }
    void write_container() ATHENA_NOEXCEPT
    {
        detail::json_write_frame& frame = frames_[depth_ - 1u];
        const detail::json_node& container = detail::json_node_at(document_, frame.node);
        if (frame.next == detail::json_invalid_index)
        {
            set_pending(container.type == (uint8_t)json::kind::array ? "]" : "}", 1u);
            --depth_;
            if (depth_ == 0u) flags_ |= json_root_done;
            return;
        }
        const uint32_t child = frame.next;
        const detail::json_node& node = detail::json_node_at(document_, child);
        frame.next = container.type == (uint8_t)json::kind::object ?
            detail::json_visible_child(document_, node.next_sibling) : node.next_sibling;
        if (frame.emitted != 0u) set_pending(",", 1u);
        ++frame.emitted;
        if (container.type == (uint8_t)json::kind::object)
            begin_text(detail::json_key(document_, node).data(), node.key_size, true);
        current_ = child;
    }
    size_t write_text(char* destination, size_t size) ATHENA_NOEXCEPT
    {
        if (text_phase_ == 0u)
        {
            set_pending("\"", 1u);
            text_phase_ = 1u;
            return 0u;
        }
        if (text_phase_ == 1u)
        {
            uint32_t run = 0u;
            while (text_offset_ + run < text_size_)
            {
                const uint8_t c = (uint8_t)text_data_[text_offset_ + run];
                if (c < 0x20u || c == (uint8_t)'\"' || c == (uint8_t)'\\') break;
                ++run;
            }
            if (run != 0u)
            {
                const size_t count = run < size ? run : size;
                memcpy(destination, text_data_ + text_offset_, count);
                text_offset_ += (uint32_t)count;
                return count;
            }
            if (text_offset_ == text_size_)
            {
                text_phase_ = 2u;
                return 0u;
            }
            const uint8_t c = (uint8_t)text_data_[text_offset_++];
            static const char hex[] = "0123456789abcdef";
            if (c == (uint8_t)'\"' || c == (uint8_t)'\\')
            {
                pending_[0] = '\\';
                pending_[1] = (char)c;
                pending_size_ = 2u;
            }
            else
            {
                pending_[0] = '\\';
                if (c == 0x08u) { pending_[1] = 'b'; pending_size_ = 2u; }
                else if (c == 0x09u) { pending_[1] = 't'; pending_size_ = 2u; }
                else if (c == 0x0Au) { pending_[1] = 'n'; pending_size_ = 2u; }
                else if (c == 0x0Cu) { pending_[1] = 'f'; pending_size_ = 2u; }
                else if (c == 0x0Du) { pending_[1] = 'r'; pending_size_ = 2u; }
                else
                {
                    pending_[1] = 'u';
                    pending_[2] = '0';
                    pending_[3] = '0';
                    pending_[4] = hex[c >> 4];
                    pending_[5] = hex[c & 15u];
                    pending_size_ = 6u;
                }
            }
            pending_offset_ = 0u;
            return 0u;
        }
        if (text_phase_ == 2u)
        {
            set_pending("\"", 1u);
            text_phase_ = 3u;
            if ((flags_ & json_text_key) == 0u)
            {
                text_data_ = 0;
                if (depth_ == 0u) flags_ |= json_root_done;
            }
            return 0u;
        }
        if ((flags_ & json_text_key) != 0u)
        {
            set_pending(":", 1u);
            text_data_ = 0;
            return 0u;
        }
        text_data_ = 0;
        if (depth_ == 0u) flags_ |= json_root_done;
        return 0u;
    }
};

/* External Boost declarations are opt-in through user-provided headers.      */
/* boost/json/src.hpp belongs in exactly one implementation translation unit. */
#if ATHENA_JSON_EXTERNAL_BOOST_ENABLED && defined(BOOST_JSON_STREAM_PARSER_HPP) && \
    defined(__cplusplus)
namespace external {

typedef boost::json::value value;
typedef boost::json::storage_ptr storage_ptr;

inline boost::json::parse_options convert_options(const ::athena::json::parse_options& options)
    ATHENA_NOEXCEPT
{
    boost::json::parse_options converted;
    converted.max_depth = options.max_depth;
    converted.numbers = (boost::json::number_precision)(uint8_t)options.numbers;
    converted.allow_comments = options.allow_comments;
    converted.allow_trailing_commas = options.allow_trailing_commas;
    converted.allow_invalid_utf8 = options.allow_invalid_utf8;
    converted.allow_invalid_utf16 = options.allow_invalid_utf16;
    converted.allow_infinity_and_nan = options.allow_infinity_and_nan;
    return converted;
}

inline ::athena::json::error_code convert_error(const boost::system::error_code& error)
    ATHENA_NOEXCEPT
{
    if (!error) return ::athena::json::error_code();
    if (error == boost::json::error::exception)
        return ::athena::json::error_code(::athena::json::error::out_of_memory);
    return ::athena::json::error_code((::athena::json::error)error.value());
}

inline const char* source_revision() ATHENA_NOEXCEPT
{
    return "926b8eda434bf76d0beb7ab2c49a9102cc60faf9";
}

inline const char* source_url() ATHENA_NOEXCEPT
{
    return "https://github.com/boostorg/json";
}

class stream_parser
{
public:
    stream_parser() ATHENA_NOEXCEPT
        : resource_(), parser_(), enabled_(true), released_(false) {}
    explicit stream_parser(storage_ptr resource,
        const ::athena::json::parse_options& options = ::athena::json::parse_options())
        ATHENA_NOEXCEPT
        : resource_(resource), parser_(resource, convert_options(options)),
          enabled_(true), released_(false) {}
    stream_parser(storage_ptr resource, const ::athena::json::parse_options& options,
        unsigned char* scratch, size_t scratch_size) ATHENA_NOEXCEPT
        : resource_(resource), parser_(resource, convert_options(options), scratch, scratch_size),
          enabled_(true), released_(false) {}
    template<size_t N>
    stream_parser(storage_ptr resource, const ::athena::json::parse_options& options,
        unsigned char (&scratch)[N]) ATHENA_NOEXCEPT
        : stream_parser(resource, options, scratch, N) {}
    ~stream_parser() ATHENA_NOEXCEPT {}
    stream_parser(const stream_parser&) = delete;
    stream_parser& operator=(const stream_parser&) = delete;

    void reset(storage_ptr resource = storage_ptr()) ATHENA_NOEXCEPT
    {
        resource_ = resource;
        parser_.reset(resource_);
        released_ = false;
        last_error_.clear();
    }
    bool done() const ATHENA_NOEXCEPT
    {
        return enabled_ && !released_ && !last_error_ && parser_.done();
    }
    bool enabled() const ATHENA_NOEXCEPT { return enabled_; }
    void enable(bool enabled) ATHENA_NOEXCEPT
    {
        if (enabled_ == enabled) return;
        enabled_ = enabled;
        released_ = false;
        last_error_.clear();
        parser_.reset(resource_);
    }
    ::athena::json::error_code last_error() const ATHENA_NOEXCEPT { return last_error_; }

    size_t write_some(const char* data, size_t size, ::athena::json::error_code& error)
        ATHENA_NOEXCEPT
    {
        if (!enabled_)
        {
            error = ::athena::json::error::disabled;
            last_error_ = error;
            return 0u;
        }
        if (released_)
        {
            error = ::athena::json::error::invalid_state;
            last_error_ = error;
            return 0u;
        }
        boost::system::error_code boost_error;
        const size_t consumed = parser_.write_some(data, size, boost_error);
        error = convert_error(boost_error);
        last_error_ = error;
        return consumed;
    }
    size_t write_some(::athena::json::string_view input, ::athena::json::error_code& error)
        ATHENA_NOEXCEPT
    {
        return write_some(input.data(), input.size(), error);
    }
    size_t write(const char* data, size_t size, ::athena::json::error_code& error)
        ATHENA_NOEXCEPT
    {
        if (!enabled_)
        {
            error = ::athena::json::error::disabled;
            last_error_ = error;
            return 0u;
        }
        if (released_)
        {
            error = ::athena::json::error::invalid_state;
            last_error_ = error;
            return 0u;
        }
        boost::system::error_code boost_error;
        const size_t consumed = parser_.write(data, size, boost_error);
        error = convert_error(boost_error);
        last_error_ = error;
        return consumed;
    }
    size_t write(::athena::json::string_view input, ::athena::json::error_code& error)
        ATHENA_NOEXCEPT
    {
        return write(input.data(), input.size(), error);
    }
    void finish(::athena::json::error_code& error) ATHENA_NOEXCEPT
    {
        if (!enabled_)
        {
            error = ::athena::json::error::disabled;
            last_error_ = error;
            return;
        }
        if (released_)
        {
            error = ::athena::json::error::invalid_state;
            last_error_ = error;
            return;
        }
        boost::system::error_code boost_error;
        parser_.finish(boost_error);
        error = convert_error(boost_error);
        last_error_ = error;
    }
    value release(::athena::json::error_code& error) ATHENA_NOEXCEPT
    {
        if (!done()) finish(error);
        if (error || !done())
        {
            if (!error)
            {
                error = ::athena::json::error::incomplete;
                last_error_ = error;
            }
            return value();
        }
        released_ = true;
        last_error_.clear();
        return parser_.release();
    }
    value release() ATHENA_NOEXCEPT
    {
        ::athena::json::error_code error;
        value result = release(error);
        last_error_ = error;
        return result;
    }
private:
    storage_ptr resource_;
    boost::json::stream_parser parser_;
    ::athena::json::error_code last_error_;
    bool enabled_;
    bool released_;
};

} // namespace athena::json::external
#endif

/* ATHENA_JSON_SERIALIZER_CONTINUATION */

} } // namespace athena::json
#endif

/* ======================== END SECTION 17A ================================= */

/* ========================================================================== */
/* SECTION 18 — C++ CHUNKED VECTOR                                            */
/*                                                                            */
/* Fixed-stride chunks keep element addresses stable when the chunk directory */
/* grows. chunk_index is a compact two-level 16-bit address; no flat 32-bit   */
/* element counter is required. attach_chunk never takes ownership. Owned     */
/* chunks use the explicit resource and runtime growth policy. Access to one  */
/* container is externally synchronized.                                      */
/* ========================================================================== */

namespace athena
{
	struct chunked_index
	{
		uint16_t chunk;
		uint16_t element;
	};

	template <typename T, uint16_t ChunkCapacity = 256u>
	class chunked_vector
	{
	public:
		struct chunk
		{
			T* data;
			uint16_t size;
			uint8_t owned;
		};

		chunked_vector() ATHENA_NOEXCEPT : chunks_(),
										   resource_(0),
										   chunk_allocations_(0u),
										   active_chunk_(0u)
		{
		}
		explicit chunked_vector(memory_resource& resource) ATHENA_NOEXCEPT
			: chunks_(resource),
			  resource_(&resource),
			  chunk_allocations_(0u),
			  active_chunk_(0u)
		{
		}
		chunked_vector(chunk* directory_storage, uint16_t directory_capacity,
			memory_resource* resource = 0) ATHENA_NOEXCEPT
			: chunks_(directory_storage, directory_capacity, resource),
			  resource_(resource),
			  chunk_allocations_(0u),
			  active_chunk_(0u)
		{
		}
		chunked_vector(chunked_vector&& other) ATHENA_NOEXCEPT
			: chunks_(std::move(other.chunks_)),
			  resource_(other.resource_),
			  chunk_allocations_(other.chunk_allocations_),
			  active_chunk_(other.active_chunk_)
		{
			other.resource_ = 0;
			other.chunk_allocations_ = 0u;
			other.active_chunk_ = 0u;
		}
		~chunked_vector() ATHENA_NOEXCEPT { release(); }

		chunked_vector(const chunked_vector&) = delete;
		chunked_vector& operator=(const chunked_vector&) = delete;
		chunked_vector& operator=(chunked_vector&& other) ATHENA_NOEXCEPT
		{
			if (this != &other)
			{
				release();
				chunks_ = std::move(other.chunks_);
				resource_ = other.resource_;
				chunk_allocations_ = other.chunk_allocations_;
				active_chunk_ = other.active_chunk_;
				other.resource_ = 0;
				other.chunk_allocations_ = 0u;
				other.active_chunk_ = 0u;
			}
			return *this;
		}

		athena_status_t enable_growth(uint8_t enabled) ATHENA_NOEXCEPT
		{
			return chunks_.enable_growth(enabled);
		}
		athena_status_t enable_bounded_growth(uint8_t enabled) ATHENA_NOEXCEPT
		{
			return chunks_.enable_bounded_growth(enabled);
		}
		uint8_t growth_enabled() const ATHENA_NOEXCEPT
		{
			return chunks_.growth_enabled();
		}
		athena_status_t enable_counters(uint8_t enabled) ATHENA_NOEXCEPT
		{
			return chunks_.enable_counters(enabled);
		}
		vector_counters directory_counters() const ATHENA_NOEXCEPT
		{
			return chunks_.counters();
		}
		void reset_counters() ATHENA_NOEXCEPT { chunks_.reset_counters(); }
		athena_status_t reserve_chunks(uint16_t count) ATHENA_NOEXCEPT
		{
			return chunks_.reserve(count);
		}
		athena_status_t attach_chunk(T* storage) ATHENA_NOEXCEPT
		{
			if (storage == 0)
			{
				return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
			}
			chunk entry;
			entry.data = storage;
			entry.size = 0u;
			entry.owned = 0u;
			return chunks_.push_back(entry);
		}
		athena_status_t allocate_chunk() ATHENA_NOEXCEPT
		{
	#if ATHENA_REALLOCATION_ENABLED
			const bool bounded = resource_ != 0 && chunks_.growth_enabled() != 0u;
	#else
			const bool bounded = resource_ != 0 && chunks_.growth_enabled() != 0u &&
				resource_->has_bounded_storage();
	#endif
			if (!bounded ||
				((uint32_t)ChunkCapacity > 0xFFFFFFFFu / (uint32_t)sizeof(T)))
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			const uint32_t bytes =
				(uint32_t)ChunkCapacity * (uint32_t)sizeof(T);
			T* data = (T*)resource_->allocate(bytes, ATHENA_ALIGNOF(T));
			if (data == 0)
			{
				return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
			}
			chunk entry;
			entry.data = data;
			entry.size = 0u;
			entry.owned = 1u;
			const athena_status_t status = chunks_.push_back(entry);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				resource_->deallocate(data, bytes, ATHENA_ALIGNOF(T));
				return status;
			}
			++chunk_allocations_;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}

		athena_status_t push_back(const T& value) ATHENA_NOEXCEPT
		{
			uint16_t target_index = 0u;
			const athena_status_t status = ensure_append_chunk(target_index);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				return status;
			}
			chunk& target = chunks_[target_index];
			new (target.data + target.size) T(value);
			++target.size;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		athena_status_t push_back(T&& value) ATHENA_NOEXCEPT
		{
			uint16_t target_index = 0u;
			const athena_status_t status = ensure_append_chunk(target_index);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				return status;
			}
			chunk& target = chunks_[target_index];
			new (target.data + target.size) T(std::move(value));
			++target.size;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		template <typename... Arguments>
		athena_status_t emplace_back(Arguments&&... arguments) ATHENA_NOEXCEPT
		{
			uint16_t target_index = 0u;
			const athena_status_t status = ensure_append_chunk(target_index);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				return status;
			}
			chunk& target = chunks_[target_index];
			new (target.data + target.size)
				T(std::forward<Arguments>(arguments)...);
			++target.size;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		void pop_back() ATHENA_NOEXCEPT
		{
			const chunked_index position = back_index();
			if (position.chunk == (uint16_t)ATHENA_INVALID_ID16)
			{
				return;
			}
			chunk& target = chunks_[position.chunk];
			--target.size;
			target.data[target.size].~T();
		}
		void clear() ATHENA_NOEXCEPT
		{
			active_chunk_ = 0u;
			for (uint16_t index = 0u; index < chunks_.size(); ++index)
			{
				chunk& entry = chunks_[index];
				detail::vector_operations<T>::destroy(entry.data, entry.size);
				entry.size = 0u;
			}
		}
		void release_chunks() ATHENA_NOEXCEPT
		{
			clear();
			for (uint16_t index = 0u; index < chunks_.size(); ++index)
			{
				chunk& entry = chunks_[index];
				if ((entry.owned != 0u) && (resource_ != 0))
				{
					resource_->deallocate(entry.data,
						(uint32_t)ChunkCapacity * (uint32_t)sizeof(T),
						ATHENA_ALIGNOF(T));
					--chunk_allocations_;
				}
			}
			chunks_.clear();
		}
		void release() ATHENA_NOEXCEPT
		{
			release_chunks();
			chunks_.release();
			resource_ = 0;
			chunk_allocations_ = 0u;
		}

		uint8_t empty() const ATHENA_NOEXCEPT
		{
			return back_index().chunk == (uint16_t)ATHENA_INVALID_ID16 ? 1u
																	   : 0u;
		}
		uint32_t size() const ATHENA_NOEXCEPT
		{
			uint32_t result = 0u;
			for (uint16_t index = 0u; index < chunks_.size(); ++index)
				result += chunks_[index].size;
			return result;
		}
		athena_status_t resize(uint32_t new_size) ATHENA_NOEXCEPT
		{
			while (size() > new_size) pop_back();
			while (size() < new_size)
			{
				const athena_status_t status = push_back(T());
				if (status != ATHENA_STATUS_SUCCESS) return status;
			}
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		uint16_t chunk_count() const ATHENA_NOEXCEPT { return chunks_.size(); }
		uint16_t chunk_capacity() const ATHENA_NOEXCEPT
		{
			return ChunkCapacity;
		}
		uint16_t directory_capacity() const ATHENA_NOEXCEPT
		{
			return chunks_.capacity();
		}
		uint16_t chunk_size(uint16_t index) const ATHENA_NOEXCEPT
		{
			return index < chunks_.size() ? chunks_[index].size : 0u;
		}
		uint16_t chunk_allocation_count() const ATHENA_NOEXCEPT
		{
			return chunk_allocations_;
		}
		uint8_t owns_chunk(uint16_t index) const ATHENA_NOEXCEPT
		{
			return index < chunks_.size() ? chunks_[index].owned : 0u;
		}
		T* chunk_data(uint16_t index) ATHENA_NOEXCEPT
		{
			return index < chunks_.size() ? chunks_[index].data : 0;
		}
		const T* chunk_data(uint16_t index) const ATHENA_NOEXCEPT
		{
			return index < chunks_.size() ? chunks_[index].data : 0;
		}
		span<T> chunk_span(uint16_t index) ATHENA_NOEXCEPT
		{
			return span<T>(chunk_data(index), chunk_size(index));
		}
		span<const T> chunk_span(uint16_t index) const ATHENA_NOEXCEPT
		{
			return span<const T>(chunk_data(index), chunk_size(index));
		}
		chunked_index back_index() const ATHENA_NOEXCEPT
		{
			chunked_index result;
			result.chunk = (uint16_t)ATHENA_INVALID_ID16;
			result.element = (uint16_t)ATHENA_INVALID_ID16;
			for (uint16_t index = chunks_.size(); index != 0u; --index)
			{
				const chunk& entry = chunks_[index - 1u];
				if (entry.size != 0u)
				{
					result.chunk = (uint16_t)(index - 1u);
					result.element = (uint16_t)(entry.size - 1u);
					break;
				}
			}
			return result;
		}
		T* get(chunked_index position) ATHENA_NOEXCEPT
		{
			if ((position.chunk >= chunks_.size()) ||
				(position.element >= chunks_[position.chunk].size))
			{
				return 0;
			}
			return chunks_[position.chunk].data + position.element;
		}
		const T* get(chunked_index position) const ATHENA_NOEXCEPT
		{
			if ((position.chunk >= chunks_.size()) ||
				(position.element >= chunks_[position.chunk].size))
			{
				return 0;
			}
			return chunks_[position.chunk].data + position.element;
		}
		T& operator[](chunked_index position) ATHENA_NOEXCEPT
		{
			T* result = get(position);
			ATHENA_ASSERT(result != 0);
			return *result;
		}
		const T& operator[](chunked_index position) const ATHENA_NOEXCEPT
		{
			const T* result = get(position);
			ATHENA_ASSERT(result != 0);
			return *result;
		}

	private:
		ATHENA_STATIC_ASSERT(
			ChunkCapacity != 0u, "chunk capacity must be positive");

		athena_status_t ensure_append_chunk(
			uint16_t& target_index) ATHENA_NOEXCEPT
		{
			while (active_chunk_ < chunks_.size())
			{
				chunk& candidate = chunks_[active_chunk_];
				if (candidate.size < ChunkCapacity)
				{
					target_index = active_chunk_;
					return (athena_status_t)ATHENA_STATUS_SUCCESS;
				}
				++active_chunk_;
			}
			const athena_status_t status = allocate_chunk();
			target_index = (uint16_t)(chunks_.size() - 1u);
			active_chunk_ = target_index;
			return status;
		}

		vector<chunk> chunks_;
		memory_resource* resource_;
		uint16_t chunk_allocations_;
		uint16_t active_chunk_;
	};
} // namespace athena

/* ======================== END SECTION 18 ================================== */
#endif

#ifdef __cplusplus
/* ========================================================================== */
/* SECTION 19 — OFFSET ALLOCATOR DECLARATION                                  */
/*                                                                            */
/* Metadata is allocated once from an explicit resource. The allocator never  */
/* owns the addressed byte range. 16-bit handles are generation checked.      */
/* Bin lookup is O(1) on the regular path; a fragmented-size fallback scans   */
/* one fitting bin and is bounded by the metadata budget. No compiler-specific
 */
/* bit intrinsics, exceptions, recursion, or mutable global state are used. */
/*                                                                            */
/* Algorithm adapted from sebbbi/OffsetAllocator, revision                    */
/* 3610a7377088b1e8c8f1525f458c96038a4e6fc0.                              */
/* https://github.com/sebbbi/OffsetAllocator                                 */
/*                                                                            */
/* MIT License                                                                */
/* Copyright (c) 2023 Sebastian Aaltonen                                      */
/*                                                                            */
/* Permission is hereby granted, free of charge, to any person obtaining a    */
/* copy of this software and associated documentation files (the "Software"), */
/* to deal in the Software without restriction, including without limitation */
/* the rights to use, copy, modify, merge, publish, distribute, sublicense,  */
/* and/or sell copies of the Software, and to permit persons to whom the      */
/* Software is furnished to do so, subject to the following conditions:       */
/*                                                                            */
/* The above copyright notice and this permission notice shall be included    */
/* in all copies or substantial portions of the Software.                     */
/*                                                                            */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR */
/* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,  */
/* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL   */
/* THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER */
/* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING    */
/* FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER        */
/* DEALINGS IN THE SOFTWARE.                                                  */
/* ========================================================================== */

namespace athena
{
	struct offset_allocation
	{
		uint32_t offset;
		uint16_t metadata;
		uint16_t generation;
	};

	struct offset_allocator_stats
	{
		uint32_t free_bytes;
		uint32_t allocated_bytes;
		uint32_t peak_allocated_bytes;
		uint32_t allocations;
		uint32_t deallocations;
		uint32_t failures;
		uint16_t active_allocations;
		uint16_t free_metadata;
	};

	class offset_allocator
	{
	public:
		offset_allocator() ATHENA_NOEXCEPT;
		explicit offset_allocator(memory_resource& resource) ATHENA_NOEXCEPT;
		offset_allocator(offset_allocator&& other) ATHENA_NOEXCEPT;
		~offset_allocator() ATHENA_NOEXCEPT;

		offset_allocator(const offset_allocator&) = delete;
		offset_allocator& operator=(const offset_allocator&) = delete;
		offset_allocator& operator=(offset_allocator&& other) ATHENA_NOEXCEPT;

		athena_status_t init(memory_resource& resource, uint32_t capacity_bytes,
			uint16_t max_allocations) ATHENA_NOEXCEPT;
		athena_status_t init(
			uint32_t capacity_bytes, uint16_t max_allocations) ATHENA_NOEXCEPT;
		void clear() ATHENA_NOEXCEPT;
		void release() ATHENA_NOEXCEPT;
		athena_status_t set_enabled(uint8_t enabled) ATHENA_NOEXCEPT;
		uint8_t enabled() const ATHENA_NOEXCEPT;

		uint32_t capacity_bytes() const ATHENA_NOEXCEPT;
		uint32_t metadata_size() const ATHENA_NOEXCEPT;
		uint16_t max_allocations() const ATHENA_NOEXCEPT;
		uint16_t metadata_capacity() const ATHENA_NOEXCEPT;
		offset_allocator_stats stats() const ATHENA_NOEXCEPT;
		uint32_t largest_free_region() const ATHENA_NOEXCEPT;

		athena_status_t allocate(
			uint32_t bytes, offset_allocation& allocation) ATHENA_NOEXCEPT;
		athena_status_t free(
			const offset_allocation& allocation) ATHENA_NOEXCEPT;
		uint8_t is_valid(
			const offset_allocation& allocation) const ATHENA_NOEXCEPT;
		uint32_t allocation_size(
			const offset_allocation& allocation) const ATHENA_NOEXCEPT;
		uint8_t validate() const ATHENA_NOEXCEPT;

		static uint32_t metadata_bytes(
			uint16_t max_allocations) ATHENA_NOEXCEPT;

	private:
		struct node;
		memory_resource* resource_;
		uint8_t enabled_;

	#if ATHENA_OFFSET_ALLOCATOR_ENABLED
		enum
		{
			bin_count = 240,
			bin_directory_size = 256
		};

		void initialize_empty() ATHENA_NOEXCEPT;
		void move_from(offset_allocator& other) ATHENA_NOEXCEPT;
		athena_status_t fail(offset_allocation& allocation,
			athena_status_t status) ATHENA_NOEXCEPT;
		void record_failure() ATHENA_NOEXCEPT;
		uint16_t take_metadata() ATHENA_NOEXCEPT;
		void recycle_metadata(uint16_t index) ATHENA_NOEXCEPT;
		uint16_t insert_free(uint32_t offset, uint32_t bytes) ATHENA_NOEXCEPT;
		void link_free(uint16_t index) ATHENA_NOEXCEPT;
		void unlink_free(uint16_t index) ATHENA_NOEXCEPT;
		uint16_t find_bin(uint32_t bytes) const ATHENA_NOEXCEPT;

		node* nodes_;
		uint16_t* free_indices_;
		uint16_t metadata_capacity_;
		uint16_t metadata_free_count_;
		uint16_t max_allocations_;
		uint16_t active_allocations_;
		uint32_t metadata_size_;
		uint32_t capacity_bytes_;
		uint32_t free_bytes_;
		uint32_t peak_allocated_bytes_;
		uint32_t allocations_;
		uint32_t deallocations_;
		uint32_t failures_;
		uint16_t bin_heads_[bin_directory_size];
		uint8_t used_bins_[32];
	#endif
	};
} // namespace athena

/* ======================== END SECTION 19 ================================== */
#endif

#if defined(ATHENA_IMPLEMENTATION) && defined(__cplusplus)
/* ========================================================================== */
/* SECTION 20 — OFFSET ALLOCATOR IMPLEMENTATION                               */
/* ========================================================================== */

namespace athena
{
	#if ATHENA_OFFSET_ALLOCATOR_ENABLED
	struct offset_allocator::node
	{
		uint32_t offset;
		uint32_t size;
		uint16_t bin_prev;
		uint16_t bin_next;
		uint16_t neighbor_prev;
		uint16_t neighbor_next;
		uint16_t generation;
		uint8_t bin;
		uint8_t used;
	};

	namespace detail
	{
		static const uint8_t offset_low_bit[16] = {
			0xFFu, 0u, 1u, 0u, 2u, 0u, 1u, 0u, 3u, 0u, 1u, 0u, 2u, 0u, 1u, 0u};
		static const uint8_t offset_high_bit[16] = {
			0xFFu, 0u, 1u, 1u, 2u, 2u, 2u, 2u, 3u, 3u, 3u, 3u, 3u, 3u, 3u, 3u};

		inline uint8_t offset_highest_bit(uint32_t value) ATHENA_NOEXCEPT
		{
			uint8_t base = 0u;
			if ((value & 0xFFFF0000u) != 0u)
			{
				value >>= 16;
				base = 16u;
			}
			if ((value & 0xFF00u) != 0u)
			{
				value >>= 8;
				base = (uint8_t)(base + 8u);
			}
			if ((value & 0xF0u) != 0u)
			{
				value >>= 4;
				base = (uint8_t)(base + 4u);
			}
			return (uint8_t)(base + offset_high_bit[value & 0xFu]);
		}

		inline uint8_t offset_lowest_bit(uint8_t value) ATHENA_NOEXCEPT
		{
			const uint8_t low = (uint8_t)(value & 0xFu);
			return low != 0u ? offset_low_bit[low]
							 : (uint8_t)(offset_low_bit[value >> 4] + 4u);
		}

		inline uint32_t offset_bin_size(uint16_t index) ATHENA_NOEXCEPT
		{
			if (index >= 240u)
			{
				return 0xFFFFFFFFu;
			}
			if (index < 8u)
			{
				return (uint32_t)index;
			}
			const uint16_t exponent = (uint16_t)((index >> 3) - 1u);
			return ((uint32_t)(index & 7u) | 8u) << exponent;
		}

		inline uint16_t offset_bin_floor(uint32_t bytes) ATHENA_NOEXCEPT
		{
			if (bytes < 8u)
			{
				return (uint16_t)bytes;
			}
			const uint8_t highest = offset_highest_bit(bytes);
			const uint8_t shift = (uint8_t)(highest - 3u);
			const uint16_t exponent = (uint16_t)(highest - 2u);
			return (uint16_t)((exponent << 3) | ((bytes >> shift) & 7u));
		}

		inline uint16_t offset_bin_round_up(uint32_t bytes) ATHENA_NOEXCEPT
		{
			uint16_t result = offset_bin_floor(bytes);
			if ((result < 239u) && (offset_bin_size(result) < bytes))
			{
				++result;
			}
			return result;
		}

		inline uint16_t offset_next_generation(uint16_t value) ATHENA_NOEXCEPT
		{
			const uint16_t next = (uint16_t)(value + 1u);
			return next != 0u ? next : 1u;
		}
	} // namespace detail

	void offset_allocator::initialize_empty() ATHENA_NOEXCEPT
	{
		nodes_ = 0;
		free_indices_ = 0;
		metadata_capacity_ = 0u;
		metadata_free_count_ = 0u;
		max_allocations_ = 0u;
		active_allocations_ = 0u;
		metadata_size_ = 0u;
		capacity_bytes_ = 0u;
		free_bytes_ = 0u;
		peak_allocated_bytes_ = 0u;
		allocations_ = 0u;
		deallocations_ = 0u;
		failures_ = 0u;
		enabled_ = 0u;
		for (uint16_t index = 0u; index < bin_directory_size; ++index)
		{
			bin_heads_[index] = (uint16_t)ATHENA_INVALID_ID16;
		}
		memset(used_bins_, 0, sizeof(used_bins_));
	}

	void offset_allocator::move_from(offset_allocator& other) ATHENA_NOEXCEPT
	{
		nodes_ = other.nodes_;
		free_indices_ = other.free_indices_;
		metadata_capacity_ = other.metadata_capacity_;
		metadata_free_count_ = other.metadata_free_count_;
		max_allocations_ = other.max_allocations_;
		active_allocations_ = other.active_allocations_;
		metadata_size_ = other.metadata_size_;
		capacity_bytes_ = other.capacity_bytes_;
		free_bytes_ = other.free_bytes_;
		peak_allocated_bytes_ = other.peak_allocated_bytes_;
		allocations_ = other.allocations_;
		deallocations_ = other.deallocations_;
		failures_ = other.failures_;
		enabled_ = other.enabled_;
		memcpy(bin_heads_, other.bin_heads_, sizeof(bin_heads_));
		memcpy(used_bins_, other.used_bins_, sizeof(used_bins_));
		other.initialize_empty();
	}

	athena_status_t offset_allocator::fail(
		offset_allocation& allocation, athena_status_t status) ATHENA_NOEXCEPT
	{
		record_failure();
		allocation.offset = 0xFFFFFFFFu;
		allocation.metadata = (uint16_t)ATHENA_INVALID_ID16;
		allocation.generation = 0u;
		return status;
	}

	void offset_allocator::record_failure() ATHENA_NOEXCEPT
	{
		if (failures_ != 0xFFFFFFFFu)
		{
			++failures_;
		}
	}

	uint16_t offset_allocator::take_metadata() ATHENA_NOEXCEPT
	{
		if (metadata_free_count_ == 0u)
		{
			return (uint16_t)ATHENA_INVALID_ID16;
		}
		--metadata_free_count_;
		return free_indices_[metadata_free_count_];
	}

	void offset_allocator::recycle_metadata(uint16_t index) ATHENA_NOEXCEPT
	{
		ATHENA_ASSERT(metadata_free_count_ < metadata_capacity_);
		node& entry = nodes_[index];
		entry.offset = 0u;
		entry.size = 0u;
		entry.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin_next = (uint16_t)ATHENA_INVALID_ID16;
		entry.neighbor_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.neighbor_next = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin = 0xFFu;
		entry.used = 0u;
		free_indices_[metadata_free_count_] = index;
		++metadata_free_count_;
	}

	uint16_t offset_allocator::insert_free(
		uint32_t offset, uint32_t bytes) ATHENA_NOEXCEPT
	{
		const uint16_t index = take_metadata();
		if (index == (uint16_t)ATHENA_INVALID_ID16)
		{
			return index;
		}
		node& entry = nodes_[index];
		entry.offset = offset;
		entry.size = bytes;
		entry.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin_next = (uint16_t)ATHENA_INVALID_ID16;
		entry.neighbor_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.neighbor_next = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin = 0xFFu;
		entry.used = 0u;
		link_free(index);
		return index;
	}

	void offset_allocator::link_free(uint16_t index) ATHENA_NOEXCEPT
	{
		node& entry = nodes_[index];
		const uint16_t bin = detail::offset_bin_floor(entry.size);
		const uint16_t head = bin_heads_[bin];
		entry.bin = (uint8_t)bin;
		entry.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin_next = head;
		if (head != (uint16_t)ATHENA_INVALID_ID16)
		{
			nodes_[head].bin_prev = index;
		}
		bin_heads_[bin] = index;
		used_bins_[bin >> 3] =
			(uint8_t)(used_bins_[bin >> 3] | (uint8_t)(1u << (bin & 7u)));
		free_bytes_ += entry.size;
	}

	void offset_allocator::unlink_free(uint16_t index) ATHENA_NOEXCEPT
	{
		node& entry = nodes_[index];
		const uint16_t bin = entry.bin;
		ATHENA_ASSERT(bin < bin_count);
		if (entry.bin_prev != (uint16_t)ATHENA_INVALID_ID16)
		{
			nodes_[entry.bin_prev].bin_next = entry.bin_next;
		}
		else
		{
			bin_heads_[bin] = entry.bin_next;
		}
		if (entry.bin_next != (uint16_t)ATHENA_INVALID_ID16)
		{
			nodes_[entry.bin_next].bin_prev = entry.bin_prev;
		}
		if (bin_heads_[bin] == (uint16_t)ATHENA_INVALID_ID16)
		{
			used_bins_[bin >> 3] = (uint8_t)(used_bins_[bin >> 3] &
				(uint8_t)~(uint8_t)(1u << (bin & 7u)));
		}
		free_bytes_ -= entry.size;
		entry.bin = 0xFFu;
		entry.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
		entry.bin_next = (uint16_t)ATHENA_INVALID_ID16;
	}

	uint16_t offset_allocator::find_bin(uint32_t bytes) const ATHENA_NOEXCEPT
	{
		uint16_t candidate = detail::offset_bin_round_up(bytes);
		uint16_t top = (uint16_t)(candidate >> 3);
		uint8_t leaf = (uint8_t)(candidate & 7u);
		while (top < 31u)
		{
			const uint8_t mask =
				(uint8_t)(used_bins_[top] & (uint8_t)(0xFFu << leaf));
			if (mask != 0u)
			{
				candidate =
					(uint16_t)((top << 3) | detail::offset_lowest_bit(mask));
				if (detail::offset_bin_size(candidate) >= bytes)
				{
					return candidate;
				}
				leaf = (uint8_t)((candidate & 7u) + 1u);
			}
			else
			{
				++top;
				leaf = 0u;
			}
		}
		return (uint16_t)ATHENA_INVALID_ID16;
	}

	offset_allocator::offset_allocator() ATHENA_NOEXCEPT : resource_(0)
	{
		initialize_empty();
	}

	offset_allocator::offset_allocator(
		memory_resource& resource) ATHENA_NOEXCEPT : resource_(&resource)
	{
		initialize_empty();
	}

	offset_allocator::offset_allocator(offset_allocator&& other) ATHENA_NOEXCEPT
		: resource_(other.resource_)
	{
		initialize_empty();
		move_from(other);
	}

	offset_allocator::~offset_allocator() ATHENA_NOEXCEPT
	{
		release();
	}

	offset_allocator& offset_allocator::operator=(
		offset_allocator&& other) ATHENA_NOEXCEPT
	{
		if (this != &other)
		{
			release();
			resource_ = other.resource_;
			move_from(other);
		}
		return *this;
	}

	athena_status_t offset_allocator::init(memory_resource& resource,
		uint32_t capacity_bytes, uint16_t max_allocations) ATHENA_NOEXCEPT
	{
		release();
		resource_ = &resource;
		return init(capacity_bytes, max_allocations);
	}

	athena_status_t offset_allocator::init(
		uint32_t capacity_bytes, uint16_t max_allocations) ATHENA_NOEXCEPT
	{
		release();
		if ((resource_ == 0) || (capacity_bytes == 0u) ||
			(capacity_bytes == 0xFFFFFFFFu) || (max_allocations == 0u) ||
			(max_allocations > 32767u))
		{
			return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
		}
		const uint32_t count = (uint32_t)max_allocations * 2u + 1u;
		const uint32_t bytes = metadata_bytes(max_allocations);
		void* memory = resource_->allocate(bytes, ATHENA_ALIGNOF(node));
		if (memory == 0)
		{
			record_failure();
			return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
		}
		nodes_ = (node*)memory;
		free_indices_ =
			(uint16_t*)((uint8_t*)memory + (size_t)count * sizeof(node));
		metadata_capacity_ = (uint16_t)count;
		metadata_size_ = bytes;
		max_allocations_ = max_allocations;
		capacity_bytes_ = capacity_bytes;
		clear();
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	void offset_allocator::clear() ATHENA_NOEXCEPT
	{
		if (nodes_ == 0)
		{
			initialize_empty();
			return;
		}
		for (uint16_t index = 0u; index < bin_directory_size; ++index)
		{
			bin_heads_[index] = (uint16_t)ATHENA_INVALID_ID16;
		}
		memset(used_bins_, 0, sizeof(used_bins_));
		for (uint16_t index = 0u; index < metadata_capacity_; ++index)
		{
			node& entry = nodes_[index];
			entry.offset = 0u;
			entry.size = 0u;
			entry.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
			entry.bin_next = (uint16_t)ATHENA_INVALID_ID16;
			entry.neighbor_prev = (uint16_t)ATHENA_INVALID_ID16;
			entry.neighbor_next = (uint16_t)ATHENA_INVALID_ID16;
			entry.generation = 1u;
			entry.bin = 0xFFu;
			entry.used = 0u;
			free_indices_[index] = (uint16_t)(metadata_capacity_ - index - 1u);
		}
		metadata_free_count_ = metadata_capacity_;
		active_allocations_ = 0u;
		free_bytes_ = 0u;
		peak_allocated_bytes_ = 0u;
		allocations_ = 0u;
		deallocations_ = 0u;
		failures_ = 0u;
		enabled_ = 1u;
		const uint16_t initial = insert_free(0u, capacity_bytes_);
		ATHENA_ASSERT(initial != (uint16_t)ATHENA_INVALID_ID16);
		(void)initial;
	}

	void offset_allocator::release() ATHENA_NOEXCEPT
	{
		if ((nodes_ != 0) && (resource_ != 0))
		{
			resource_->deallocate(nodes_, metadata_size_, ATHENA_ALIGNOF(node));
		}
		initialize_empty();
	}

	athena_status_t offset_allocator::set_enabled(
		uint8_t enabled) ATHENA_NOEXCEPT
	{
		if (enabled == 0u)
		{
			enabled_ = 0u;
			return (athena_status_t)ATHENA_STATUS_SUCCESS;
		}
		if (nodes_ == 0)
		{
			return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
		}
		enabled_ = 1u;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	uint8_t offset_allocator::enabled() const ATHENA_NOEXCEPT
	{
		return enabled_;
	}

	uint32_t offset_allocator::capacity_bytes() const ATHENA_NOEXCEPT
	{
		return capacity_bytes_;
	}

	uint32_t offset_allocator::metadata_size() const ATHENA_NOEXCEPT
	{
		return metadata_size_;
	}

	uint16_t offset_allocator::max_allocations() const ATHENA_NOEXCEPT
	{
		return max_allocations_;
	}

	uint16_t offset_allocator::metadata_capacity() const ATHENA_NOEXCEPT
	{
		return metadata_capacity_;
	}

	offset_allocator_stats offset_allocator::stats() const ATHENA_NOEXCEPT
	{
		offset_allocator_stats result;
		result.free_bytes = free_bytes_;
		result.allocated_bytes = capacity_bytes_ - free_bytes_;
		result.peak_allocated_bytes = peak_allocated_bytes_;
		result.allocations = allocations_;
		result.deallocations = deallocations_;
		result.failures = failures_;
		result.active_allocations = active_allocations_;
		result.free_metadata = metadata_free_count_;
		return result;
	}

	uint32_t offset_allocator::largest_free_region() const ATHENA_NOEXCEPT
	{
		uint32_t largest = 0u;
		if (nodes_ != 0)
		{
			for (uint16_t bin = 0u; bin < bin_count; ++bin)
			{
				uint16_t index = bin_heads_[bin];
				while (index != (uint16_t)ATHENA_INVALID_ID16)
				{
					if (nodes_[index].size > largest)
					{
						largest = nodes_[index].size;
					}
					index = nodes_[index].bin_next;
				}
			}
		}
		return largest;
	}

	athena_status_t offset_allocator::allocate(
		uint32_t bytes, offset_allocation& allocation) ATHENA_NOEXCEPT
	{
		if (enabled_ == 0u)
		{
			return fail(
				allocation, (athena_status_t)ATHENA_STATUS_INVALID_STATE);
		}
		if (bytes == 0u)
		{
			return fail(
				allocation, (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT);
		}
		if ((active_allocations_ >= max_allocations_) || (bytes > free_bytes_))
		{
			return fail(
				allocation, (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY);
		}

		uint16_t index = (uint16_t)ATHENA_INVALID_ID16;
		const uint16_t bin = find_bin(bytes);
		if (bin != (uint16_t)ATHENA_INVALID_ID16)
		{
			index = bin_heads_[bin];
			unlink_free(index);
		}
		else
		{
			const uint16_t floor_bin = detail::offset_bin_floor(bytes);
			uint16_t candidate = bin_heads_[floor_bin];
			uint32_t best_size = 0xFFFFFFFFu;
			while (candidate != (uint16_t)ATHENA_INVALID_ID16)
			{
				const node& entry = nodes_[candidate];
				if ((entry.size >= bytes) && (entry.size < best_size))
				{
					index = candidate;
					best_size = entry.size;
				}
				candidate = entry.bin_next;
			}
			if (index != (uint16_t)ATHENA_INVALID_ID16)
			{
				unlink_free(index);
			}
		}
		if (index == (uint16_t)ATHENA_INVALID_ID16)
		{
			return fail(
				allocation, (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY);
		}

		node& selected = nodes_[index];
		const uint32_t total_size = selected.size;
		if ((total_size > bytes) && (metadata_free_count_ == 0u))
		{
			link_free(index);
			return fail(
				allocation, (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY);
		}
		const uint16_t old_next = selected.neighbor_next;
		selected.size = bytes;
		selected.used = 1u;
		selected.bin = 0xFFu;
		selected.bin_prev = (uint16_t)ATHENA_INVALID_ID16;
		selected.bin_next = (uint16_t)ATHENA_INVALID_ID16;
		if (selected.generation == 0u)
		{
			selected.generation = 1u;
		}
		if (total_size > bytes)
		{
			const uint16_t remainder =
				insert_free(selected.offset + bytes, total_size - bytes);
			ATHENA_ASSERT(remainder != (uint16_t)ATHENA_INVALID_ID16);
			nodes_[remainder].neighbor_prev = index;
			nodes_[remainder].neighbor_next = old_next;
			selected.neighbor_next = remainder;
			if (old_next != (uint16_t)ATHENA_INVALID_ID16)
			{
				nodes_[old_next].neighbor_prev = remainder;
			}
		}
		++active_allocations_;
		if (allocations_ != 0xFFFFFFFFu)
		{
			++allocations_;
		}
		const uint32_t allocated = capacity_bytes_ - free_bytes_;
		if (allocated > peak_allocated_bytes_)
		{
			peak_allocated_bytes_ = allocated;
		}
		allocation.offset = selected.offset;
		allocation.metadata = index;
		allocation.generation = selected.generation;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	athena_status_t offset_allocator::free(
		const offset_allocation& allocation) ATHENA_NOEXCEPT
	{
		if (enabled_ == 0u)
		{
			return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
		}
		if (is_valid(allocation) == 0u)
		{
			record_failure();
			return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
		}
		const uint16_t index = allocation.metadata;
		node& entry = nodes_[index];
		entry.used = 0u;
		entry.generation = detail::offset_next_generation(entry.generation);
		if (active_allocations_ != 0u)
		{
			--active_allocations_;
		}
		if (deallocations_ != 0xFFFFFFFFu)
		{
			++deallocations_;
		}

		if ((entry.neighbor_prev != (uint16_t)ATHENA_INVALID_ID16) &&
			(nodes_[entry.neighbor_prev].used == 0u))
		{
			const uint16_t previous = entry.neighbor_prev;
			unlink_free(previous);
			entry.offset = nodes_[previous].offset;
			entry.size += nodes_[previous].size;
			entry.neighbor_prev = nodes_[previous].neighbor_prev;
			recycle_metadata(previous);
		}
		if ((entry.neighbor_next != (uint16_t)ATHENA_INVALID_ID16) &&
			(nodes_[entry.neighbor_next].used == 0u))
		{
			const uint16_t next = entry.neighbor_next;
			unlink_free(next);
			entry.size += nodes_[next].size;
			entry.neighbor_next = nodes_[next].neighbor_next;
			recycle_metadata(next);
		}
		if (entry.neighbor_prev != (uint16_t)ATHENA_INVALID_ID16)
		{
			nodes_[entry.neighbor_prev].neighbor_next = index;
		}
		if (entry.neighbor_next != (uint16_t)ATHENA_INVALID_ID16)
		{
			nodes_[entry.neighbor_next].neighbor_prev = index;
		}
		link_free(index);
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	uint8_t offset_allocator::is_valid(
		const offset_allocation& allocation) const ATHENA_NOEXCEPT
	{
		if ((nodes_ == 0) ||
			(allocation.metadata == (uint16_t)ATHENA_INVALID_ID16) ||
			(allocation.metadata >= metadata_capacity_) ||
			(allocation.generation == 0u))
		{
			return 0u;
		}
		const node& entry = nodes_[allocation.metadata];
		return ((entry.used != 0u) &&
				   (entry.generation == allocation.generation) &&
				   (entry.offset == allocation.offset))
			? 1u
			: 0u;
	}

	uint32_t offset_allocator::allocation_size(
		const offset_allocation& allocation) const ATHENA_NOEXCEPT
	{
		return is_valid(allocation) != 0u ? nodes_[allocation.metadata].size
										  : 0u;
	}

	uint8_t offset_allocator::validate() const ATHENA_NOEXCEPT
	{
		if (nodes_ == 0)
		{
			return (active_allocations_ == 0u) && (free_bytes_ == 0u) ? 1u : 0u;
		}
		uint32_t free_sum = 0u;
		uint32_t used_sum = 0u;
		uint16_t live = 0u;
		uint16_t in_bins = 0u;
		for (uint16_t index = 0u; index < metadata_capacity_; ++index)
		{
			const node& entry = nodes_[index];
			if ((entry.size == 0u) || (entry.generation == 0u))
			{
				if ((entry.used != 0u) || (entry.bin != 0xFFu))
				{
					return 0u;
				}
			}
			if (entry.used != 0u)
			{
				++live;
				used_sum += entry.size;
			}
			else if (entry.bin != 0xFFu)
			{
				free_sum += entry.size;
			}
			if (entry.neighbor_next != (uint16_t)ATHENA_INVALID_ID16)
			{
				const uint16_t next = entry.neighbor_next;
				if ((next >= metadata_capacity_) ||
					(nodes_[next].neighbor_prev != index) ||
					(entry.offset + entry.size != nodes_[next].offset) ||
					((entry.used == 0u) && (nodes_[next].used == 0u)))
				{
					return 0u;
				}
			}
		}
		for (uint16_t index = 0u; index < metadata_free_count_; ++index)
		{
			if (free_indices_[index] >= metadata_capacity_)
			{
				return 0u;
			}
		}
		for (uint16_t bin = 0u; bin < bin_directory_size; ++bin)
		{
			uint16_t index = bin_heads_[bin];
			uint16_t previous = (uint16_t)ATHENA_INVALID_ID16;
			uint16_t steps = 0u;
			const uint8_t expected = index != (uint16_t)ATHENA_INVALID_ID16
				? (uint8_t)(1u << (bin & 7u))
				: 0u;
			if (((bin >= bin_count) &&
					(index != (uint16_t)ATHENA_INVALID_ID16)) ||
				((used_bins_[bin >> 3] & (uint8_t)(1u << (bin & 7u))) !=
					expected))
			{
				return 0u;
			}
			while (index != (uint16_t)ATHENA_INVALID_ID16)
			{
				if ((index >= metadata_capacity_) ||
					(++steps > metadata_capacity_))
				{
					return 0u;
				}
				const node& entry = nodes_[index];
				if ((entry.used != 0u) || (entry.bin != bin) ||
					(entry.bin_prev != previous))
				{
					return 0u;
				}
				previous = index;
				index = entry.bin_next;
				++in_bins;
			}
		}
		return ((live == active_allocations_) &&
				   ((uint32_t)live + in_bins + metadata_free_count_ ==
					   metadata_capacity_) &&
				   (free_sum == free_bytes_) &&
				   (used_sum + free_sum == capacity_bytes_))
			? 1u
			: 0u;
	}

	uint32_t offset_allocator::metadata_bytes(
		uint16_t max_allocations) ATHENA_NOEXCEPT
	{
		if ((max_allocations == 0u) || (max_allocations > 32767u))
		{
			return 0u;
		}
		const uint32_t count = (uint32_t)max_allocations * 2u + 1u;
		return count * ((uint32_t)sizeof(node) + (uint32_t)sizeof(uint16_t));
	}
	#else
	offset_allocator::offset_allocator() ATHENA_NOEXCEPT : resource_(0),
														   enabled_(0u)
	{
	}
	offset_allocator::offset_allocator(
		memory_resource& resource) ATHENA_NOEXCEPT : resource_(&resource),
													 enabled_(0u)
	{
	}
	offset_allocator::offset_allocator(offset_allocator&& other) ATHENA_NOEXCEPT
		: resource_(other.resource_),
		  enabled_(other.enabled_)
	{
		other.enabled_ = 0u;
	}
	offset_allocator::~offset_allocator() ATHENA_NOEXCEPT {}
	offset_allocator& offset_allocator::operator=(
		offset_allocator&& other) ATHENA_NOEXCEPT
	{
		if (this != &other)
		{
			resource_ = other.resource_;
			enabled_ = other.enabled_;
			other.enabled_ = 0u;
		}
		return *this;
	}
	athena_status_t offset_allocator::init(
		memory_resource& resource, uint32_t, uint16_t) ATHENA_NOEXCEPT
	{
		resource_ = &resource;
		return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	}
	athena_status_t offset_allocator::init(uint32_t, uint16_t) ATHENA_NOEXCEPT
	{
		return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	}
	void offset_allocator::clear() ATHENA_NOEXCEPT {}
	void offset_allocator::release() ATHENA_NOEXCEPT
	{
		enabled_ = 0u;
	}
	athena_status_t offset_allocator::set_enabled(
		uint8_t enabled) ATHENA_NOEXCEPT
	{
		enabled_ = 0u;
		return enabled != 0u ? (athena_status_t)ATHENA_STATUS_NOT_COMPILED
							 : (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	uint8_t offset_allocator::enabled() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint32_t offset_allocator::capacity_bytes() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint32_t offset_allocator::metadata_size() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint16_t offset_allocator::max_allocations() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint16_t offset_allocator::metadata_capacity() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	offset_allocator_stats offset_allocator::stats() const ATHENA_NOEXCEPT
	{
		offset_allocator_stats result;
		memset(&result, 0, sizeof(result));
		return result;
	}
	uint32_t offset_allocator::largest_free_region() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	athena_status_t offset_allocator::allocate(
		uint32_t, offset_allocation& allocation) ATHENA_NOEXCEPT
	{
		allocation.offset = 0xFFFFFFFFu;
		allocation.metadata = (uint16_t)ATHENA_INVALID_ID16;
		allocation.generation = 0u;
		return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	}
	athena_status_t offset_allocator::free(
		const offset_allocation&) ATHENA_NOEXCEPT
	{
		return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	}
	uint8_t offset_allocator::is_valid(
		const offset_allocation&) const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint32_t offset_allocator::allocation_size(
		const offset_allocation&) const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint8_t offset_allocator::validate() const ATHENA_NOEXCEPT
	{
		return 0u;
	}
	uint32_t offset_allocator::metadata_bytes(uint16_t) ATHENA_NOEXCEPT
	{
		return 0u;
	}
	#endif
} // namespace athena

/* ======================== END SECTION 20 ================================== */
#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 21 — ADAPTIVE MEMORY AND STREAMING POLICY                          */
/*                                                                            */
/* The policy is deterministic and allocation-free. Callers apply decisions   */
/* to their own pools. Occupancy arrives through frame calls; admit never     */
/* modifies residency except for an approved logical growth target.           */
/* ========================================================================== */

athena_streaming_config_t athena_streaming_config_create(void) ATHENA_NOEXCEPT
{
	athena_streaming_config_t config;
	memset(&config, 0, sizeof(config));
	config.struct_size = (uint16_t)sizeof(config);
	config.struct_version = (uint16_t)ATHENA_STREAMING_CONFIG_VERSION;
	config.warmup_frames = 8u;
	config.budget_bytes = 1024u * 1024u;
	config.reserve_bytes = 64u * 1024u;
	config.initial_capacity_bytes = 64u * 1024u;
	config.large_request_bytes = 256u * 1024u;
	config.stream_chunk_bytes = 64u * 1024u;
	config.mode = (athena_stream_mode_t)ATHENA_STREAM_MODE_ADAPTIVE;
	config.runtime_flags = 0u;
	config.window_size = 8u;
	config.sustain_samples = 3u;
	config.high_threshold = 85u;
	config.low_threshold = 60u;
	config.ema_alpha = 32u;
	config.headroom_percent = 25u;
	return config;
}

	#if ATHENA_STREAMING_POLICY_ENABLED
static uint32_t athena_detail_regular_budget(
	const athena_streaming_policy_t* policy) ATHENA_NOEXCEPT
{
	return policy->config.budget_bytes - policy->config.reserve_bytes;
}

static uint8_t athena_detail_policy_valid(
	const athena_streaming_policy_t* policy) ATHENA_NOEXCEPT
{
	return (policy != 0) && (policy->initialized != 0u) &&
		(policy->struct_size == sizeof(athena_streaming_policy_t)) &&
		(policy->struct_version == ATHENA_STREAMING_POLICY_VERSION);
}

static uint8_t athena_detail_runtime_enabled(
	const athena_streaming_policy_t* policy) ATHENA_NOEXCEPT
{
	if (policy->domain == ATHENA_STREAM_DOMAIN_CPU)
	{
		#if ATHENA_CPU_STREAMING_ENABLED
		return (policy->config.runtime_flags & ATHENA_STREAM_RUNTIME_CPU) != 0u
			? 1u
			: 0u;
		#else
		return 0u;
		#endif
	}
		#if ATHENA_GPU_STREAMING_ENABLED
	return (policy->config.runtime_flags & ATHENA_STREAM_RUNTIME_GPU) != 0u
		? 1u
		: 0u;
		#else
	return 0u;
		#endif
}

static uint16_t athena_detail_percent(
	const athena_streaming_policy_t* policy, uint32_t bytes) ATHENA_NOEXCEPT
{
	const uint32_t budget = athena_detail_regular_budget(policy);
	const uint32_t quantum = budget / 100u;
	if (quantum == 0u)
	{
		return (uint16_t)((bytes * 100u) / budget);
	}
	const uint32_t result = bytes / quantum;
	return (uint16_t)(result > 100u ? 100u : result);
}

static uint32_t athena_detail_ema(
	uint32_t previous, uint32_t sample, uint8_t alpha) ATHENA_NOEXCEPT
{
	if (sample >= previous)
	{
		const uint32_t delta = sample - previous;
		return previous + (delta / 256u) * alpha +
			((delta % 256u) * alpha) / 256u;
	}
	const uint32_t delta = previous - sample;
	return previous -
		((delta / 256u) * alpha + ((delta % 256u) * alpha) / 256u);
}

static uint32_t athena_detail_headroom(
	uint32_t value, uint8_t percent, uint32_t cap) ATHENA_NOEXCEPT
{
	const uint32_t extra =
		(value / 100u) * percent + ((value % 100u) * percent) / 100u;
	return value > cap - extra ? cap : value + extra;
}

static uint8_t athena_detail_sustained(
	const athena_streaming_policy_t* policy, uint8_t high) ATHENA_NOEXCEPT
{
	if (policy->sample_count < policy->config.sustain_samples)
	{
		return 0u;
	}
	for (uint8_t index = 0u; index < policy->config.sustain_samples; ++index)
	{
		const uint8_t sample_index =
			(uint8_t)((policy->sample_index + policy->config.window_size -
						  index - 1u) %
				policy->config.window_size);
		const uint16_t percent =
			athena_detail_percent(policy, policy->samples[sample_index]);
		if ((high != 0u) && (percent < policy->config.high_threshold))
		{
			return 0u;
		}
		if ((high == 0u) && (percent > policy->config.low_threshold))
		{
			return 0u;
		}
	}
	return 1u;
}

static uint32_t athena_detail_recommended(
	const athena_streaming_policy_t* policy, uint32_t incoming) ATHENA_NOEXCEPT
{
	const uint32_t budget = athena_detail_regular_budget(policy);
	if (incoming > budget - policy->window_peak_bytes)
	{
		return budget;
	}
	return athena_detail_headroom(policy->window_peak_bytes + incoming,
		policy->config.headroom_percent, budget);
}

static athena_status_t athena_detail_stream_decision(
	athena_streaming_policy_t* policy, uint32_t bytes, uint8_t flags,
	athena_stream_decision_t* decision) ATHENA_NOEXCEPT
{
	decision->action = (athena_stream_action_t)ATHENA_STREAM_ACTION_STREAM;
	decision->flags = flags;
	decision->target_capacity_bytes = policy->target_capacity_bytes;
	decision->chunk_bytes = bytes < policy->config.stream_chunk_bytes
		? bytes
		: policy->config.stream_chunk_bytes;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_grow_decision(
	athena_streaming_policy_t* policy, uint32_t bytes, uint32_t target,
	athena_stream_decision_t* decision) ATHENA_NOEXCEPT
{
	policy->target_capacity_bytes = target;
	if (policy->growth_count != 0xFFFFFFFFu)
	{
		++policy->growth_count;
	}
	decision->action = (athena_stream_action_t)ATHENA_STREAM_ACTION_GROW;
	decision->flags = (uint8_t)ATHENA_STREAM_DECISION_CAPACITY_LIMITED;
	decision->target_capacity_bytes = target;
	decision->chunk_bytes = 0u;
	(void)bytes;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_reject_decision(
	const athena_streaming_policy_t* policy,
	athena_stream_decision_t* decision) ATHENA_NOEXCEPT
{
	decision->action = (athena_stream_action_t)ATHENA_STREAM_ACTION_REJECT;
	decision->flags = 0u;
	decision->target_capacity_bytes = policy->target_capacity_bytes;
	decision->chunk_bytes = 0u;
	return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
}
	#endif

athena_status_t athena_streaming_policy_init(athena_streaming_policy_t* policy,
	const athena_streaming_config_t* config,
	athena_stream_domain_t domain) ATHENA_NOEXCEPT
{
	#if ATHENA_STREAMING_POLICY_ENABLED
	if (policy == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(policy, 0, sizeof(*policy));
	if ((config == 0) || (config->struct_size < sizeof(*config)) ||
		(config->struct_version != ATHENA_STREAMING_CONFIG_VERSION) ||
		(config->reserved != 0u) || (domain > ATHENA_STREAM_DOMAIN_GPU) ||
		(config->mode > ATHENA_STREAM_MODE_ADAPTIVE) ||
		(config->budget_bytes == 0u) ||
		(config->reserve_bytes >= config->budget_bytes) ||
		(config->initial_capacity_bytes >
			config->budget_bytes - config->reserve_bytes) ||
		(config->stream_chunk_bytes == 0u) ||
		(config->stream_chunk_bytes >
			config->budget_bytes - config->reserve_bytes) ||
		(config->window_size == 0u) ||
		(config->window_size > ATHENA_STREAMING_WINDOW_CAPACITY) ||
		(config->sustain_samples == 0u) ||
		(config->sustain_samples > config->window_size) ||
		(config->warmup_frames < config->sustain_samples) ||
		(config->high_threshold == 0u) || (config->high_threshold > 100u) ||
		(config->low_threshold >= config->high_threshold) ||
		(config->ema_alpha == 0u) || (config->headroom_percent > 50u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint8_t domain_flag = domain == ATHENA_STREAM_DOMAIN_CPU
		? (uint8_t)ATHENA_STREAM_RUNTIME_CPU
		: (uint8_t)ATHENA_STREAM_RUNTIME_GPU;
	if ((config->runtime_flags & (uint8_t)~domain_flag) != 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (domain == ATHENA_STREAM_DOMAIN_CPU)
	{
		#if !ATHENA_CPU_STREAMING_ENABLED
		if ((config->runtime_flags & ATHENA_STREAM_RUNTIME_CPU) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
		}
		#endif
	}
	else
	{
		#if !ATHENA_GPU_STREAMING_ENABLED
		if ((config->runtime_flags & ATHENA_STREAM_RUNTIME_GPU) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
		}
		#endif
	}
	policy->config = *config;
	policy->target_capacity_bytes = config->initial_capacity_bytes;
	policy->recommended_capacity_bytes = config->initial_capacity_bytes;
	policy->struct_size = (uint16_t)sizeof(*policy);
	policy->struct_version = (uint16_t)ATHENA_STREAMING_POLICY_VERSION;
	policy->domain = domain;
	policy->initialized = 1u;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)policy;
	(void)config;
	(void)domain;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_streaming_policy_set_runtime(
	athena_streaming_policy_t* policy, uint8_t runtime_flags) ATHENA_NOEXCEPT
{
	#if ATHENA_STREAMING_POLICY_ENABLED
	if (!athena_detail_policy_valid(policy))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	const uint8_t domain_flag = policy->domain == ATHENA_STREAM_DOMAIN_CPU
		? (uint8_t)ATHENA_STREAM_RUNTIME_CPU
		: (uint8_t)ATHENA_STREAM_RUNTIME_GPU;
	if ((runtime_flags & (uint8_t)~domain_flag) != 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (policy->domain == ATHENA_STREAM_DOMAIN_CPU)
	{
		#if !ATHENA_CPU_STREAMING_ENABLED
		if ((runtime_flags & ATHENA_STREAM_RUNTIME_CPU) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
		}
		#endif
	}
	else
	{
		#if !ATHENA_GPU_STREAMING_ENABLED
		if ((runtime_flags & ATHENA_STREAM_RUNTIME_GPU) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
		}
		#endif
	}
	policy->config.runtime_flags = runtime_flags;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)policy;
	(void)runtime_flags;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_streaming_policy_frame(athena_streaming_policy_t* policy,
	uint32_t regular_bytes, uint32_t reserved_bytes) ATHENA_NOEXCEPT
{
	#if ATHENA_STREAMING_POLICY_ENABLED
	if (!athena_detail_policy_valid(policy))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if ((regular_bytes > athena_detail_regular_budget(policy)) ||
		(reserved_bytes > policy->config.reserve_bytes))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint8_t had_samples = policy->sample_count;
	policy->regular_bytes = regular_bytes;
	policy->reserved_bytes = reserved_bytes;
	const uint32_t total = regular_bytes + reserved_bytes;
	if (total > policy->high_water_bytes)
	{
		policy->high_water_bytes = total;
	}
	if (policy->frame_count < policy->config.warmup_frames)
	{
		++policy->frame_count;
	}
	policy->samples[policy->sample_index] = regular_bytes;
	policy->sample_index =
		(uint8_t)((policy->sample_index + 1u) % policy->config.window_size);
	if (policy->sample_count < policy->config.window_size)
	{
		++policy->sample_count;
	}
	policy->ema_bytes = had_samples == 0u
		? regular_bytes
		: athena_detail_ema(
			  policy->ema_bytes, regular_bytes, policy->config.ema_alpha);
	policy->ema_percent = athena_detail_percent(policy, policy->ema_bytes);
	policy->window_peak_bytes = 0u;
	for (uint8_t index = 0u; index < policy->sample_count; ++index)
	{
		if (policy->samples[index] > policy->window_peak_bytes)
		{
			policy->window_peak_bytes = policy->samples[index];
		}
	}
	policy->recommended_capacity_bytes = athena_detail_headroom(
		policy->window_peak_bytes, policy->config.headroom_percent,
		athena_detail_regular_budget(policy));
	if (athena_detail_sustained(policy, 1u) != 0u)
	{
		policy->high_pressure = 1u;
	}
	else if (athena_detail_sustained(policy, 0u) != 0u)
	{
		policy->high_pressure = 0u;
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)policy;
	(void)regular_bytes;
	(void)reserved_bytes;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_streaming_policy_admit(athena_streaming_policy_t* policy,
	uint32_t bytes, uint8_t hints,
	athena_stream_decision_t* decision) ATHENA_NOEXCEPT
{
	#if ATHENA_STREAMING_POLICY_ENABLED
	if (decision != 0)
	{
		memset(decision, 0, sizeof(*decision));
	}
	if (!athena_detail_policy_valid(policy) || (decision == 0) ||
		(bytes == 0u) || ((hints & 0xC0u) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	decision->target_capacity_bytes = policy->target_capacity_bytes;
	const uint32_t budget = athena_detail_regular_budget(policy);
	if ((hints & (ATHENA_STREAM_HINT_PINNED | ATHENA_STREAM_HINT_IN_FLIGHT)) !=
		0u)
	{
		if ((policy->reserved_bytes > policy->config.reserve_bytes) ||
			(bytes > policy->config.reserve_bytes - policy->reserved_bytes))
		{
			return athena_detail_reject_decision(policy, decision);
		}
		decision->action =
			(athena_stream_action_t)ATHENA_STREAM_ACTION_RESIDENT;
		decision->flags = (uint8_t)ATHENA_STREAM_DECISION_USES_RESERVE;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if ((bytes > budget) || (policy->regular_bytes > budget - bytes))
	{
		if (athena_detail_runtime_enabled(policy) != 0u)
		{
			const uint8_t flags = (uint8_t)(ATHENA_STREAM_DECISION_BYPASS |
				(policy->regular_bytes != 0u
						? (uint8_t)ATHENA_STREAM_DECISION_EVICT
						: (uint8_t)0u));
			return athena_detail_stream_decision(
				policy, bytes, flags, decision);
		}
		return athena_detail_reject_decision(policy, decision);
	}
	const uint32_t needed = policy->regular_bytes + bytes;
	const uint8_t size_bypass = (policy->config.large_request_bytes != 0u) &&
		(bytes >= policy->config.large_request_bytes) &&
		((hints & ATHENA_STREAM_HINT_PERSISTENT) == 0u);
	if ((athena_detail_runtime_enabled(policy) != 0u) &&
		(((hints &
			  (ATHENA_STREAM_HINT_SEQUENTIAL | ATHENA_STREAM_HINT_TRANSIENT)) !=
			 0u) ||
			(size_bypass != 0u)))
	{
		return athena_detail_stream_decision(
			policy, bytes, (uint8_t)ATHENA_STREAM_DECISION_BYPASS, decision);
	}
	if (needed <= policy->target_capacity_bytes)
	{
		decision->action =
			(athena_stream_action_t)ATHENA_STREAM_ACTION_RESIDENT;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	uint8_t can_grow =
		policy->config.mode == ATHENA_STREAM_MODE_GROWTH ? 1u : 0u;
	if ((policy->config.mode == ATHENA_STREAM_MODE_ADAPTIVE) &&
		(policy->high_pressure != 0u) &&
		(policy->frame_count >= policy->config.warmup_frames))
	{
		can_grow = 1u;
	}
	if (can_grow != 0u)
	{
		const uint32_t target = policy->config.mode == ATHENA_STREAM_MODE_GROWTH
			? needed
			: athena_detail_recommended(policy, bytes);
		return athena_detail_grow_decision(policy, bytes, target, decision);
	}
	if (athena_detail_runtime_enabled(policy) != 0u)
	{
		const uint8_t flags = policy->regular_bytes != 0u
			? (uint8_t)ATHENA_STREAM_DECISION_EVICT
			: 0u;
		return athena_detail_stream_decision(policy, bytes, flags, decision);
	}
	return athena_detail_reject_decision(policy, decision);
	#else
	(void)policy;
	(void)bytes;
	(void)hints;
	(void)decision;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_streaming_policy_snapshot(
	const athena_streaming_policy_t* policy,
	athena_streaming_stats_t* stats) ATHENA_NOEXCEPT
{
	#if ATHENA_STREAMING_POLICY_ENABLED
	if (!athena_detail_policy_valid(policy) || (stats == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(stats, 0, sizeof(*stats));
	stats->high_water_bytes = policy->high_water_bytes;
	stats->ema_bytes = policy->ema_bytes;
	stats->window_peak_bytes = policy->window_peak_bytes;
	stats->target_capacity_bytes = policy->target_capacity_bytes;
	stats->recommended_capacity_bytes = policy->recommended_capacity_bytes;
	stats->growth_count = policy->growth_count;
	stats->frame_count = policy->frame_count;
	stats->ema_percent = policy->ema_percent;
	stats->sample_count = policy->sample_count;
	stats->high_pressure = policy->high_pressure;
	stats->runtime_flags = policy->config.runtime_flags;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)policy;
	(void)stats;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

/* ======================== END SECTION 21 ================================== */
#endif

/* ========================================================================== */
/* SECTION 22 — CPU STREAMING DECLARATION                                     */
/*                                                                            */
/* Caller supplies one aligned fixed-layout block and its I/O callback. No    */
/* allocation, file I/O, or waits happen implicitly. Request state is atomic. */
/* Payload views are valid until release_request. Scratch uses two buffers.   */
/* ========================================================================== */

#define ATHENA_CPU_STREAM_CONFIG_VERSION 1u
#define ATHENA_CPU_STREAM_HANDLE_VERSION 1u
#define ATHENA_CPU_STREAM_MAX_REQUESTS 32u

typedef struct athena_cpu_stream_config_t
{
    uint16_t struct_size;
    uint16_t struct_version;
    uint16_t slot_count;
    uint16_t max_requests;
    uint32_t slot_bytes;
    uint32_t scratch_bytes;
    uint8_t runtime_flags;
    uint8_t reserved[3];
} athena_cpu_stream_config_t;

typedef struct athena_cpu_stream_t
{
    void* state;
    uint32_t state_bytes;
    uint16_t struct_size;
    uint16_t struct_version;
} athena_cpu_stream_t;

typedef struct athena_cpu_stream_request_t
{
    uint16_t index;
    uint16_t generation;
} athena_cpu_stream_request_t;

typedef struct athena_cpu_stream_view_t
{
	const uint8_t* data;
	uint32_t offset;
	uint32_t bytes;
	uint16_t resource_id;
	uint16_t flags;
} athena_cpu_stream_view_t;

typedef struct athena_cpu_stream_range_t
{
	uint32_t next_offset;
	uint32_t remaining_bytes;
	uint16_t resource_id;
	uint8_t priority;
	uint8_t hints;
} athena_cpu_stream_range_t;

typedef struct athena_cpu_stream_scratch_view_t
{
	uint8_t* data;
	uint32_t bytes;
	uint8_t index;
	uint8_t reserved[3];
} athena_cpu_stream_scratch_view_t;

typedef struct athena_cpu_stream_stats_t
{
	uint32_t payload_bytes;
	uint32_t scratch_bytes;
	uint32_t completed;
	uint32_t cancelled;
	uint32_t failures;
	uint16_t active_requests;
	uint16_t free_slots;
} athena_cpu_stream_stats_t;

ATHENA_EXTERN_C_BEGIN
athena_status_t athena_cpu_stream_layout(
	const athena_cpu_stream_config_t* config, uint32_t* bytes,
	uint16_t* alignment) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_init(athena_cpu_stream_t* stream,
	void* memory, uint32_t memory_bytes,
	const athena_cpu_stream_config_t* config,
	athena_cpu_stream_read_callback_t read_callback,
	void* user_data) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_set_enabled(
	athena_cpu_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT;
void athena_cpu_stream_release(athena_cpu_stream_t* stream) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_enqueue(athena_cpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t bytes, uint8_t priority,
	uint8_t hints, athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT;

/** Enqueues into an exact caller-selected payload slot. The slot remains owned
 * until cancellation or release_request; callers serialize reuse with leases. */
athena_status_t athena_cpu_stream_enqueue_slot(athena_cpu_stream_t* stream,
	uint16_t slot, uint16_t resource_id, uint32_t offset, uint32_t bytes,
	uint8_t priority, uint8_t hints, athena_cpu_stream_request_t* request)
	ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_pump_io(athena_cpu_stream_t* stream,
	uint16_t max_requests, uint16_t* completed) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_consume(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request,
	athena_cpu_stream_view_t* view) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_cancel(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_release_request(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_range_start(athena_cpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t total_bytes,
	uint8_t priority, uint8_t hints,
	athena_cpu_stream_range_t* range) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_range_next(athena_cpu_stream_t* stream,
	athena_cpu_stream_range_t* range,
	athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_scratch_begin_write(
	athena_cpu_stream_t* stream,
	athena_cpu_stream_scratch_view_t* view) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_scratch_end_write(
	athena_cpu_stream_t* stream, uint8_t index) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_scratch_begin_read(
	athena_cpu_stream_t* stream, uint8_t index,
	athena_cpu_stream_scratch_view_t* view) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_scratch_end_read(
	athena_cpu_stream_t* stream, uint8_t index) ATHENA_NOEXCEPT;
uint8_t athena_cpu_stream_scratch_published_index(
	const athena_cpu_stream_t* stream) ATHENA_NOEXCEPT;
athena_status_t athena_cpu_stream_get_stats(const athena_cpu_stream_t* stream,
	athena_cpu_stream_stats_t* stats) ATHENA_NOEXCEPT;
ATHENA_EXTERN_C_END

/* ======================== END SECTION 22 ================================== */

#if defined(ATHENA_IMPLEMENTATION) && defined(__cplusplus)
	/* ==========================================================================
	 */
	/* SECTION 23 — CPU STREAMING IMPLEMENTATION */
	/* ==========================================================================
	 */

	#if ATHENA_CPU_STREAMING_ENABLED
		#include <atomic>

namespace athena
{
	namespace detail
	{
		enum cpu_request_state
		{
			cpu_request_free = 0,
			cpu_request_pending = 1,
			cpu_request_reading = 2,
			cpu_request_ready = 3,
			cpu_request_in_use = 4,
			cpu_request_cancelled = 5,
			cpu_request_failed = 6,
			cpu_request_allocating = 7
		};

		struct cpu_request
		{
			std::atomic<uint16_t> state;
			uint16_t slot;
			uint16_t generation;
			uint16_t sequence;
			uint16_t resource_id;
			uint32_t offset;
			uint32_t bytes;
			uint8_t priority;
			uint8_t hints;
		};

		struct cpu_stream_state
		{
			cpu_stream_state(const athena_cpu_stream_config_t& stream_config,
				athena_cpu_stream_read_callback_t callback, void* user,
				uint8_t* payload_data, uint8_t* scratch0, uint8_t* scratch1) :
				config(stream_config), read_callback(callback), user_data(user),
				payload(payload_data), next_request(0u), next_slot(0u),
				sequence(0u), completed(0u), cancelled(0u), failures(0u),
				scratch_sequence(0u),
				enabled(stream_config.runtime_flags != 0u ? 1u : 0u),
				next_write(0u), published(0u), scratch_lock(0u)
			{
				scratch[0] = scratch0;
				scratch[1] = scratch1;
				for (uint16_t index = 0u;
					index < ATHENA_CPU_STREAM_MAX_REQUESTS; ++index)
				{
					requests[index].state.store(cpu_request_free);
					requests[index].slot = 0u;
					requests[index].generation = 1u;
					requests[index].sequence = 0u;
					requests[index].resource_id = 0u;
					requests[index].offset = 0u;
					requests[index].bytes = 0u;
					requests[index].priority = 0u;
					requests[index].hints = 0u;
				}
				for (uint16_t index = 0u; index < config.slot_count; ++index)
				{
					slot_owners[index].store((uint16_t)ATHENA_INVALID_ID16);
				}
			}

			athena_cpu_stream_config_t config;
			athena_cpu_stream_read_callback_t read_callback;
			void* user_data;
			uint8_t* payload;
			uint8_t* scratch[2];
			cpu_request requests[ATHENA_CPU_STREAM_MAX_REQUESTS];
			std::atomic<uint16_t> slot_owners[ATHENA_CPU_STREAM_MAX_REQUESTS];
			std::atomic<uint16_t> next_request;
			std::atomic<uint16_t> next_slot;
			std::atomic<uint16_t> sequence;
			std::atomic<uint32_t> completed;
			std::atomic<uint32_t> cancelled;
			std::atomic<uint32_t> failures;
			std::atomic<uint32_t> scratch_sequence;
			std::atomic<uint8_t> enabled;
			std::atomic<uint8_t> next_write;
			std::atomic<uint8_t> published;
			std::atomic<uint8_t> scratch_lock;
		};

		inline uint8_t athena_detail_cpu_stream_valid(
			const athena_cpu_stream_t* stream)
		{
			return (stream != 0) && (stream->state != 0) &&
				(stream->struct_size == sizeof(athena_cpu_stream_t)) &&
				(stream->struct_version == ATHENA_CPU_STREAM_HANDLE_VERSION);
		}

		inline cpu_stream_state* athena_detail_cpu_state(
			athena_cpu_stream_t* stream)
		{
			return (cpu_stream_state*)stream->state;
		}

		inline const cpu_stream_state* athena_detail_cpu_state(
			const athena_cpu_stream_t* stream)
		{
			return (const cpu_stream_state*)stream->state;
		}

		inline uint8_t athena_detail_cpu_config_valid(
			const athena_cpu_stream_config_t* config)
		{
			return (config != 0) &&
				(config->struct_size == sizeof(athena_cpu_stream_config_t)) &&
				(config->struct_version == ATHENA_CPU_STREAM_CONFIG_VERSION) &&
				(config->slot_count != 0u) &&
				(config->max_requests >= config->slot_count) &&
				(config->max_requests <= ATHENA_CPU_STREAM_MAX_REQUESTS) &&
				(config->slot_bytes != 0u) && (config->scratch_bytes != 0u) &&
				((config->runtime_flags &
					 (uint8_t)~ATHENA_STREAM_RUNTIME_CPU) == 0u) &&
				(config->reserved[0] == 0u) && (config->reserved[1] == 0u) &&
				(config->reserved[2] == 0u);
		}

		inline uint16_t athena_detail_cpu_generation(uint16_t value)
		{
			const uint16_t next = (uint16_t)(value + 1u);
			return next != 0u ? next : 1u;
		}

		inline cpu_request* athena_detail_cpu_request(
			cpu_stream_state* state, athena_cpu_stream_request_t request)
		{
			if ((request.index >= state->config.max_requests) ||
				(request.generation == 0u) ||
				(request.generation !=
					state->requests[request.index].generation))
			{
				return 0;
			}
			return &state->requests[request.index];
		}

		inline void athena_detail_cpu_recycle(
			cpu_stream_state* state, uint16_t index)
		{
			cpu_request& request = state->requests[index];
			state->slot_owners[request.slot].store(
				(uint16_t)ATHENA_INVALID_ID16);
			request.generation =
				athena_detail_cpu_generation(request.generation);
			request.state.store(cpu_request_free);
		}
	} // namespace detail
} // namespace athena

athena_status_t athena_cpu_stream_layout(
	const athena_cpu_stream_config_t* config, uint32_t* bytes,
	uint16_t* alignment) ATHENA_NOEXCEPT
{
	if ((bytes == 0) || (alignment == 0) ||
		!athena::detail::athena_detail_cpu_config_valid(config) ||
		(config->slot_bytes > 0xFFFFFFFFu / config->slot_count) ||
		(config->scratch_bytes > 0xFFFFFFFFu / 2u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	*bytes = 0u;
	*alignment = 0u;
	size_t offset =
		(sizeof(athena::detail::cpu_stream_state) + 15u) & ~(size_t)15u;
	offset += (size_t)config->slot_count * config->slot_bytes;
	if (offset > 0xFFFFFFFFu)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	offset = (offset + 15u) & ~(size_t)15u;
	offset += (size_t)config->scratch_bytes * 2u;
	if (offset > 0xFFFFFFFFu)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	*bytes = (uint32_t)((offset + 15u) & ~(size_t)15u);
	*alignment = 16u;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_init(athena_cpu_stream_t* stream,
	void* memory, uint32_t memory_bytes,
	const athena_cpu_stream_config_t* config,
	athena_cpu_stream_read_callback_t read_callback,
	void* user_data) ATHENA_NOEXCEPT
{
	if (stream == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(stream, 0, sizeof(*stream));
	uint32_t layout_bytes = 0u;
	uint16_t alignment = 0u;
	const athena_status_t layout_status =
		athena_cpu_stream_layout(config, &layout_bytes, &alignment);
	if (layout_status != ATHENA_STATUS_SUCCESS)
	{
		return layout_status;
	}
	if ((memory == 0) || (read_callback == 0) ||
		(((uintptr_t)memory & (uintptr_t)(alignment - 1u)) != 0u) ||
		(memory_bytes < layout_bytes))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint8_t* data = (uint8_t*)memory;
	const size_t state_bytes =
		(sizeof(athena::detail::cpu_stream_state) + 15u) & ~(size_t)15u;
	uint8_t* payload = data + state_bytes;
	uint8_t* scratch =
		payload + (size_t)config->slot_count * config->slot_bytes;
	scratch = (uint8_t*)(((uintptr_t)scratch + 15u) & ~(uintptr_t)15u);
	athena::detail::cpu_stream_state* state =
		new (memory) athena::detail::cpu_stream_state(*config, read_callback,
			user_data, payload, scratch, scratch + config->scratch_bytes);
	stream->state = state;
	stream->state_bytes = layout_bytes;
	stream->struct_size = (uint16_t)sizeof(*stream);
	stream->struct_version = (uint16_t)ATHENA_CPU_STREAM_HANDLE_VERSION;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_set_enabled(
	athena_cpu_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::athena_detail_cpu_state(stream)->enabled.store(
		enabled != 0u ? 1u : 0u);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

void athena_cpu_stream_release(athena_cpu_stream_t* stream) ATHENA_NOEXCEPT
{
	if (athena::detail::athena_detail_cpu_stream_valid(stream))
	{
		athena::detail::athena_detail_cpu_state(stream)->~cpu_stream_state();
	}
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
}

static athena_status_t athena_detail_cpu_enqueue(athena_cpu_stream_t* stream,
	uint16_t fixed_slot, uint16_t resource_id, uint32_t offset, uint32_t bytes,
	uint8_t priority, uint8_t hints, athena_cpu_stream_request_t* request)
	ATHENA_NOEXCEPT
{
	if (request != 0)
	{
		request->index = (uint16_t)ATHENA_INVALID_ID16;
		request->generation = 0u;
	}
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) ||
		(request == 0) || (bytes == 0u) || ((hints & 0xC0u) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if ((bytes > state->config.slot_bytes) || (bytes > 0xFFFFFFFFu - offset) ||
		((fixed_slot != (uint16_t)ATHENA_INVALID_ID16) &&
		 (fixed_slot >= state->config.slot_count)))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint16_t start =
		state->next_request.fetch_add(1u) % state->config.max_requests;
	for (uint16_t step = 0u; step < state->config.max_requests; ++step)
	{
		const uint16_t index =
			(uint16_t)((start + step) % state->config.max_requests);
		uint16_t expected = (uint16_t)athena::detail::cpu_request_free;
		if (!state->requests[index].state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::cpu_request_allocating))
		{
			continue;
		}
		uint16_t slot = (uint16_t)ATHENA_INVALID_ID16;
		if (fixed_slot != (uint16_t)ATHENA_INVALID_ID16)
		{
			uint16_t owner = (uint16_t)ATHENA_INVALID_ID16;
			if (state->slot_owners[fixed_slot].compare_exchange_strong(owner, index))
			{
				slot = fixed_slot;
			}
		}
		else
		{
			const uint16_t slot_start =
				state->next_slot.fetch_add(1u) % state->config.slot_count;
			for (uint16_t slot_step = 0u; slot_step < state->config.slot_count;
				++slot_step)
			{
				const uint16_t candidate =
					(uint16_t)((slot_start + slot_step) % state->config.slot_count);
				uint16_t owner = (uint16_t)ATHENA_INVALID_ID16;
				if (state->slot_owners[candidate].compare_exchange_strong(
						owner, index))
				{
					slot = candidate;
					break;
				}
			}
		}
		if (slot == (uint16_t)ATHENA_INVALID_ID16)
		{
			state->requests[index].state.store(
				athena::detail::cpu_request_free);
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		athena::detail::cpu_request& entry = state->requests[index];
		entry.slot = slot;
		entry.sequence = state->sequence.fetch_add(1u);
		entry.resource_id = resource_id;
		entry.offset = offset;
		entry.bytes = bytes;
		entry.priority = priority;
		entry.hints = hints;
		entry.state.store(athena::detail::cpu_request_pending);
		request->index = index;
		request->generation = entry.generation;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	return (athena_status_t)ATHENA_STATUS_BUSY;
}

athena_status_t athena_cpu_stream_enqueue(athena_cpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t bytes, uint8_t priority,
	uint8_t hints, athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	return athena_detail_cpu_enqueue(stream, (uint16_t)ATHENA_INVALID_ID16,
		resource_id, offset, bytes, priority, hints, request);
}

athena_status_t athena_cpu_stream_enqueue_slot(athena_cpu_stream_t* stream,
	uint16_t slot, uint16_t resource_id, uint32_t offset, uint32_t bytes,
	uint8_t priority, uint8_t hints, athena_cpu_stream_request_t* request)
	ATHENA_NOEXCEPT
{
	return athena_detail_cpu_enqueue(stream, slot, resource_id, offset, bytes,
		priority, hints, request);
}

athena_status_t athena_cpu_stream_pump_io(athena_cpu_stream_t* stream,
	uint16_t max_requests, uint16_t* completed) ATHENA_NOEXCEPT
{
	if (completed != 0)
	{
		*completed = 0u;
	}
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) ||
		(completed == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	uint16_t processed = 0u;
	while (processed < max_requests)
	{
		uint16_t selected = (uint16_t)ATHENA_INVALID_ID16;
		uint8_t best_priority = 0u;
		uint16_t best_sequence = 0xFFFFu;
		for (uint16_t index = 0u; index < state->config.max_requests; ++index)
		{
			const athena::detail::cpu_request& entry = state->requests[index];
			if ((entry.state.load() == athena::detail::cpu_request_pending) &&
				((selected == (uint16_t)ATHENA_INVALID_ID16) ||
					(entry.priority > best_priority) ||
					((entry.priority == best_priority) &&
						(entry.sequence < best_sequence))))
			{
				selected = index;
				best_priority = entry.priority;
				best_sequence = entry.sequence;
			}
		}
		if (selected == (uint16_t)ATHENA_INVALID_ID16)
		{
			break;
		}
		athena::detail::cpu_request& entry = state->requests[selected];
		uint16_t expected = (uint16_t)athena::detail::cpu_request_pending;
		if (!entry.state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::cpu_request_reading))
		{
			continue;
		}
		const athena_status_t read_status = state->read_callback(
			state->user_data, entry.resource_id, entry.offset,
			state->payload + (size_t)entry.slot * state->config.slot_bytes,
			entry.bytes);
		const uint16_t current = entry.state.load();
		if (current == athena::detail::cpu_request_cancelled)
		{
			++state->cancelled;
			athena::detail::athena_detail_cpu_recycle(state, selected);
		}
		else if (read_status == ATHENA_STATUS_SUCCESS)
		{
			expected = (uint16_t)athena::detail::cpu_request_reading;
			if (entry.state.compare_exchange_strong(
					expected, (uint16_t)athena::detail::cpu_request_ready))
			{
				++state->completed;
			}
			else
			{
				++state->cancelled;
				athena::detail::athena_detail_cpu_recycle(state, selected);
			}
		}
		else
		{
			expected = (uint16_t)athena::detail::cpu_request_reading;
			if (!entry.state.compare_exchange_strong(
					expected, (uint16_t)athena::detail::cpu_request_failed))
			{
				++state->cancelled;
				athena::detail::athena_detail_cpu_recycle(state, selected);
			}
			else
			{
				++state->failures;
			}
		}
		++processed;
	}
	*completed = processed;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_consume(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request,
	athena_cpu_stream_view_t* view) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) || (view == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(view, 0, sizeof(*view));
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	athena::detail::cpu_request* entry =
		athena::detail::athena_detail_cpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint16_t current = entry->state.load();
	if (current == athena::detail::cpu_request_ready)
	{
		uint16_t expected = (uint16_t)athena::detail::cpu_request_ready;
		if (!entry->state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::cpu_request_in_use))
		{
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		view->data =
			state->payload + (size_t)entry->slot * state->config.slot_bytes;
		view->offset = entry->offset;
		view->bytes = entry->bytes;
		view->resource_id = entry->resource_id;
		view->flags = entry->hints;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if ((current == athena::detail::cpu_request_pending) ||
		(current == athena::detail::cpu_request_reading))
	{
		return (athena_status_t)ATHENA_STATUS_PENDING;
	}
	if (current == athena::detail::cpu_request_cancelled)
	{
		return (athena_status_t)ATHENA_STATUS_CANCELLED;
	}
	if (current == athena::detail::cpu_request_failed)
	{
		return (athena_status_t)ATHENA_STATUS_IO_ERROR;
	}
	if (current == athena::detail::cpu_request_in_use)
	{
		return (athena_status_t)ATHENA_STATUS_BUSY;
	}
	return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
}

athena_status_t athena_cpu_stream_cancel(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	athena::detail::cpu_request* entry =
		athena::detail::athena_detail_cpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint16_t current = entry->state.load();
	if (current == athena::detail::cpu_request_reading)
	{
		entry->state.store(athena::detail::cpu_request_cancelled);
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if (current == athena::detail::cpu_request_in_use)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if (current == athena::detail::cpu_request_cancelled)
	{
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if ((current != athena::detail::cpu_request_pending) &&
		(current != athena::detail::cpu_request_ready) &&
		(current != athena::detail::cpu_request_failed))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint16_t expected = current;
	if (!entry->state.compare_exchange_strong(
			expected, (uint16_t)athena::detail::cpu_request_cancelled))
	{
		return (athena_status_t)ATHENA_STATUS_BUSY;
	}
	++state->cancelled;
	athena::detail::athena_detail_cpu_recycle(state, request.index);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_release_request(athena_cpu_stream_t* stream,
	athena_cpu_stream_request_t request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	athena::detail::cpu_request* entry =
		athena::detail::athena_detail_cpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint16_t expected = (uint16_t)athena::detail::cpu_request_in_use;
	if (!entry->state.compare_exchange_strong(
			expected, (uint16_t)athena::detail::cpu_request_cancelled))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::athena_detail_cpu_recycle(state, request.index);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_range_start(athena_cpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t total_bytes,
	uint8_t priority, uint8_t hints,
	athena_cpu_stream_range_t* range) ATHENA_NOEXCEPT
{
	if (range != 0)
	{
		memset(range, 0, sizeof(*range));
	}
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) ||
		(range == 0) || ((hints & 0xC0u) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (athena::detail::athena_detail_cpu_state(stream)->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if (total_bytes == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	if (total_bytes > 0xFFFFFFFFu - offset)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	range->resource_id = resource_id;
	range->next_offset = offset;
	range->remaining_bytes = total_bytes;
	range->priority = priority;
	range->hints = hints;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_range_next(athena_cpu_stream_t* stream,
	athena_cpu_stream_range_t* range,
	athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) ||
		(range == 0) || (request == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (range->remaining_bytes == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	const athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	const uint32_t chunk = range->remaining_bytes < state->config.slot_bytes
		? range->remaining_bytes
		: state->config.slot_bytes;
	const athena_status_t status =
		athena_cpu_stream_enqueue(stream, range->resource_id,
			range->next_offset, chunk, range->priority, range->hints, request);
	if (status == ATHENA_STATUS_SUCCESS)
	{
		range->next_offset += chunk;
		range->remaining_bytes -= chunk;
	}
	return status;
}

athena_status_t athena_cpu_stream_scratch_begin_write(
	athena_cpu_stream_t* stream,
	athena_cpu_stream_scratch_view_t* view) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) || (view == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(view, 0, sizeof(*view));
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	const uint8_t index = state->next_write.load();
	const uint8_t writer = (uint8_t)(1u << index);
	const uint8_t reader = (uint8_t)(1u << (index + 2u));
	uint8_t expected = state->scratch_lock.load();
	for (;;)
	{
		if ((expected & (uint8_t)(0x03u | reader)) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		if (state->scratch_lock.compare_exchange_weak(
				expected, (uint8_t)(expected | writer)))
		{
			break;
		}
	}
	view->data = state->scratch[index];
	view->bytes = state->config.scratch_bytes;
	view->index = index;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_scratch_end_write(
	athena_cpu_stream_t* stream, uint8_t index) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) || (index > 1u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	const uint8_t writer = (uint8_t)(1u << index);
	if ((state->scratch_lock.load() & writer) == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	state->published.store(index);
	state->next_write.store((uint8_t)(index ^ 1u));
	state->scratch_lock.fetch_and((uint8_t)~writer);
	++state->scratch_sequence;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_scratch_begin_read(
	athena_cpu_stream_t* stream, uint8_t index,
	athena_cpu_stream_scratch_view_t* view) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) ||
		(view == 0) || (index > 1u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(view, 0, sizeof(*view));
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	const uint8_t writer = (uint8_t)(1u << index);
	const uint8_t reader = (uint8_t)(1u << (index + 2u));
	uint8_t expected = state->scratch_lock.load();
	for (;;)
	{
		if ((expected & (writer | reader)) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		if (state->scratch_lock.compare_exchange_weak(
				expected, (uint8_t)(expected | reader)))
		{
			break;
		}
	}
	view->data = state->scratch[index];
	view->bytes = state->config.scratch_bytes;
	view->index = index;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_cpu_stream_scratch_end_read(
	athena_cpu_stream_t* stream, uint8_t index) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) || (index > 1u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	const uint8_t reader = (uint8_t)(1u << (index + 2u));
	if ((state->scratch_lock.load() & reader) == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	state->scratch_lock.fetch_and((uint8_t)~reader);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

uint8_t athena_cpu_stream_scratch_published_index(
	const athena_cpu_stream_t* stream) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream))
	{
		return 0xFFu;
	}
	return athena::detail::athena_detail_cpu_state(stream)->published.load();
}

athena_status_t athena_cpu_stream_get_stats(const athena_cpu_stream_t* stream,
	athena_cpu_stream_stats_t* stats) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_cpu_stream_valid(stream) || (stats == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const athena::detail::cpu_stream_state* state =
		athena::detail::athena_detail_cpu_state(stream);
	memset(stats, 0, sizeof(*stats));
	stats->payload_bytes =
		(uint32_t)state->config.slot_count * state->config.slot_bytes;
	stats->scratch_bytes = state->config.scratch_bytes * 2u;
	stats->completed = state->completed.load();
	stats->cancelled = state->cancelled.load();
	stats->failures = state->failures.load();
	for (uint16_t index = 0u; index < state->config.max_requests; ++index)
	{
		if (state->requests[index].state.load() !=
			athena::detail::cpu_request_free)
		{
			++stats->active_requests;
		}
	}
	for (uint16_t index = 0u; index < state->config.slot_count; ++index)
	{
		if (state->slot_owners[index].load() == (uint16_t)ATHENA_INVALID_ID16)
		{
			++stats->free_slots;
		}
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

	#else
athena_status_t athena_cpu_stream_layout(const athena_cpu_stream_config_t*,
	uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT
{
	if (bytes != 0)
	{
		*bytes = 0u;
	}
	if (alignment != 0)
	{
		*alignment = 0u;
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_init(athena_cpu_stream_t* stream, void*,
	uint32_t, const athena_cpu_stream_config_t*,
	athena_cpu_stream_read_callback_t, void*) ATHENA_NOEXCEPT
{
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_set_enabled(
	athena_cpu_stream_t*, uint8_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
void athena_cpu_stream_release(athena_cpu_stream_t* stream) ATHENA_NOEXCEPT
{
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
}
athena_status_t athena_cpu_stream_enqueue(athena_cpu_stream_t*, uint16_t,
	uint32_t, uint32_t, uint8_t, uint8_t,
	athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	if (request != 0)
	{
		request->index = (uint16_t)ATHENA_INVALID_ID16;
		request->generation = 0u;
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_enqueue_slot(athena_cpu_stream_t*, uint16_t,
	uint16_t, uint32_t, uint32_t, uint8_t, uint8_t,
	athena_cpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	if (request != 0)
	{
		request->index = (uint16_t)ATHENA_INVALID_ID16;
		request->generation = 0u;
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_pump_io(
	athena_cpu_stream_t*, uint16_t, uint16_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_consume(athena_cpu_stream_t*,
	athena_cpu_stream_request_t, athena_cpu_stream_view_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_cancel(
	athena_cpu_stream_t*, athena_cpu_stream_request_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_release_request(
	athena_cpu_stream_t*, athena_cpu_stream_request_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_range_start(athena_cpu_stream_t*, uint16_t,
	uint32_t, uint32_t, uint8_t, uint8_t,
	athena_cpu_stream_range_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_range_next(athena_cpu_stream_t*,
	athena_cpu_stream_range_t*, athena_cpu_stream_request_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_scratch_begin_write(
	athena_cpu_stream_t*, athena_cpu_stream_scratch_view_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_scratch_end_write(
	athena_cpu_stream_t*, uint8_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_scratch_begin_read(athena_cpu_stream_t*,
	uint8_t, athena_cpu_stream_scratch_view_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_cpu_stream_scratch_end_read(
	athena_cpu_stream_t*, uint8_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
uint8_t athena_cpu_stream_scratch_published_index(
	const athena_cpu_stream_t*) ATHENA_NOEXCEPT
{
	return 0xFFu;
}
athena_status_t athena_cpu_stream_get_stats(
	const athena_cpu_stream_t*, athena_cpu_stream_stats_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
	#endif

/* ======================== END SECTION 23 ================================== */
#endif

/* ========================================================================== */
/* SECTION 24 — GPU STREAMING DECLARATION                                     */
/*                                                                            */
/* Fixed-layout metadata and staging memory model for backend upload packets. */
/* The caller owns GPU contexts, command recording, and fence queries. Poll   */
/* never waits. Staging pointers are valid until their submitted fence fires. */
/* Producer packet/submit calls are serialized per request; cancel and poll   */
/* may run on other threads. A cancelled submit only discards staging; it    */
/* does not represent a GPU command and returns ATHENA_STATUS_CANCELLED.      */
/* ========================================================================== */

#define ATHENA_GPU_STREAM_CONFIG_VERSION 1u
#define ATHENA_GPU_STREAM_HANDLE_VERSION 1u
#define ATHENA_GPU_STREAM_MAX_REQUESTS 16u

typedef struct athena_gpu_stream_config_t
{
	uint16_t struct_size;
	uint16_t struct_version;
	uint16_t resident_slots;
	uint16_t max_requests;
	uint16_t staging_slots;
	uint16_t reserved;
	uint32_t page_bytes;
	uint32_t staging_bytes;
	uint8_t runtime_flags;
	uint8_t reserved_flags[3];
} athena_gpu_stream_config_t;

typedef struct athena_gpu_stream_t
{
	void* state;
	uint32_t state_bytes;
	uint16_t struct_size;
	uint16_t struct_version;
} athena_gpu_stream_t;

typedef athena_cpu_stream_request_t athena_gpu_stream_request_t;

typedef struct athena_gpu_stream_packet_t
{
	uint8_t* staging_data;
	uint32_t source_offset;
	uint32_t bytes;
	uint16_t resource_id;
	uint16_t resident_slot;
	uint16_t staging_slot;
	uint16_t generation;
	uint8_t last_chunk;
	uint8_t priority;
	uint8_t reserved[2];
} athena_gpu_stream_packet_t;

typedef struct athena_gpu_stream_view_t
{
	uint32_t offset;
	uint32_t bytes;
	uint16_t resource_id;
	uint16_t resident_slot;
	uint16_t generation;
	uint16_t flags;
} athena_gpu_stream_view_t;

typedef struct athena_gpu_stream_range_t
{
	uint32_t next_offset;
	uint32_t remaining_bytes;
	uint16_t resource_id;
	uint8_t priority;
	uint8_t hints;
} athena_gpu_stream_range_t;

typedef struct athena_gpu_stream_stats_t
{
	uint32_t resident_bytes;
	uint32_t staging_bytes;
	uint32_t peak_staging_bytes;
	uint32_t completed;
	uint32_t cancelled;
	uint16_t active_requests;
	uint16_t free_resident_slots;
	uint16_t free_staging_slots;
	uint16_t reserved;
} athena_gpu_stream_stats_t;

ATHENA_EXTERN_C_BEGIN
athena_status_t athena_gpu_stream_layout(
	const athena_gpu_stream_config_t* config, uint32_t* bytes,
	uint16_t* alignment) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_init(athena_gpu_stream_t* stream,
	void* memory, uint32_t memory_bytes,
	const athena_gpu_stream_config_t* config) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_set_enabled(
	athena_gpu_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT;
void athena_gpu_stream_release(athena_gpu_stream_t* stream) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_upload_begin(athena_gpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t bytes, uint8_t priority,
	uint8_t hints, athena_gpu_stream_request_t* request) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_next_packet(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request,
	athena_gpu_stream_packet_t* packet) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_submit(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request, uint64_t fence) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_poll(athena_gpu_stream_t* stream,
	uint64_t completed_fence, uint16_t* reclaimed_staging,
	uint16_t* ready_requests) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_consume(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request,
	athena_gpu_stream_view_t* view) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_release_request(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_cancel(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_range_start(athena_gpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t total_bytes,
	uint8_t priority, uint8_t hints,
	athena_gpu_stream_range_t* range) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_range_next(athena_gpu_stream_t* stream,
	athena_gpu_stream_range_t* range,
	athena_gpu_stream_request_t* request) ATHENA_NOEXCEPT;
athena_status_t athena_gpu_stream_get_stats(const athena_gpu_stream_t* stream,
	athena_gpu_stream_stats_t* stats) ATHENA_NOEXCEPT;
ATHENA_EXTERN_C_END

/* ======================== END SECTION 24 ================================== */

#if defined(ATHENA_IMPLEMENTATION) && defined(__cplusplus)
	/* ==========================================================================
	 */
	/* SECTION 25 — GPU STREAMING IMPLEMENTATION */
	/* ==========================================================================
	 */

	#if ATHENA_GPU_STREAMING_ENABLED
		#include <atomic>

namespace athena
{
	namespace detail
	{
		enum gpu_request_state
		{
			gpu_request_free = 0,
			gpu_request_staging = 1,
			gpu_request_submitted = 2,
			gpu_request_ready = 3,
			gpu_request_in_use = 4,
			gpu_request_cancelled = 5,
			gpu_request_allocating = 6
		};

		enum gpu_staging_state
		{
			gpu_staging_free = 0,
			gpu_staging_writing = 1,
			gpu_staging_submitted = 2
		};

		struct gpu_request
		{
			std::atomic<uint16_t> state;
			std::atomic<uint32_t> staged;
			std::atomic<uint32_t> submitted;
			std::atomic<uint64_t> max_fence;
			uint16_t resident_slot;
			uint16_t generation;
			uint16_t resource_id;
			uint32_t offset;
			uint32_t size;
			uint8_t priority;
			uint8_t hints;
		};

		struct gpu_staging_slot
		{
			std::atomic<uint16_t> state;
			std::atomic<uint16_t> owner;
			std::atomic<uint16_t> generation;
			std::atomic<uint64_t> fence;
		};

		struct gpu_stream_state
		{
			explicit gpu_stream_state(
				const athena_gpu_stream_config_t& stream_config) :
				config(stream_config), next_request(0u), next_staging(0u),
				producers(0u), staging_in_use(0u), peak_staging(0u),
				completed(0u), cancelled(0u),
				enabled(stream_config.runtime_flags != 0u ? 1u : 0u)
			{
				for (uint16_t index = 0u;
					index < ATHENA_GPU_STREAM_MAX_REQUESTS; ++index)
				{
					requests[index].state.store(gpu_request_free);
					requests[index].staged.store(0u);
					requests[index].submitted.store(0u);
					requests[index].max_fence.store(0u);
					requests[index].resident_slot = 0u;
					requests[index].generation = 1u;
					requests[index].resource_id = 0u;
					requests[index].offset = 0u;
					requests[index].size = 0u;
					requests[index].priority = 0u;
					requests[index].hints = 0u;
					resident_owners[index].store((uint16_t)ATHENA_INVALID_ID16);
					staging[index].state.store(gpu_staging_free);
					staging[index].owner.store((uint16_t)ATHENA_INVALID_ID16);
					staging[index].generation.store(0u);
					staging[index].fence.store(0u);
				}
			}

			athena_gpu_stream_config_t config;
			gpu_request requests[ATHENA_GPU_STREAM_MAX_REQUESTS];
			std::atomic<uint16_t>
				resident_owners[ATHENA_GPU_STREAM_MAX_REQUESTS];
			gpu_staging_slot staging[ATHENA_GPU_STREAM_MAX_REQUESTS];
			std::atomic<uint16_t> next_request;
			std::atomic<uint16_t> next_staging;
			std::atomic<uint16_t> producers;
			std::atomic<uint32_t> staging_in_use;
			std::atomic<uint32_t> peak_staging;
			std::atomic<uint32_t> completed;
			std::atomic<uint32_t> cancelled;
			std::atomic<uint8_t> enabled;
		};

		inline uint8_t athena_detail_gpu_stream_valid(
			const athena_gpu_stream_t* stream)
		{
			return (stream != 0) && (stream->state != 0) &&
				(stream->struct_size == sizeof(athena_gpu_stream_t)) &&
				(stream->struct_version == ATHENA_GPU_STREAM_HANDLE_VERSION);
		}

		inline gpu_stream_state* athena_detail_gpu_state(
			athena_gpu_stream_t* stream)
		{
			return (gpu_stream_state*)stream->state;
		}

		inline const gpu_stream_state* athena_detail_gpu_state(
			const athena_gpu_stream_t* stream)
		{
			return (const gpu_stream_state*)stream->state;
		}

		inline uint8_t athena_detail_gpu_config_valid(
			const athena_gpu_stream_config_t* config)
		{
			return (config != 0) &&
				(config->struct_size == sizeof(athena_gpu_stream_config_t)) &&
				(config->struct_version == ATHENA_GPU_STREAM_CONFIG_VERSION) &&
				(config->resident_slots != 0u) &&
				(config->max_requests >= config->resident_slots) &&
				(config->max_requests <= ATHENA_GPU_STREAM_MAX_REQUESTS) &&
				(config->staging_slots != 0u) &&
				(config->staging_slots <= ATHENA_GPU_STREAM_MAX_REQUESTS) &&
				(config->page_bytes != 0u) && (config->staging_bytes != 0u) &&
				(config->staging_bytes <= config->page_bytes) &&
				((config->runtime_flags &
					 (uint8_t)~ATHENA_STREAM_RUNTIME_GPU) == 0u) &&
				(config->reserved == 0u) && (config->reserved_flags[0] == 0u) &&
				(config->reserved_flags[1] == 0u) &&
				(config->reserved_flags[2] == 0u);
		}

		inline uint16_t athena_detail_gpu_generation(uint16_t value)
		{
			const uint16_t next = (uint16_t)(value + 1u);
			return next != 0u ? next : 1u;
		}

		inline gpu_request* athena_detail_gpu_request(
			gpu_stream_state* state, athena_gpu_stream_request_t request)
		{
			if ((request.index >= state->config.max_requests) ||
				(request.generation == 0u) ||
				(request.generation !=
					state->requests[request.index].generation))
			{
				return 0;
			}
			return &state->requests[request.index];
		}

		inline void athena_detail_gpu_recycle(
			gpu_stream_state* state, uint16_t index)
		{
			gpu_request& request = state->requests[index];
			state->resident_owners[request.resident_slot].store(
				(uint16_t)ATHENA_INVALID_ID16);
			request.generation =
				athena_detail_gpu_generation(request.generation);
			request.state.store(gpu_request_free);
		}

		inline void athena_detail_gpu_free_staging(gpu_stream_state* state,
			uint16_t request_index, uint16_t generation)
		{
			for (uint16_t index = 0u; index < state->config.staging_slots;
				++index)
			{
				gpu_staging_slot& slot = state->staging[index];
				if ((slot.state.load() != gpu_staging_free) &&
					(slot.owner.load() == request_index) &&
					(slot.generation.load() == generation))
				{
					slot.owner.store((uint16_t)ATHENA_INVALID_ID16);
					slot.state.store(gpu_staging_free);
					state->staging_in_use -= state->config.staging_bytes;
				}
			}
		}

		inline uint8_t athena_detail_gpu_producer_enter(gpu_stream_state* state,
			uint16_t index, uint16_t generation, uint8_t allow_cancelled)
		{
			state->producers.fetch_add(1u);
			const uint16_t current = state->requests[index].state.load();
			if ((state->requests[index].generation != generation) ||
				((current != gpu_request_staging) &&
					((allow_cancelled == 0u) ||
						(current != gpu_request_cancelled))))
			{
				state->producers.fetch_sub(1u);
				return 0u;
			}
			return 1u;
		}

		inline void athena_detail_gpu_producer_leave(
			gpu_stream_state* state, uint16_t index)
		{
			if ((state->producers.fetch_sub(1u) == 1u) &&
				(state->requests[index].state.load() ==
					gpu_request_cancelled) &&
				(state->requests[index].staged.load() == 0u))
			{
				const uint16_t generation = state->requests[index].generation;
				athena::detail::athena_detail_gpu_free_staging(
					state, index, generation);
				athena::detail::athena_detail_gpu_recycle(state, index);
			}
		}
	} // namespace detail
} // namespace athena

athena_status_t athena_gpu_stream_layout(
	const athena_gpu_stream_config_t* config, uint32_t* bytes,
	uint16_t* alignment) ATHENA_NOEXCEPT
{
	if ((bytes == 0) || (alignment == 0) ||
		!athena::detail::athena_detail_gpu_config_valid(config) ||
		(config->page_bytes > 0xFFFFFFFFu / config->resident_slots) ||
		(config->staging_bytes > 0xFFFFFFFFu / config->staging_slots))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const size_t state_size =
		(sizeof(athena::detail::gpu_stream_state) + 15u) & ~(size_t)15u;
	const size_t payload =
		(size_t)config->staging_slots * config->staging_bytes;
	const size_t total = (state_size + payload + 15u) & ~(size_t)15u;
	if (total > 0xFFFFFFFFu)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	*bytes = (uint32_t)total;
	*alignment = 16u;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_init(athena_gpu_stream_t* stream,
	void* memory, uint32_t memory_bytes,
	const athena_gpu_stream_config_t* config) ATHENA_NOEXCEPT
{
	if (stream == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(stream, 0, sizeof(*stream));
	uint32_t layout_bytes = 0u;
	uint16_t alignment = 0u;
	const athena_status_t status =
		athena_gpu_stream_layout(config, &layout_bytes, &alignment);
	if (status != ATHENA_STATUS_SUCCESS)
	{
		return status;
	}
	if ((memory == 0) ||
		(((uintptr_t)memory & (uintptr_t)(alignment - 1u)) != 0u) ||
		(memory_bytes < layout_bytes))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		new (memory) athena::detail::gpu_stream_state(*config);
	stream->state = state;
	stream->state_bytes = layout_bytes;
	stream->struct_size = (uint16_t)sizeof(*stream);
	stream->struct_version = (uint16_t)ATHENA_GPU_STREAM_HANDLE_VERSION;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_set_enabled(
	athena_gpu_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::athena_detail_gpu_state(stream)->enabled.store(
		enabled != 0u ? 1u : 0u);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

void athena_gpu_stream_release(athena_gpu_stream_t* stream) ATHENA_NOEXCEPT
{
	if (athena::detail::athena_detail_gpu_stream_valid(stream))
	{
		athena::detail::athena_detail_gpu_state(stream)->~gpu_stream_state();
	}
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
}

athena_status_t athena_gpu_stream_upload_begin(athena_gpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t bytes, uint8_t priority,
	uint8_t hints, athena_gpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	if (request != 0)
	{
		request->index = (uint16_t)ATHENA_INVALID_ID16;
		request->generation = 0u;
	}
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(request == 0) || (bytes == 0u) || ((hints & 0xC0u) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if ((bytes > state->config.page_bytes) || (bytes > 0xFFFFFFFFu - offset))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint16_t start =
		state->next_request.fetch_add(1u) % state->config.max_requests;
	for (uint16_t step = 0u; step < state->config.max_requests; ++step)
	{
		const uint16_t index =
			(uint16_t)((start + step) % state->config.max_requests);
		uint16_t expected = (uint16_t)athena::detail::gpu_request_free;
		if (!state->requests[index].state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::gpu_request_allocating))
		{
			continue;
		}
		const uint16_t resident_start =
			state->next_staging.fetch_add(1u) % state->config.resident_slots;
		uint16_t resident = (uint16_t)ATHENA_INVALID_ID16;
		for (uint16_t slot_step = 0u; slot_step < state->config.resident_slots;
			++slot_step)
		{
			const uint16_t candidate = (uint16_t)((resident_start + slot_step) %
				state->config.resident_slots);
			uint16_t owner = (uint16_t)ATHENA_INVALID_ID16;
			if (state->resident_owners[candidate].compare_exchange_strong(
					owner, index))
			{
				resident = candidate;
				break;
			}
		}
		if (resident == (uint16_t)ATHENA_INVALID_ID16)
		{
			state->requests[index].state.store(
				athena::detail::gpu_request_free);
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		athena::detail::gpu_request& entry = state->requests[index];
		entry.resident_slot = resident;
		entry.resource_id = resource_id;
		entry.offset = offset;
		entry.size = bytes;
		entry.priority = priority;
		entry.hints = hints;
		entry.staged.store(0u);
		entry.submitted.store(0u);
		entry.max_fence.store(0u);
		entry.state.store(athena::detail::gpu_request_staging);
		request->index = index;
		request->generation = entry.generation;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	return (athena_status_t)ATHENA_STATUS_BUSY;
}

athena_status_t athena_gpu_stream_next_packet(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request,
	athena_gpu_stream_packet_t* packet) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(packet == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(packet, 0, sizeof(*packet));
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::gpu_request* entry =
		athena::detail::athena_detail_gpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (entry->state.load() == athena::detail::gpu_request_cancelled)
	{
		return (athena_status_t)ATHENA_STATUS_CANCELLED;
	}
	if (entry->state.load() == athena::detail::gpu_request_in_use)
	{
		return (athena_status_t)ATHENA_STATUS_BUSY;
	}
	if (entry->state.load() != athena::detail::gpu_request_staging)
	{
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	if (!athena::detail::athena_detail_gpu_producer_enter(
			state, request.index, request.generation, 0u))
	{
		return (athena_status_t)ATHENA_STATUS_CANCELLED;
	}
	const uint32_t staged = entry->staged.load();
	if (staged == entry->size)
	{
		athena::detail::athena_detail_gpu_producer_leave(state, request.index);
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	uint16_t selected = (uint16_t)ATHENA_INVALID_ID16;
	for (uint16_t index = 0u; index < state->config.staging_slots; ++index)
	{
		uint16_t expected = (uint16_t)athena::detail::gpu_staging_free;
		if (state->staging[index].state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::gpu_staging_writing))
		{
			selected = index;
			break;
		}
	}
	if (selected == (uint16_t)ATHENA_INVALID_ID16)
	{
		athena::detail::athena_detail_gpu_producer_leave(state, request.index);
		return (athena_status_t)ATHENA_STATUS_BUSY;
	}
	athena::detail::gpu_staging_slot& slot = state->staging[selected];
	slot.owner.store(request.index);
	slot.generation.store(request.generation);
	slot.fence.store(0u);
	state->staging_in_use += state->config.staging_bytes;
	const uint32_t in_use = state->staging_in_use.load();
	if (in_use > state->peak_staging.load())
	{
		state->peak_staging.store(in_use);
	}
	const uint32_t chunk = entry->size - staged < state->config.staging_bytes
		? entry->size - staged
		: state->config.staging_bytes;
	packet->staging_data = (uint8_t*)state +
		((sizeof(athena::detail::gpu_stream_state) + 15u) & ~(size_t)15u) +
		(size_t)selected * state->config.staging_bytes;
	packet->source_offset = entry->offset + staged;
	packet->bytes = chunk;
	packet->resource_id = entry->resource_id;
	packet->resident_slot = entry->resident_slot;
	packet->staging_slot = selected;
	packet->generation = request.generation;
	packet->last_chunk = (uint8_t)(staged + chunk == entry->size ? 1u : 0u);
	packet->priority = entry->priority;
	entry->staged.fetch_add(chunk);
	const uint16_t current = entry->state.load();
	athena::detail::athena_detail_gpu_producer_leave(state, request.index);
	return current == athena::detail::gpu_request_cancelled
		? (athena_status_t)ATHENA_STATUS_CANCELLED
		: (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_submit(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request, uint64_t fence) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(fence == 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	if (state->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::gpu_request* entry =
		athena::detail::athena_detail_gpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((entry->state.load() == athena::detail::gpu_request_ready) ||
		(entry->state.load() == athena::detail::gpu_request_in_use))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if (!athena::detail::athena_detail_gpu_producer_enter(
			state, request.index, request.generation, 1u))
	{
		return (athena_status_t)ATHENA_STATUS_CANCELLED;
	}
	const uint32_t staged = entry->staged.load();
	if (staged == entry->submitted.load())
	{
		athena::detail::athena_detail_gpu_producer_leave(state, request.index);
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	for (uint16_t index = 0u; index < state->config.staging_slots; ++index)
	{
		athena::detail::gpu_staging_slot& slot = state->staging[index];
		if ((slot.state.load() == athena::detail::gpu_staging_writing) &&
			(slot.owner.load() == request.index) &&
			(slot.generation.load() == request.generation))
		{
			slot.fence.store(fence);
			slot.state.store(athena::detail::gpu_staging_submitted);
		}
	}
	if (fence > entry->max_fence.load())
	{
		entry->max_fence.store(fence);
	}
	entry->submitted.store(staged);
	const uint16_t current = entry->state.load();
	if ((staged == entry->size) &&
		(current != athena::detail::gpu_request_cancelled))
	{
		entry->state.store(athena::detail::gpu_request_submitted);
	}
	athena::detail::athena_detail_gpu_producer_leave(state, request.index);
	return current == athena::detail::gpu_request_cancelled
		? (athena_status_t)ATHENA_STATUS_CANCELLED
		: (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_poll(athena_gpu_stream_t* stream,
	uint64_t completed_fence, uint16_t* reclaimed_staging,
	uint16_t* ready_requests) ATHENA_NOEXCEPT
{
	if (reclaimed_staging != 0)
	{
		*reclaimed_staging = 0u;
	}
	if (ready_requests != 0)
	{
		*ready_requests = 0u;
	}
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(reclaimed_staging == 0) || (ready_requests == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	for (uint16_t index = 0u; index < state->config.staging_slots; ++index)
	{
		athena::detail::gpu_staging_slot& slot = state->staging[index];
		if ((slot.state.load() == athena::detail::gpu_staging_submitted) &&
			(slot.fence.load() <= completed_fence))
		{
			slot.owner.store((uint16_t)ATHENA_INVALID_ID16);
			slot.state.store(athena::detail::gpu_staging_free);
			state->staging_in_use -= state->config.staging_bytes;
			++(*reclaimed_staging);
		}
	}
	for (uint16_t index = 0u; index < state->config.max_requests; ++index)
	{
		athena::detail::gpu_request& entry = state->requests[index];
		const uint16_t current = entry.state.load();
		if ((current == athena::detail::gpu_request_cancelled) &&
			(state->producers.load() == 0u) &&
			(entry.submitted.load() == entry.staged.load()) &&
			(entry.max_fence.load() <= completed_fence))
		{
			athena::detail::athena_detail_gpu_free_staging(
				state, index, entry.generation);
			athena::detail::athena_detail_gpu_recycle(state, index);
		}
		else if ((current == athena::detail::gpu_request_submitted) &&
			(entry.submitted.load() == entry.size) &&
			(entry.max_fence.load() <= completed_fence))
		{
			uint16_t expected = (uint16_t)athena::detail::gpu_request_submitted;
			if (entry.state.compare_exchange_strong(
					expected, (uint16_t)athena::detail::gpu_request_ready))
			{
				++state->completed;
				++(*ready_requests);
			}
		}
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_consume(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request,
	athena_gpu_stream_view_t* view) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) || (view == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(view, 0, sizeof(*view));
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	athena::detail::gpu_request* entry =
		athena::detail::athena_detail_gpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint16_t current = entry->state.load();
	if (current == athena::detail::gpu_request_ready)
	{
		uint16_t expected = (uint16_t)athena::detail::gpu_request_ready;
		if (!entry->state.compare_exchange_strong(
				expected, (uint16_t)athena::detail::gpu_request_in_use))
		{
			return (athena_status_t)ATHENA_STATUS_BUSY;
		}
		view->offset = entry->offset;
		view->bytes = entry->size;
		view->resource_id = entry->resource_id;
		view->resident_slot = entry->resident_slot;
		view->generation = entry->generation;
		view->flags = entry->hints;
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if (current == athena::detail::gpu_request_cancelled)
	{
		return (athena_status_t)ATHENA_STATUS_CANCELLED;
	}
	if (current == athena::detail::gpu_request_in_use)
	{
		return (athena_status_t)ATHENA_STATUS_BUSY;
	}
	if ((current == athena::detail::gpu_request_staging) ||
		(current == athena::detail::gpu_request_submitted))
	{
		return (athena_status_t)ATHENA_STATUS_PENDING;
	}
	return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
}

athena_status_t athena_gpu_stream_release_request(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	athena::detail::gpu_request* entry =
		athena::detail::athena_detail_gpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint16_t expected = (uint16_t)athena::detail::gpu_request_in_use;
	if (!entry->state.compare_exchange_strong(
			expected, (uint16_t)athena::detail::gpu_request_cancelled))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena::detail::athena_detail_gpu_recycle(state, request.index);
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_cancel(athena_gpu_stream_t* stream,
	athena_gpu_stream_request_t request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	athena::detail::gpu_request* entry =
		athena::detail::athena_detail_gpu_request(state, request);
	if (entry == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	uint16_t current = entry->state.load();
	if (current == athena::detail::gpu_request_cancelled)
	{
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	if (current == athena::detail::gpu_request_in_use)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if ((current != athena::detail::gpu_request_staging) &&
		(current != athena::detail::gpu_request_submitted) &&
		(current != athena::detail::gpu_request_ready))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint8_t was_ready =
		current == athena::detail::gpu_request_ready ? 1u : 0u;
	entry->state.store(athena::detail::gpu_request_cancelled);
	++state->cancelled;
	if ((was_ready != 0u) ||
		((state->producers.load() == 0u) && (entry->staged.load() == 0u)))
	{
		athena::detail::athena_detail_gpu_free_staging(
			state, request.index, request.generation);
		athena::detail::athena_detail_gpu_recycle(state, request.index);
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_range_start(athena_gpu_stream_t* stream,
	uint16_t resource_id, uint32_t offset, uint32_t total_bytes,
	uint8_t priority, uint8_t hints,
	athena_gpu_stream_range_t* range) ATHENA_NOEXCEPT
{
	if (range != 0)
	{
		memset(range, 0, sizeof(*range));
	}
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(range == 0) || ((hints & 0xC0u) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (athena::detail::athena_detail_gpu_state(stream)->enabled.load() == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	if (total_bytes == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	if (total_bytes > 0xFFFFFFFFu - offset)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	range->resource_id = resource_id;
	range->next_offset = offset;
	range->remaining_bytes = total_bytes;
	range->priority = priority;
	range->hints = hints;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_gpu_stream_range_next(athena_gpu_stream_t* stream,
	athena_gpu_stream_range_t* range,
	athena_gpu_stream_request_t* request) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) ||
		(range == 0) || (request == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (range->remaining_bytes == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
	}
	const athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	const uint32_t chunk = range->remaining_bytes < state->config.page_bytes
		? range->remaining_bytes
		: state->config.page_bytes;
	const athena_status_t status =
		athena_gpu_stream_upload_begin(stream, range->resource_id,
			range->next_offset, chunk, range->priority, range->hints, request);
	if (status == ATHENA_STATUS_SUCCESS)
	{
		range->next_offset += chunk;
		range->remaining_bytes -= chunk;
	}
	return status;
}

athena_status_t athena_gpu_stream_get_stats(const athena_gpu_stream_t* stream,
	athena_gpu_stream_stats_t* stats) ATHENA_NOEXCEPT
{
	if (!athena::detail::athena_detail_gpu_stream_valid(stream) || (stats == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const athena::detail::gpu_stream_state* state =
		athena::detail::athena_detail_gpu_state(stream);
	memset(stats, 0, sizeof(*stats));
	stats->resident_bytes =
		(uint32_t)state->config.resident_slots * state->config.page_bytes;
	stats->staging_bytes =
		(uint32_t)state->config.staging_slots * state->config.staging_bytes;
	stats->peak_staging_bytes = state->peak_staging.load();
	stats->completed = state->completed.load();
	stats->cancelled = state->cancelled.load();
	for (uint16_t index = 0u; index < state->config.max_requests; ++index)
	{
		if (state->requests[index].state.load() !=
			athena::detail::gpu_request_free)
		{
			++stats->active_requests;
		}
	}
	for (uint16_t index = 0u; index < state->config.resident_slots; ++index)
	{
		if (state->resident_owners[index].load() ==
			(uint16_t)ATHENA_INVALID_ID16)
		{
			++stats->free_resident_slots;
		}
	}
	for (uint16_t index = 0u; index < state->config.staging_slots; ++index)
	{
		if (state->staging[index].state.load() ==
			athena::detail::gpu_staging_free)
		{
			++stats->free_staging_slots;
		}
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

	#else
athena_status_t athena_gpu_stream_layout(const athena_gpu_stream_config_t*,
	uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT
{
	if (bytes != 0)
	{
		*bytes = 0u;
	}
	if (alignment != 0)
	{
		*alignment = 0u;
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_init(athena_gpu_stream_t* stream, void*,
	uint32_t, const athena_gpu_stream_config_t*) ATHENA_NOEXCEPT
{
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_set_enabled(
	athena_gpu_stream_t*, uint8_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
void athena_gpu_stream_release(athena_gpu_stream_t* stream) ATHENA_NOEXCEPT
{
	if (stream != 0)
	{
		memset(stream, 0, sizeof(*stream));
	}
}
athena_status_t athena_gpu_stream_upload_begin(athena_gpu_stream_t*, uint16_t,
	uint32_t, uint32_t, uint8_t, uint8_t,
	athena_gpu_stream_request_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_next_packet(athena_gpu_stream_t*,
	athena_gpu_stream_request_t, athena_gpu_stream_packet_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_submit(
	athena_gpu_stream_t*, athena_gpu_stream_request_t, uint64_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_poll(
	athena_gpu_stream_t*, uint64_t, uint16_t*, uint16_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_consume(athena_gpu_stream_t*,
	athena_gpu_stream_request_t, athena_gpu_stream_view_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_release_request(
	athena_gpu_stream_t*, athena_gpu_stream_request_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_cancel(
	athena_gpu_stream_t*, athena_gpu_stream_request_t) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_range_start(athena_gpu_stream_t*, uint16_t,
	uint32_t, uint32_t, uint8_t, uint8_t,
	athena_gpu_stream_range_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_range_next(athena_gpu_stream_t*,
	athena_gpu_stream_range_t*, athena_gpu_stream_request_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_gpu_stream_get_stats(
	const athena_gpu_stream_t*, athena_gpu_stream_stats_t*) ATHENA_NOEXCEPT
{
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
	#endif

/* ======================== END SECTION 25 ================================== */
#endif

#ifdef ATHENA_IMPLEMENTATION
	/* ==========================================================================
	 */
	/* SECTION 26 — PACKAGE DIRECTORY IMPLEMENTATION */
	/* ==========================================================================
	 */

	#if ATHENA_PACKAGE_LOADER_ENABLED || ATHENA_BAKER_ENABLED
static uint8_t athena_detail_known_section(uint16_t id) ATHENA_NOEXCEPT
{
	return (id >= ATHENA_PACKAGE_SECTION_DOM) &&
		(id <= ATHENA_PACKAGE_SECTION_PAINT);
}

static athena_status_t athena_detail_section_validate(
	const athena_binary_header_t* header,
	const athena_package_section_t* record,
	uint32_t payload_size) ATHENA_NOEXCEPT
{
	const uint16_t known_flags = ATHENA_PACKAGE_SECTION_REQUIRED |
		ATHENA_PACKAGE_SECTION_CHUNKED | ATHENA_PACKAGE_SECTION_EXTERNAL |
		ATHENA_PACKAGE_SECTION_COMPRESSED |
		ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE;
	if ((record->flags & ATHENA_PACKAGE_SECTION_REQUIRED) != 0u)
	{
		if (!athena_detail_known_section(record->id))
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_SECTION;
		}
		if ((record->flags & (uint16_t)~known_flags) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
		}
	}
	if ((record->version != ATHENA_PACKAGE_SECTION_VERSION) ||
		(record->reserved != 0u) || (record->stride == 0u) ||
		(((record->flags & ATHENA_PACKAGE_SECTION_EXTERNAL) == 0u) &&
		 ((record->offset < header->reserved[0]) ||
		  (record->offset > payload_size) ||
		  (record->size > payload_size - record->offset))) ||
		(((record->flags & ATHENA_PACKAGE_SECTION_EXTERNAL) != 0u) &&
		 (record->size > 0xFFFFFFFFu - record->offset)))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((record->alignment == 0u) || (record->alignment > 64u) ||
		(record->alignment > header->payload_alignment) ||
		((record->alignment & (record->alignment - 1u)) != 0u) ||
		((record->offset % record->alignment) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((record->flags & ATHENA_PACKAGE_SECTION_COMPRESSED) != 0u)
	{
		if ((uint32_t)record->count * record->stride < record->size)
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
		}
	}
	else if ((record->size % record->stride != 0u) ||
		(record->size / record->stride != record->count))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((record->flags & ATHENA_PACKAGE_SECTION_CHUNKED) != 0u)
	{
		if ((record->chunk_count == 0u) ||
			(record->chunk_count > record->count))
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
		}
	}
	else if (record->chunk_count != (record->count != 0u ? 1u : 0u))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((record->flags & ATHENA_PACKAGE_SECTION_EXTERNAL) != 0u)
	{
		if ((header->package_flags & ATHENA_PACKAGE_SELF_CONTAINED) != 0u)
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
		}
		if ((header->package_flags & ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES) ==
			0u)
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
		}
	}
	if (((record->flags & ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE) != 0u) &&
		((header->package_flags & ATHENA_PACKAGE_HAS_RUNTIME_SOURCES) == 0u))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}
	#endif

athena_status_t athena_package_directory_validate(
	const athena_binary_header_t* header, const void* payload,
	uint32_t payload_size) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	if ((header == 0) || ((payload_size != 0u) && (payload == 0)))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const athena_status_t header_status = athena_binary_header_validate(header);
	if (header_status != ATHENA_STATUS_SUCCESS)
	{
		return header_status;
	}
	if (header->section_count > ATHENA_PACKAGE_MAX_SECTIONS)
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((payload_size != header->payload_size) ||
		(header->reserved[0] !=
			(uint32_t)header->section_count *
				ATHENA_PACKAGE_SECTION_RECORD_SIZE) ||
		(header->reserved[0] > payload_size))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((payload_size != 0u) &&
		(((uintptr_t)payload & (uintptr_t)(header->payload_alignment - 1u)) !=
			0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint8_t* bytes = (const uint8_t*)payload;
	for (uint16_t index = 0u; index < header->section_count; ++index)
	{
		athena_package_section_t record;
		memcpy(&record,
			bytes + (size_t)index * ATHENA_PACKAGE_SECTION_RECORD_SIZE,
			sizeof(record));
		const athena_status_t status =
			athena_detail_section_validate(header, &record, payload_size);
		if (status != ATHENA_STATUS_SUCCESS)
		{
			return status;
		}
		for (uint16_t previous = 0u; previous < index; ++previous)
		{
			athena_package_section_t other;
			memcpy(&other,
				bytes + (size_t)previous * ATHENA_PACKAGE_SECTION_RECORD_SIZE,
				sizeof(other));
			if (other.id == record.id)
			{
				return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
			}
		}
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)header;
	(void)payload;
	(void)payload_size;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

uint8_t athena_package_section_find(const athena_binary_header_t* header,
	const void* payload, uint16_t section_id,
	athena_package_section_t* section) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	if ((header == 0) || (payload == 0) || (section == 0) ||
		(header->reserved[0] !=
			(uint32_t)header->section_count *
				ATHENA_PACKAGE_SECTION_RECORD_SIZE) ||
		(header->reserved[0] > header->payload_size))
	{
		return 0u;
	}
	const uint8_t* bytes = (const uint8_t*)payload;
	for (uint16_t index = 0u; index < header->section_count; ++index)
	{
		athena_package_section_t record;
		memcpy(&record,
			bytes + (size_t)index * ATHENA_PACKAGE_SECTION_RECORD_SIZE,
			sizeof(record));
		if (record.id == section_id)
		{
			*section = record;
			return 1u;
		}
	}
	return 0u;
	#else
	(void)header;
	(void)payload;
	(void)section_id;
	(void)section;
	return 0u;
	#endif
}

athena_status_t athena_package_section_view(
	const athena_binary_header_t* header, const void* payload,
	const athena_package_section_t* section,
	athena_package_section_view_t* view) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	if ((header == 0) || (payload == 0) || (section == 0) || (view == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	athena_package_section_t actual;
	if (athena_package_section_find(header, payload, section->id, &actual) ==
		0u)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (memcmp(&actual, section, sizeof(actual)) != 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((actual.flags & ATHENA_PACKAGE_SECTION_EXTERNAL) != 0u)
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
	}
	memset(view, 0, sizeof(*view));
	view->data =
		actual.size != 0u ? (const uint8_t*)payload + actual.offset : 0;
	view->size = actual.size;
	view->count = actual.count;
	view->chunk_count = actual.chunk_count;
	view->stride = actual.stride;
	view->flags = actual.flags;
	view->version = actual.version;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)header;
	(void)payload;
	(void)section;
	(void)view;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

	#if ATHENA_PACKAGE_LOADER_ENABLED
static uint8_t athena_detail_document_section(
	const athena_package_t* package, uint16_t section_id, uint16_t stride,
	athena_package_section_view_t* view) ATHENA_NOEXCEPT
{
	athena_package_section_t record;
	if ((package == 0) || (view == 0) || (package->payload == 0))
	{
		return 0u;
	}
	if ((athena_package_section_find(&package->header, package->payload,
			 section_id, &record) == 0u) ||
		(athena_package_section_view(&package->header, package->payload,
			 &record, view) != ATHENA_STATUS_SUCCESS))
	{
		return 0u;
	}
	if (((stride != 0u) && (view->stride != stride)) ||
		(view->version != ATHENA_PACKAGE_SECTION_VERSION) ||
		((view->count != 0u) && (view->data == 0)))
	{
		return 0u;
	}
	return 1u;
}
	#endif

uint8_t athena_package_document_find(const athena_package_t* package,
	uint16_t document_id, athena_document_record_t* document) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_package_section_view_t view;
	if (document == 0)
	{
		return 0u;
	}
	memset(document, 0, sizeof(*document));
	if (athena_detail_document_section(package,
			ATHENA_PACKAGE_SECTION_DOCUMENTS,
			(uint16_t)sizeof(athena_document_record_t), &view) == 0u)
	{
		return 0u;
	}
	uint32_t left = 0u;
	uint32_t right = view.count;
	while (left < right)
	{
		const uint32_t middle = left + (right - left) / 2u;
		athena_document_record_t current;
		memcpy(&current, view.data + (size_t)middle * sizeof(current),
			sizeof(current));
		if (current.document_id < document_id)
		{
			left = middle + 1u;
		}
		else
		{
			right = middle;
		}
	}
	if (left < view.count)
	{
		athena_document_record_t current;
		memcpy(&current, view.data + (size_t)left * sizeof(current),
			sizeof(current));
		if (current.document_id == document_id)
		{
			*document = current;
			return 1u;
		}
	}
	return 0u;
	#else
	(void)package;
	(void)document_id;
	(void)document;
	return 0u;
	#endif
}

athena_status_t athena_package_document_sources(
	const athena_package_t* package, const athena_document_record_t* document,
	athena_package_section_view_t* sources) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_document_record_t actual;
	athena_package_section_view_t view;
	if ((sources == 0) || (document == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(sources, 0, sizeof(*sources));
	if ((athena_package_document_find(package, document->document_id, &actual) == 0u) ||
		(memcmp(&actual, document, sizeof(actual)) != 0) ||
		(athena_detail_document_section(package,
			 ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES,
			 (uint16_t)sizeof(athena_document_source_t), &view) == 0u) ||
		(document->first_source_index > view.count) ||
		(document->source_count > view.count - document->first_source_index))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint32_t byte_offset =
		(uint32_t)document->first_source_index * sizeof(athena_document_source_t);
	sources->data = document->source_count != 0u ? view.data + byte_offset : 0;
	sources->size = (uint32_t)document->source_count * sizeof(athena_document_source_t);
	sources->count = document->source_count;
	sources->chunk_count = document->source_count != 0u ? 1u : 0u;
	sources->stride = view.stride;
	sources->flags = view.flags;
	sources->version = view.version;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)package;
	(void)document;
	(void)sources;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

uint8_t athena_package_document_navigate(const athena_package_t* package,
	uint16_t source_document_id, uint16_t target_document_id,
	athena_document_reference_t* reference) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_package_section_view_t view;
	if (reference == 0)
	{
		return 0u;
	}
	memset(reference, 0, sizeof(*reference));
	if (athena_detail_document_section(package,
			ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES,
			(uint16_t)sizeof(athena_document_reference_t), &view) == 0u)
	{
		return 0u;
	}
	uint32_t left = 0u;
	uint32_t right = view.count;
	while (left < right)
	{
		const uint32_t middle = left + (right - left) / 2u;
		athena_document_reference_t current;
		memcpy(&current, view.data + (size_t)middle * sizeof(current),
			sizeof(current));
		if ((current.source_document_id < source_document_id) ||
			((current.source_document_id == source_document_id) &&
				(current.target_document_id < target_document_id)))
		{
			left = middle + 1u;
		}
		else
		{
			right = middle;
		}
	}
	if (left < view.count)
	{
		athena_document_reference_t current;
		memcpy(&current, view.data + (size_t)left * sizeof(current),
			sizeof(current));
		if ((current.source_document_id == source_document_id) &&
			(current.target_document_id == target_document_id) &&
			((current.relation & ATHENA_DOCUMENT_RELATION_NAVIGATION) != 0u))
		{
			*reference = current;
			return 1u;
		}
	}
	return 0u;
	#else
	(void)package;
	(void)source_document_id;
	(void)target_document_id;
	(void)reference;
	return 0u;
	#endif
}

uint8_t athena_resource_find(const athena_package_t* package,
	uint16_t resource_index, athena_resource_record_t* resource) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_package_section_view_t view;
	if (resource == 0)
	{
		return 0u;
	}
	memset(resource, 0, sizeof(*resource));
	if (athena_detail_document_section(package, ATHENA_PACKAGE_SECTION_RESOURCES,
			(uint16_t)sizeof(athena_resource_record_t), &view) == 0u)
	{
		return 0u;
	}
	uint32_t left = 0u;
	uint32_t right = view.count;
	while (left < right)
	{
		const uint32_t middle = left + (right - left) / 2u;
		athena_resource_record_t current;
		memcpy(&current, view.data + (size_t)middle * sizeof(current),
			sizeof(current));
		if (current.resource_index < resource_index)
		{
			left = middle + 1u;
		}
		else
		{
			right = middle;
		}
	}
	if (left < view.count)
	{
		athena_resource_record_t current;
		memcpy(&current, view.data + (size_t)left * sizeof(current),
			sizeof(current));
		if (current.resource_index == resource_index)
		{
			*resource = current;
			return 1u;
		}
	}
	return 0u;
	#else
	(void)package;
	(void)resource_index;
	(void)resource;
	return 0u;
	#endif
}

uint8_t athena_resource_find_content(const athena_package_t* package,
	uint32_t content_id, athena_resource_record_t* resource) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_package_section_view_t resources;
	athena_package_section_view_t lookup;
	if (resource == 0)
	{
		return 0u;
	}
	memset(resource, 0, sizeof(*resource));
	if ((athena_detail_document_section(package, ATHENA_PACKAGE_SECTION_RESOURCES,
			 (uint16_t)sizeof(athena_resource_record_t), &resources) == 0u) ||
		(athena_detail_document_section(package,
			 ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP,
			 (uint16_t)sizeof(athena_resource_lookup_t), &lookup) == 0u) ||
		(lookup.count != resources.count))
	{
		return 0u;
	}
	uint32_t left = 0u;
	uint32_t right = lookup.count;
	while (left < right)
	{
		const uint32_t middle = left + (right - left) / 2u;
		athena_resource_lookup_t entry;
		athena_resource_record_t current;
		memcpy(&entry, lookup.data + (size_t)middle * sizeof(entry), sizeof(entry));
		if (entry.record_index >= resources.count)
		{
			return 0u;
		}
		memcpy(&current,
			resources.data + (size_t)entry.record_index * sizeof(current),
			sizeof(current));
		if (current.content_id < content_id)
		{
			left = middle + 1u;
		}
		else
		{
			right = middle;
		}
	}
	if (left < lookup.count)
	{
		athena_resource_lookup_t entry;
		athena_resource_record_t current;
		memcpy(&entry, lookup.data + (size_t)left * sizeof(entry), sizeof(entry));
		if (entry.record_index >= resources.count)
		{
			return 0u;
		}
		memcpy(&current,
			resources.data + (size_t)entry.record_index * sizeof(current),
			sizeof(current));
		if ((current.content_id == content_id) &&
			(current.resource_index == entry.resource_index))
		{
			*resource = current;
			return 1u;
		}
	}
	return 0u;
	#else
	(void)package;
	(void)content_id;
	(void)resource;
	return 0u;
	#endif
}

athena_status_t athena_resource_dependencies(
	const athena_package_t* package, const athena_resource_record_t* resource,
	athena_package_section_view_t* dependencies) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_resource_record_t actual;
	athena_package_section_view_t view;
	if (dependencies == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(dependencies, 0, sizeof(*dependencies));
	if ((resource == 0) ||
		(athena_resource_find(package, resource->resource_index, &actual) == 0u) ||
		(memcmp(&actual, resource, sizeof(actual)) != 0) ||
		(athena_detail_document_section(package,
			 ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES,
			 (uint16_t)sizeof(athena_resource_dependency_t), &view) == 0u) ||
		(resource->first_dependency_index > view.count) ||
		(resource->dependency_count > view.count - resource->first_dependency_index))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	const uint32_t byte_offset =
		(uint32_t)resource->first_dependency_index * sizeof(athena_resource_dependency_t);
	dependencies->data =
		resource->dependency_count != 0u ? view.data + byte_offset : 0;
	dependencies->size =
		(uint32_t)resource->dependency_count * sizeof(athena_resource_dependency_t);
	dependencies->count = resource->dependency_count;
	dependencies->chunk_count = resource->dependency_count != 0u ? 1u : 0u;
	dependencies->stride = view.stride;
	dependencies->flags = view.flags;
	dependencies->version = view.version;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)package;
	(void)resource;
	(void)dependencies;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_resource_data(const athena_package_t* package,
	const athena_resource_record_t* resource,
	athena_resource_data_view_t* view) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_resource_record_t actual;
	athena_package_section_view_t bytes;
	if (view == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(view, 0, sizeof(*view));
	if ((resource == 0) ||
		(athena_resource_find(package, resource->resource_index, &actual) == 0u) ||
		(memcmp(&actual, resource, sizeof(actual)) != 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((resource->mode != ATHENA_RESOURCE_MODE_EMBEDDED) ||
		(resource->target_section_id != ATHENA_PACKAGE_SECTION_SOURCES))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
	}
	if ((athena_detail_document_section(package, resource->target_section_id, 0u,
			 &bytes) == 0u) ||
		(resource->data_offset > bytes.size) ||
		(resource->data_size > bytes.size - resource->data_offset))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	view->data = resource->data_size != 0u ? bytes.data + resource->data_offset : 0;
	view->size = resource->data_size;
	view->resource_index = resource->resource_index;
	view->mode = resource->mode;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)package;
	(void)resource;
	(void)view;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_resource_read(const athena_package_t* package,
	const athena_resource_record_t* resource, uint32_t offset, void* destination,
	uint32_t bytes, athena_resource_read_callback_t callback, void* user_data)
	ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	athena_resource_record_t actual;
	athena_package_section_view_t manifest;
	athena_package_section_view_t strings;
	athena_source_record_t source;
	if ((resource == 0) ||
		(athena_resource_find(package, resource->resource_index, &actual) == 0u) ||
		(memcmp(&actual, resource, sizeof(actual)) != 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((resource->mode != ATHENA_RESOURCE_MODE_EXTERNAL_BAKED) &&
		(resource->mode != ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
	}
	if ((offset > resource->data_size) ||
		(bytes > resource->data_size - offset) ||
		(offset > 0xFFFFFFFFu - resource->data_offset) ||
		((bytes != 0u) && ((destination == 0) || (callback == 0))))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((athena_detail_document_section(package,
			 ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
			 (uint16_t)sizeof(athena_source_record_t), &manifest) == 0u) ||
		(resource->source_index >= manifest.count) ||
		(athena_detail_document_section(package,
			 ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, 0u, &strings) == 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memcpy(&source, manifest.data +
		(size_t)resource->source_index * sizeof(source), sizeof(source));
	if ((source.content_id != resource->content_id) ||
		(source.path_size != resource->path_size) ||
		(source.path_offset > strings.size) ||
		(source.path_size > strings.size - source.path_offset))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (bytes == 0u)
	{
		return (athena_status_t)ATHENA_STATUS_SUCCESS;
	}
	const athena_text_view_t path = athena_text_view_make(
		(const char*)strings.data + source.path_offset, resource->path_size);
	return callback(user_data, resource, path, resource->data_offset + offset,
		destination, bytes) == bytes ?
		(athena_status_t)ATHENA_STATUS_SUCCESS :
		(athena_status_t)ATHENA_STATUS_IO_ERROR;
	#else
	(void)package;
	(void)resource;
	(void)offset;
	(void)destination;
	(void)bytes;
	(void)callback;
	(void)user_data;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

/* ======================== END SECTION 26 ================================== */
#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 27 — TWO-READ PACKAGE LOADER IMPLEMENTATION                        */
/* ========================================================================== */

athena_status_t athena_package_load(
	athena_package_reader_t* reader, athena_package_t* package) ATHENA_NOEXCEPT
{
	#if ATHENA_PACKAGE_LOADER_ENABLED
	if (package == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(package, 0, sizeof(*package));
	if ((reader == 0) || (reader->read_callback == 0))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (reader->runtime_flags != ATHENA_PACKAGE_RUNTIME_READ)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	athena_binary_header_t header;
	size_t bytes_read = reader->read_callback(
		reader->user_data, &header, (uint32_t)sizeof(header));
	package->read_calls = 1u;
	if (bytes_read != sizeof(header))
	{
		return (athena_status_t)ATHENA_STATUS_IO_ERROR;
	}
	const athena_status_t header_status =
		athena_binary_header_validate(&header);
	if (header_status != ATHENA_STATUS_SUCCESS)
	{
		return header_status;
	}
	if (header.payload_size > reader->memory_size)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	if (header.payload_size == 0u)
	{
		package->header = header;
		return athena_package_directory_validate(&header, 0, 0u);
	}
	if ((reader->memory == 0) ||
		(((uintptr_t)reader->memory &
			 (uintptr_t)(header.payload_alignment - 1u)) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	bytes_read = reader->read_callback(
		reader->user_data, reader->memory, header.payload_size);
	++package->read_calls;
	if (bytes_read != header.payload_size)
	{
		return (athena_status_t)ATHENA_STATUS_IO_ERROR;
	}
	package->header = header;
	package->payload = (const uint8_t*)reader->memory;
	package->payload_size = header.payload_size;
	return athena_package_directory_validate(
		&package->header, package->payload, package->payload_size);
	#else
	(void)reader;
	(void)package;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

/* ======================== END SECTION 27 ================================== */
#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 28 — DETERMINISTIC PACKAGE WRITER IMPLEMENTATION                    */
/*                                                                            */
/* Inputs are canonicalized by the caller. Writing is a bounded linear pass   */
/* with no allocations, temporary payload copies or host pointers in output.  */
/* ========================================================================== */

athena_bake_config_t athena_bake_config_create(void) ATHENA_NOEXCEPT
{
	athena_bake_config_t config;
	memset(&config, 0, sizeof(config));
	config.struct_size = (uint16_t)sizeof(config);
	config.struct_version = (uint16_t)ATHENA_BAKE_CONFIG_VERSION;
	config.html_profile = (uint16_t)ATHENA_HTML_PROFILE_HTML_5_3;
	config.css_profile = (uint16_t)ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST;
	config.document_count = 1u;
	config.default_document_id = 0u;
	config.payload_alignment = 64u;
	config.package_flags = (uint16_t)ATHENA_PACKAGE_SELF_CONTAINED;
	return config;
}

	#if ATHENA_BAKER_ENABLED
static athena_status_t athena_detail_bake_align(
	uint32_t value, uint16_t alignment, uint32_t* aligned) ATHENA_NOEXCEPT
{
	const uint32_t mask = (uint32_t)alignment - 1u;
	const uint32_t remainder = value & mask;
	const uint32_t padding = remainder != 0u ? (uint32_t)alignment - remainder : 0u;
	if ((aligned == 0) || (alignment == 0u) ||
		((alignment & (uint16_t)(alignment - 1u)) != 0u) ||
		(value > 0xFFFFFFFFu - padding))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	*aligned = value + padding;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_bake_layout(
	const athena_binary_header_t* header,
	const athena_bake_section_input_t* inputs, uint32_t* payload_size)
	ATHENA_NOEXCEPT
{
	uint32_t cursor;
	uint16_t index;
	athena_status_t status;
	if ((header == 0) || (payload_size == 0) ||
		((header->section_count != 0u) && (inputs == 0)))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	cursor = header->reserved[0];
	for (index = 0u; index < header->section_count; ++index)
	{
		athena_package_section_t record = inputs[index].section;
		const uint8_t external =
			(record.flags & ATHENA_PACKAGE_SECTION_EXTERNAL) != 0u;
		if (((record.offset != 0u) && (external == 0u)) ||
			((index != 0u) && (inputs[index - 1u].section.id >= record.id)) ||
			((record.size != 0u) && (inputs[index].data == 0) && (external == 0u)))
		{
			return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
		}
		if ((record.alignment == 0u) ||
			((record.alignment & (uint16_t)(record.alignment - 1u)) != 0u))
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
		}
		if (external == 0u)
		{
			status = athena_detail_bake_align(cursor, record.alignment, &cursor);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				return status;
			}
			record.offset = cursor;
		}
		status = athena_detail_section_validate(header, &record, 0xFFFFFFFFu);
		if (status != ATHENA_STATUS_SUCCESS)
		{
			return status;
		}
		if ((external == 0u) && (record.size > 0xFFFFFFFFu - cursor))
		{
			return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
		}
		if (external == 0u)
		{
			cursor += record.size;
		}
	}
	status = athena_detail_bake_align(cursor, header->payload_alignment, &cursor);
	if (status != ATHENA_STATUS_SUCCESS)
	{
		return status;
	}
	*payload_size = cursor;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
}
	#endif

athena_status_t athena_bake_measure(const athena_bake_config_t* config,
	const athena_bake_section_input_t* inputs, uint16_t section_count,
	athena_bake_plan_t* plan) ATHENA_NOEXCEPT
{
	#if ATHENA_BAKER_ENABLED
	athena_binary_header_t header;
	uint16_t index;
	athena_status_t status;
	if (plan == 0)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	memset(plan, 0, sizeof(*plan));
	if (section_count > ATHENA_PACKAGE_MAX_SECTIONS)
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	if ((config == 0) ||
		(config->struct_size != sizeof(athena_bake_config_t)) ||
		(config->struct_version != ATHENA_BAKE_CONFIG_VERSION) ||
		(config->runtime_flags != ATHENA_BAKE_RUNTIME_WRITE) ||
		(config->reserved[0] != 0u) || (config->reserved[1] != 0u) ||
		(config->reserved[2] != 0u) || ((section_count != 0u) && (inputs == 0)))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if ((config->html_profile > ATHENA_HTML_PROFILE_RML) ||
		(config->css_profile > ATHENA_CSS_PROFILE_RCSS) ||
		(config->payload_alignment == 0u) || (config->payload_alignment > 64u) ||
		((config->payload_alignment & (uint16_t)(config->payload_alignment - 1u)) != 0u) ||
		((config->package_flags & (uint16_t)0xFFE0u) != 0u) ||
		((config->document_count == 0u) &&
			(config->default_document_id != ATHENA_INVALID_ID16)) ||
		((config->document_count != 0u) &&
			(config->default_document_id >= config->document_count)))
	{
		return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
	}
	header = athena_binary_header_create();
	header.html_profile = config->html_profile;
	header.css_profile = config->css_profile;
	for (index = 0u; index < ATHENA_FEATURE_WORD_COUNT; ++index)
	{
		header.required_features[index] = config->required_features[index];
		header.optional_features[index] = config->optional_features[index];
	}
	header.section_count = section_count;
	header.document_count = config->document_count;
	header.default_document_id = config->default_document_id;
	header.payload_alignment = config->payload_alignment;
	header.environment_profile = config->environment_profile;
	header.package_flags = config->package_flags;
	header.reserved[0] =
		(uint32_t)section_count * ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	status = athena_detail_bake_layout(&header, inputs, &header.payload_size);
	if (status != ATHENA_STATUS_SUCCESS)
	{
		return status;
	}
	if (header.payload_size > 0xFFFFFFFFu - ATHENA_BINARY_HEADER_SIZE)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	plan->header = header;
	plan->output_size = ATHENA_BINARY_HEADER_SIZE + header.payload_size;
	plan->struct_version = (uint16_t)ATHENA_BAKE_PLAN_VERSION;
	plan->initialized = 1u;
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)config;
	(void)inputs;
	(void)section_count;
	(void)plan;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

athena_status_t athena_bake_write(const athena_bake_plan_t* plan,
	const athena_bake_section_input_t* inputs, void* output,
	uint32_t output_size) ATHENA_NOEXCEPT
{
	#if ATHENA_BAKER_ENABLED
	uint8_t* payload;
	uint32_t payload_size = 0u;
	uint32_t cursor;
	uint16_t index;
	athena_status_t status;
	if ((plan == 0) || (output == 0) ||
		(plan->struct_version != ATHENA_BAKE_PLAN_VERSION) ||
		(plan->initialized != 1u) || (plan->reserved != 0u) ||
		(plan->header.payload_alignment == 0u) ||
		(plan->header.payload_size > 0xFFFFFFFFu - ATHENA_BINARY_HEADER_SIZE) ||
		(plan->output_size != ATHENA_BINARY_HEADER_SIZE + plan->header.payload_size) ||
		(((uintptr_t)output & (uintptr_t)(plan->header.payload_alignment - 1u)) != 0u))
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
	}
	if (output_size < plan->output_size)
	{
		return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
	}
	status = athena_detail_bake_layout(&plan->header, inputs, &payload_size);
	if (status != ATHENA_STATUS_SUCCESS)
	{
		return status;
	}
	if (payload_size != plan->header.payload_size)
	{
		return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
	}
	memset(output, 0, plan->output_size);
	memcpy(output, &plan->header, sizeof(plan->header));
	payload = (uint8_t*)output + ATHENA_BINARY_HEADER_SIZE;
	cursor = plan->header.reserved[0];
	for (index = 0u; index < plan->header.section_count; ++index)
	{
		athena_package_section_t record = inputs[index].section;
		if ((record.flags & ATHENA_PACKAGE_SECTION_EXTERNAL) == 0u)
		{
			status = athena_detail_bake_align(cursor, record.alignment, &record.offset);
			if (status != ATHENA_STATUS_SUCCESS)
			{
				return status;
			}
			if (record.size != 0u)
			{
				memcpy(payload + record.offset, inputs[index].data, record.size);
			}
			cursor = record.offset + record.size;
		}
		memcpy(payload + (size_t)index * ATHENA_PACKAGE_SECTION_RECORD_SIZE,
			&record, sizeof(record));
	}
	return (athena_status_t)ATHENA_STATUS_SUCCESS;
	#else
	(void)plan;
	(void)inputs;
	(void)output;
	(void)output_size;
	return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
	#endif
}

uint32_t athena_bake_content_id(const void* data, uint32_t size) ATHENA_NOEXCEPT
{
	#if ATHENA_BAKER_ENABLED
	const uint8_t* bytes = (const uint8_t*)data;
	uint32_t hash = 2166136261u;
	uint32_t index;
	if ((data == 0) && (size != 0u))
	{
		return 0u;
	}
	for (index = 0u; index < size; ++index)
	{
		hash ^= bytes[index];
		hash *= 16777619u;
	}
	return hash;
	#else
	(void)data;
	(void)size;
	return 0u;
	#endif
}

/* ======================== END SECTION 28 ================================== */

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 29 — SEMANTIC IMAGE IMPLEMENTATION                                 */
/*                                                                            */
/* Opening validates all cross-section references once. Lookups and traversal */
/* use borrowed linear views, binary search and iterative links, without any  */
/* allocation, source parsing, pointer serialization or recursive traversal.  */
/* ========================================================================== */

#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
static uint8_t athena_detail_semantic_valid(
    const athena_semantic_image_t* image) ATHENA_NOEXCEPT
{
    return (image != 0) &&
        (image->struct_size == sizeof(athena_semantic_image_t)) &&
        (image->struct_version == ATHENA_SEMANTIC_IMAGE_VERSION) &&
        (image->flags == 0u) && (image->reserved == 0u) &&
        (image->package != 0);
}

static uint8_t athena_detail_semantic_fold(uint8_t value) ATHENA_NOEXCEPT
{
    return (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ?
        (uint8_t)(value + ((uint8_t)'a' - (uint8_t)'A')) : value;
}

static uint8_t athena_detail_semantic_lower(athena_text_view_t text)
    ATHENA_NOEXCEPT
{
    for (uint32_t index = 0u; index < text.size; ++index)
    {
        const uint8_t value = (uint8_t)text.data[index];
        if (value >= (uint8_t)'A' && value <= (uint8_t)'Z')
        {
            return 0u;
        }
    }
    return 1u;
}

static int athena_detail_semantic_compare(const uint8_t* left,
    uint16_t left_size, athena_text_view_t right, uint8_t fold) ATHENA_NOEXCEPT
{
    const uint32_t left_length = left_size;
    const uint32_t count = left_length < right.size ? left_length : right.size;
    for (uint32_t index = 0u; index < count; ++index)
    {
        uint8_t a = left[index];
        uint8_t b = (uint8_t)right.data[index];
        if (fold != 0u)
        {
            b = athena_detail_semantic_fold(b);
        }
        if (a != b)
        {
            return a < b ? -1 : 1;
        }
    }
    return left_length < right.size ? -1 : (left_length > right.size ? 1 : 0);
}

static uint8_t athena_detail_semantic_string_at(
    const athena_semantic_image_t* image, uint16_t string_id,
    athena_interned_string_t* string, athena_text_view_t* text) ATHENA_NOEXCEPT
{
    if (string_id >= image->string_table.count)
    {
        return 0u;
    }
    memcpy(string, image->string_table.data +
        (size_t)string_id * sizeof(*string), sizeof(*string));
    text->data = image->strings.data != 0 ?
        (const char*)image->strings.data + string->offset : 0;
    text->size = string->size;
    return 1u;
}

static uint8_t athena_detail_semantic_string_find(
    const athena_semantic_image_t* image, athena_text_view_t text, uint8_t fold,
    uint16_t* string_id) ATHENA_NOEXCEPT
{
    uint32_t left = 0u;
    uint32_t right = image->string_table.count;
    if ((text.data == 0) && (text.size != 0u))
    {
        return 0u;
    }
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_interned_string_t string;
        memcpy(&string, image->string_table.data +
            (size_t)middle * sizeof(string), sizeof(string));
        const uint8_t* bytes = image->strings.data != 0 ?
            image->strings.data + string.offset : 0;
        const int order = athena_detail_semantic_compare(
            bytes, string.size, text, fold);
        if (order < 0)
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    if (left != image->string_table.count)
    {
        athena_interned_string_t string;
        memcpy(&string, image->string_table.data + (size_t)left * sizeof(string),
            sizeof(string));
        const uint8_t* bytes = image->strings.data != 0 ?
            image->strings.data + string.offset : 0;
        if (athena_detail_semantic_compare(bytes, string.size, text, fold) == 0)
        {
            *string_id = (uint16_t)left;
            return 1u;
        }
    }
    *string_id = ATHENA_INVALID_ID16;
    return 0u;
}

static void athena_detail_semantic_node_at(const athena_semantic_image_t* image,
    uint16_t index, athena_dom_node_t* node) ATHENA_NOEXCEPT
{
    memcpy(node, image->nodes.data + (size_t)index * sizeof(*node), sizeof(*node));
}

static void athena_detail_semantic_part_at(const athena_semantic_image_t* image,
    uint16_t index, athena_css_selector_part_t* part) ATHENA_NOEXCEPT
{
    memcpy(part, image->parts.data + (size_t)index * sizeof(*part), sizeof(*part));
}

static athena_status_t athena_detail_semantic_section(
    const athena_package_t* package, uint16_t id, uint16_t stride,
    uint8_t byte_pool, athena_package_section_view_t* view) ATHENA_NOEXCEPT
{
    athena_package_section_t section;
    if ((athena_package_section_find(&package->header, package->payload, id,
             &section) == 0u) ||
        (athena_package_section_view(&package->header, package->payload, &section,
             view) != ATHENA_STATUS_SUCCESS) ||
        (view->version != ATHENA_PACKAGE_SECTION_VERSION) ||
        (view->stride != stride && byte_pool == 0u) ||
        (view->size != 0u && view->data == 0) ||
        (byte_pool == 0u && view->flags != 0u) ||
        (byte_pool != 0u &&
         (view->flags & (uint16_t)~ATHENA_PACKAGE_SECTION_CHUNKED) != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_semantic_validate(
    athena_semantic_image_t* image) ATHENA_NOEXCEPT
{
    uint16_t id_attribute = ATHENA_INVALID_ID16;
    uint16_t previous_document = ATHENA_INVALID_ID16;
    uint16_t root_count = 0u;
    uint32_t expected_lookups = 0u;
    uint32_t expected_ids = 0u;
    athena_package_section_view_t sources = {};
    for (uint16_t index = 0u; index < image->string_table.count; ++index)
    {
        athena_interned_string_t string;
        athena_text_view_t text;
        if ((athena_detail_semantic_string_at(image, index, &string, &text) == 0u) ||
            (string.reserved != 0u) || (string.offset > image->strings.size) ||
            (string.size > image->strings.size - string.offset) ||
            !athena_text_view_is_valid_utf8(text))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index != 0u)
        {
            athena_interned_string_t previous;
            memcpy(&previous, image->string_table.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if (athena_detail_semantic_compare(image->strings.data != 0 ?
                    image->strings.data + previous.offset : 0,
                    previous.size, text, 0u) >= 0)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_detail_semantic_node_at(image, index, &node);
        const uint16_t kind = node.flags & ATHENA_DOM_NODE_KIND_MASK;
        athena_document_record_t document;
        if ((node.document_id == ATHENA_INVALID_ID16) ||
            ((node.flags & (uint16_t)~(ATHENA_DOM_NODE_KIND_MASK |
                 ATHENA_DOM_NODE_SELF_CLOSING)) != 0u) ||
            (kind < ATHENA_DOM_NODE_DOCUMENT) || (kind > ATHENA_DOM_NODE_TEXT) ||
            (node.subtree_end <= index) || (node.subtree_end > image->nodes.count) ||
            (athena_package_document_find(image->package, node.document_id,
                 &document) == 0u) ||
            (node.source_index != document.html_source_index) ||
            ((uint32_t)node.first_attribute + node.attribute_count >
             image->attributes.count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (node.document_id != previous_document)
        {
            if ((kind != ATHENA_DOM_NODE_DOCUMENT) ||
                ((previous_document != ATHENA_INVALID_ID16) &&
                 node.document_id < previous_document))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            previous_document = node.document_id;
            ++root_count;
        }
        else if (kind == ATHENA_DOM_NODE_DOCUMENT)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (kind == ATHENA_DOM_NODE_DOCUMENT)
        {
            if ((node.parent != ATHENA_INVALID_ID16) ||
                (node.name_id != ATHENA_INVALID_ID16) ||
                (node.text_id != ATHENA_INVALID_ID16) ||
                (node.attribute_count != 0u) ||
                (node.flags != ATHENA_DOM_NODE_DOCUMENT))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else
        {
            athena_dom_node_t parent;
            if ((node.parent >= index) ||
                (node.parent == ATHENA_INVALID_ID16))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            athena_detail_semantic_node_at(image, node.parent, &parent);
            if ((parent.document_id != node.document_id) ||
                (parent.subtree_end < node.subtree_end) ||
                ((parent.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (node.previous_sibling == ATHENA_INVALID_ID16)
            {
                if (parent.first_child != index)
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            }
            else
            {
                athena_dom_node_t previous;
                if (node.previous_sibling >= index)
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                athena_detail_semantic_node_at(image, node.previous_sibling, &previous);
                if ((previous.parent != node.parent) ||
                    (previous.next_sibling != index))
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            }
        }
        if (node.next_sibling != ATHENA_INVALID_ID16)
        {
            athena_dom_node_t next;
            athena_dom_node_t parent;
            if ((node.next_sibling <= index) ||
                (node.next_sibling >= image->nodes.count) ||
                (node.parent == ATHENA_INVALID_ID16))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            athena_detail_semantic_node_at(image, node.next_sibling, &next);
            athena_detail_semantic_node_at(image, node.parent, &parent);
            if ((next.parent != node.parent) || (next.previous_sibling != index) ||
                (node.next_sibling >= parent.subtree_end))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (node.first_child == ATHENA_INVALID_ID16)
        {
            if (node.subtree_end != index + 1u)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else
        {
            uint16_t child = node.first_child;
            uint16_t steps = 0u;
            uint16_t last_end = 0u;
            if (child <= index)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            while (child != ATHENA_INVALID_ID16)
            {
                athena_dom_node_t record;
                if ((child >= node.subtree_end) || (steps++ >= image->nodes.count))
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                athena_detail_semantic_node_at(image, child, &record);
                if (record.parent != index)
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                last_end = record.subtree_end;
                child = record.next_sibling;
            }
            if (last_end != node.subtree_end)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (kind == ATHENA_DOM_NODE_TEXT)
        {
            athena_interned_string_t string;
            athena_text_view_t text;
            if ((node.name_id != ATHENA_INVALID_ID16) ||
                (node.first_child != ATHENA_INVALID_ID16) ||
                (node.attribute_count != 0u) ||
                (athena_detail_semantic_string_at(image, node.text_id, &string,
                     &text) == 0u) || (text.size == 0u) ||
                (node.flags != ATHENA_DOM_NODE_TEXT))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else if (kind == ATHENA_DOM_NODE_ELEMENT)
        {
            athena_interned_string_t string;
            athena_text_view_t text;
            if ((node.text_id != ATHENA_INVALID_ID16) ||
                (athena_detail_semantic_string_at(image, node.name_id, &string,
                     &text) == 0u) || (text.size == 0u) ||
                !athena_detail_semantic_lower(text))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    if (root_count != image->package->header.document_count)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    (void)athena_detail_semantic_string_find(image,
        athena_text_view_make("id", 2u), 0u, &id_attribute);
    for (uint16_t index = 0u; index < image->attributes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        memcpy(&attribute, image->attributes.data +
            (size_t)index * sizeof(attribute), sizeof(attribute));
        athena_interned_string_t name;
        athena_text_view_t name_text;
        athena_interned_string_t value;
        athena_text_view_t value_text;
        athena_dom_node_t node;
        if ((attribute.flags != 0u) ||
            (athena_detail_semantic_string_at(image, attribute.name_id, &name,
                 &name_text) == 0u) || (name_text.size == 0u) ||
            !athena_detail_semantic_lower(name_text) ||
            (athena_detail_semantic_string_at(image, attribute.value_id, &value,
                 &value_text) == 0u) || (attribute.node_index >= image->nodes.count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        athena_detail_semantic_node_at(image, attribute.node_index, &node);
        if ((index < node.first_attribute) ||
            (index >= node.first_attribute + node.attribute_count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index != 0u)
        {
            athena_dom_attribute_t previous;
            memcpy(&previous, image->attributes.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if ((attribute.node_index < previous.node_index) ||
                ((attribute.node_index == previous.node_index) &&
                 attribute.name_id <= previous.name_id))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if ((attribute.name_id == id_attribute) && (value_text.size != 0u))
        {
            ++expected_ids;
        }
    }
    if (expected_ids != image->id_lookup.count)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    for (uint16_t index = 0u; index < image->id_lookup.count; ++index)
    {
        athena_dom_id_lookup_t lookup;
        memcpy(&lookup, image->id_lookup.data + (size_t)index * sizeof(lookup),
            sizeof(lookup));
        athena_dom_node_t node;
        uint8_t found = 0u;
        if ((lookup.string_id == ATHENA_INVALID_ID16) ||
            (lookup.string_id >= image->string_table.count) ||
            (lookup.node_index >= image->nodes.count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        athena_detail_semantic_node_at(image, lookup.node_index, &node);
        for (uint16_t attribute_index = node.first_attribute;
             attribute_index < node.first_attribute + node.attribute_count;
             ++attribute_index)
        {
            athena_dom_attribute_t attribute;
            memcpy(&attribute, image->attributes.data +
                (size_t)attribute_index * sizeof(attribute), sizeof(attribute));
            if ((attribute.name_id == id_attribute) &&
                (attribute.value_id == lookup.string_id))
            {
                found = 1u;
                break;
            }
        }
        if (found == 0u)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index != 0u)
        {
            athena_dom_id_lookup_t previous;
            memcpy(&previous, image->id_lookup.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if ((lookup.string_id < previous.string_id) ||
                ((lookup.string_id == previous.string_id) &&
                 lookup.node_index <= previous.node_index))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    if ((image->rules.count != 0u) &&
        !athena_detail_document_section(image->package,
            ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
            (uint16_t)sizeof(athena_source_record_t), &sources))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    for (uint16_t index = 0u; index < image->rules.count; ++index)
    {
        athena_css_rule_t rule;
        memcpy(&rule, image->rules.data + (size_t)index * sizeof(rule), sizeof(rule));
        athena_source_record_t source;
        athena_interned_string_t string;
        athena_text_view_t text;
        if ((rule.flags != 0u) || (rule.reserved != 0u) ||
            (rule.source_index >= sources.count) || (rule.part_count == 0u) ||
            ((uint32_t)rule.first_part + rule.part_count > image->parts.count) ||
            ((uint32_t)rule.first_declaration + rule.declaration_count >
             image->declarations.count) ||
            (athena_detail_semantic_string_at(image, rule.selector_text_id, &string,
                 &text) == 0u) || (text.size == 0u))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        memcpy(&source, sources.data + (size_t)rule.source_index * sizeof(source),
            sizeof(source));
        if ((source.kind != ATHENA_SOURCE_KIND_CSS) &&
            (source.kind != ATHENA_SOURCE_KIND_RCSS))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index != 0u)
        {
            athena_css_rule_t previous;
            memcpy(&previous, image->rules.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if (rule.source_index < previous.source_index)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    for (uint16_t index = 0u; index < image->parts.count; ++index)
    {
        athena_css_selector_part_t part;
        athena_detail_semantic_part_at(image, index, &part);
        athena_css_rule_t rule;
        if ((part.rule_index >= image->rules.count) ||
            ((part.flags & (uint16_t)~(ATHENA_CSS_SELECTOR_PART_LAST |
                 ATHENA_CSS_SELECTOR_DESCENDANT_BEFORE)) != 0u) ||
            (part.reserved != 0u) ||
            ((uint32_t)part.first_class + part.class_count > image->classes.count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        memcpy(&rule, image->rules.data + (size_t)part.rule_index * sizeof(rule),
            sizeof(rule));
        if ((part.part_index >= rule.part_count) ||
            (index != rule.first_part + part.part_index) ||
            (((part.flags & ATHENA_CSS_SELECTOR_PART_LAST) != 0u) !=
             (part.part_index + 1u == rule.part_count)) ||
            (((part.flags & ATHENA_CSS_SELECTOR_DESCENDANT_BEFORE) != 0u) !=
             (part.part_index != 0u)))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (part.tag_name_id != ATHENA_INVALID_ID16)
        {
            athena_interned_string_t string;
            athena_text_view_t text;
            if ((athena_detail_semantic_string_at(image, part.tag_name_id, &string,
                     &text) == 0u) || (text.size == 0u) ||
                !athena_detail_semantic_lower(text))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            ++expected_lookups;
        }
        if (part.id_name_id != ATHENA_INVALID_ID16)
        {
            athena_interned_string_t string;
            athena_text_view_t text;
            if ((athena_detail_semantic_string_at(image, part.id_name_id, &string,
                     &text) == 0u) || (text.size == 0u))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            ++expected_lookups;
        }
        for (uint16_t class_index = 0u; class_index < part.class_count;
             ++class_index)
        {
            uint16_t string_id;
            memcpy(&string_id, image->classes.data +
                (size_t)(part.first_class + class_index) * sizeof(string_id),
                sizeof(string_id));
            athena_interned_string_t string;
            athena_text_view_t text;
            if ((athena_detail_semantic_string_at(image, string_id, &string,
                     &text) == 0u) || (text.size == 0u))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (class_index != 0u)
            {
                uint16_t previous;
                memcpy(&previous, image->classes.data +
                    (size_t)(part.first_class + class_index - 1u) * sizeof(previous),
                    sizeof(previous));
                if (string_id < previous)
                {
                    return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            }
        }
        expected_lookups += part.class_count;
    }
    if (expected_lookups != image->lookup.count)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    for (uint16_t index = 0u; index < image->declarations.count; ++index)
    {
        athena_css_declaration_t declaration;
        memcpy(&declaration, image->declarations.data +
            (size_t)index * sizeof(declaration), sizeof(declaration));
        athena_css_rule_t rule;
        athena_interned_string_t property;
        athena_text_view_t property_text;
        athena_interned_string_t value;
        athena_text_view_t value_text;
        if ((declaration.rule_index >= image->rules.count) ||
            ((declaration.flags & (uint16_t)~(ATHENA_CSS_DECLARATION_IMPORTANT |
                 ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY)) != 0u) ||
            (athena_detail_semantic_string_at(image, declaration.property_name_id,
                 &property, &property_text) == 0u) || (property_text.size == 0u) ||
            (athena_detail_semantic_string_at(image, declaration.value_id, &value,
                 &value_text) == 0u))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        const uint8_t custom = (property_text.size >= 2u) &&
            (property_text.data[0] == '-') && (property_text.data[1] == '-');
        if ((custom != ((declaration.flags &
                 ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY) != 0u)) ||
            (!custom && !athena_detail_semantic_lower(property_text)))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        memcpy(&rule, image->rules.data +
            (size_t)declaration.rule_index * sizeof(rule), sizeof(rule));
        if ((index < rule.first_declaration) ||
            (index >= rule.first_declaration + rule.declaration_count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index != 0u)
        {
            athena_css_declaration_t previous;
            memcpy(&previous, image->declarations.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if (declaration.rule_index < previous.rule_index)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    for (uint16_t index = 0u; index < image->lookup.count; ++index)
    {
        athena_css_lookup_t lookup;
        memcpy(&lookup, image->lookup.data + (size_t)index * sizeof(lookup),
            sizeof(lookup));
        athena_css_rule_t rule;
        athena_css_selector_part_t part;
        if ((lookup.string_id >= image->string_table.count) ||
            (lookup.rule_index >= image->rules.count) ||
            ((lookup.kind != ATHENA_CSS_LOOKUP_TAG) &&
             (lookup.kind != ATHENA_CSS_LOOKUP_ID) &&
             (lookup.kind != ATHENA_CSS_LOOKUP_CLASS)))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        memcpy(&rule, image->rules.data + (size_t)lookup.rule_index * sizeof(rule),
            sizeof(rule));
        if (lookup.part_index >= rule.part_count)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        athena_detail_semantic_part_at(image,
            (uint16_t)(rule.first_part + lookup.part_index), &part);
        if (lookup.kind == ATHENA_CSS_LOOKUP_TAG)
        {
            if (part.tag_name_id != lookup.string_id)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else if (lookup.kind == ATHENA_CSS_LOOKUP_ID)
        {
            if (part.id_name_id != lookup.string_id)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else
        {
            uint32_t left = 0u;
            uint32_t right = part.class_count;
            while (left < right)
            {
                const uint32_t middle = left + (right - left) / 2u;
                uint16_t string_id;
                memcpy(&string_id, image->classes.data +
                    (size_t)(part.first_class + middle) * sizeof(string_id),
                    sizeof(string_id));
                if (string_id < lookup.string_id)
                {
                    left = middle + 1u;
                }
                else
                {
                    right = middle;
                }
            }
            if (left == part.class_count)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            uint16_t string_id;
            memcpy(&string_id, image->classes.data +
                (size_t)(part.first_class + left) * sizeof(string_id),
                sizeof(string_id));
            if (string_id != lookup.string_id)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (index != 0u)
        {
            athena_css_lookup_t previous;
            memcpy(&previous, image->lookup.data +
                (size_t)(index - 1u) * sizeof(previous), sizeof(previous));
            if ((lookup.string_id < previous.string_id) ||
                ((lookup.string_id == previous.string_id) &&
                 lookup.kind < previous.kind) ||
                ((lookup.string_id == previous.string_id) &&
                 (lookup.kind == previous.kind) &&
                 lookup.rule_index < previous.rule_index) ||
                ((lookup.string_id == previous.string_id) &&
                 (lookup.kind == previous.kind) &&
                 (lookup.rule_index == previous.rule_index) &&
                 lookup.part_index < previous.part_index))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}
#endif

athena_status_t athena_semantic_open(const athena_package_t* package,
    athena_semantic_image_t* image) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (image == 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(image, 0, sizeof(*image));
    if ((package == 0) || (package->payload == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    const athena_status_t package_status =
        athena_binary_header_validate(&package->header);
    if (package_status != ATHENA_STATUS_SUCCESS)
    {
        return package_status;
    }
    if ((package->header.required_features[
             ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] &
         (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SEMANTIC %
             ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    if ((package->payload_size != package->header.payload_size) ||
        (athena_package_directory_validate(&package->header, package->payload,
             package->payload_size) != ATHENA_STATUS_SUCCESS))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    image->struct_size = (uint16_t)sizeof(*image);
    image->struct_version = (uint16_t)ATHENA_SEMANTIC_IMAGE_VERSION;
    image->package = package;
    athena_status_t status = athena_detail_semantic_section(package,
        ATHENA_PACKAGE_SECTION_STRINGS, 0u, 1u, &image->strings);
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_STRING_TABLE,
            (uint16_t)sizeof(athena_interned_string_t), 0u, &image->string_table);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package, ATHENA_PACKAGE_SECTION_DOM,
            (uint16_t)sizeof(athena_dom_node_t), 0u, &image->nodes);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES,
            (uint16_t)sizeof(athena_dom_attribute_t), 0u, &image->attributes);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package, ATHENA_PACKAGE_SECTION_CSS,
            (uint16_t)sizeof(athena_css_rule_t), 0u, &image->rules);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS,
            (uint16_t)sizeof(athena_css_selector_part_t), 0u, &image->parts);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS,
            (uint16_t)sizeof(athena_css_declaration_t), 0u, &image->declarations);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_CSS_LOOKUP,
            (uint16_t)sizeof(athena_css_lookup_t), 0u, &image->lookup);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP,
            (uint16_t)sizeof(athena_dom_id_lookup_t), 0u, &image->id_lookup);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_section(package,
            ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES, (uint16_t)sizeof(uint16_t), 0u,
            &image->classes);
    }
    if (status == ATHENA_STATUS_SUCCESS)
    {
        status = athena_detail_semantic_validate(image);
    }
    if (status != ATHENA_STATUS_SUCCESS)
    {
        memset(image, 0, sizeof(*image));
    }
    return status;
#else
    (void)package;
    (void)image;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

uint8_t athena_semantic_string(const athena_semantic_image_t* image,
    uint16_t string_id, athena_text_view_t* text) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    athena_interned_string_t string;
    if ((text == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    memset(text, 0, sizeof(*text));
    return athena_detail_semantic_string_at(image, string_id, &string, text);
#else
    (void)image;
    (void)string_id;
    (void)text;
    return 0u;
#endif
}

uint8_t athena_semantic_string_find(const athena_semantic_image_t* image,
    athena_text_view_t text, uint16_t* string_id) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((string_id == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    return athena_detail_semantic_string_find(image, text, 0u, string_id);
#else
    (void)image;
    (void)text;
    (void)string_id;
    return 0u;
#endif
}

uint8_t athena_dom_node(const athena_semantic_image_t* image,
    uint16_t node_index, athena_dom_node_t* node) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((node == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    memset(node, 0, sizeof(*node));
    if (node_index >= image->nodes.count)
    {
        return 0u;
    }
    athena_detail_semantic_node_at(image, node_index, node);
    return 1u;
#else
    (void)image;
    (void)node_index;
    (void)node;
    return 0u;
#endif
}

uint8_t athena_dom_document_root(const athena_semantic_image_t* image,
    uint16_t document_id, uint16_t* root_index) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    uint32_t left = 0u;
    uint32_t right;
    if ((root_index == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    right = image->nodes.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_dom_node_t node;
        athena_detail_semantic_node_at(image, (uint16_t)middle, &node);
        if (node.document_id < document_id)
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    if (left != image->nodes.count)
    {
        athena_dom_node_t node;
        athena_detail_semantic_node_at(image, (uint16_t)left, &node);
        if ((node.document_id == document_id) &&
            ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT))
        {
            *root_index = (uint16_t)left;
            return 1u;
        }
    }
    *root_index = ATHENA_INVALID_ID16;
    return 0u;
#else
    (void)image;
    (void)document_id;
    (void)root_index;
    return 0u;
#endif
}

athena_status_t athena_dom_subtree(const athena_semantic_image_t* image,
    uint16_t root_index, athena_package_section_view_t* nodes) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((nodes == 0) || !athena_detail_semantic_valid(image))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(nodes, 0, sizeof(*nodes));
    if (root_index >= image->nodes.count)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_dom_node_t root;
    athena_detail_semantic_node_at(image, root_index, &root);
    *nodes = image->nodes;
    nodes->data += (size_t)root_index * sizeof(root);
    nodes->count = (uint16_t)(root.subtree_end - root_index);
    nodes->size = (uint32_t)nodes->count * sizeof(root);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)image;
    (void)root_index;
    (void)nodes;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

uint8_t athena_dom_attribute_find(const athena_semantic_image_t* image,
    uint16_t node_index, athena_text_view_t name,
    athena_dom_attribute_t* attribute) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    uint16_t name_id;
    athena_dom_node_t node;
    uint32_t left;
    uint32_t right;
    if ((attribute == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    memset(attribute, 0, sizeof(*attribute));
    if ((node_index >= image->nodes.count) ||
        !athena_detail_semantic_string_find(image, name, 1u, &name_id))
    {
        return 0u;
    }
    athena_detail_semantic_node_at(image, node_index, &node);
    left = 0u;
    right = node.attribute_count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        memcpy(attribute, image->attributes.data +
            (size_t)(node.first_attribute + middle) * sizeof(*attribute),
            sizeof(*attribute));
        if (attribute->name_id < name_id)
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    if (left != node.attribute_count)
    {
        memcpy(attribute, image->attributes.data +
            (size_t)(node.first_attribute + left) * sizeof(*attribute),
            sizeof(*attribute));
        return attribute->name_id == name_id ? 1u : 0u;
    }
    memset(attribute, 0, sizeof(*attribute));
    return 0u;
#else
    (void)image;
    (void)node_index;
    (void)name;
    (void)attribute;
    return 0u;
#endif
}

athena_status_t athena_dom_language(const athena_semantic_image_t* image,
    uint16_t node_index, athena_text_view_t* language) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    athena_dom_attribute_t attribute;
    athena_text_view_t name = athena_text_view_from_z("lang");
    uint8_t found;
    if (language == 0 || !athena_detail_semantic_valid(image))
        return ATHENA_STATUS_INVALID_ARGUMENT;
    *language = athena_text_view_make(0, 0u);
    if (node_index >= image->nodes.count) return ATHENA_STATUS_INVALID_ARGUMENT;
#if ATHENA_XHTML_ENABLED
    if (image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_0 ||
        image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_1)
        name = athena_text_view_from_z("xml:lang");
#else
    if (image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_0 ||
        image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_1)
        return ATHENA_STATUS_NOT_COMPILED;
#endif
    found = athena_dom_attribute_find(image, node_index, name, &attribute);
    if (found == 0u && name.size == 8u)
        found = athena_dom_attribute_find(image, node_index,
            athena_text_view_from_z("lang"), &attribute);
    if (found == 0u)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, node_index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
            return ATHENA_STATUS_INVALID_ARGUMENT;
        return ATHENA_STATUS_SUCCESS;
    }
    return (athena_status_t)(athena_semantic_string(image, attribute.value_id, language) ?
        ATHENA_STATUS_SUCCESS : ATHENA_STATUS_UNSUPPORTED_FORMAT);
#else
    (void)image;
    (void)node_index;
    (void)language;
    return ATHENA_STATUS_NOT_COMPILED;
#endif
}

#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
static uint16_t athena_detail_semantic_find_id(const athena_semantic_image_t* image,
    athena_text_view_t id) ATHENA_NOEXCEPT
{
    uint16_t string_id;
    uint32_t left = 0u;
    if (!athena_detail_semantic_valid(image) ||
        !athena_detail_semantic_string_find(image, id, 0u, &string_id))
        return ATHENA_INVALID_ID16;
    uint32_t right = image->id_lookup.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_dom_id_lookup_t lookup;
        memcpy(&lookup, image->id_lookup.data + (size_t)middle * sizeof(lookup),
            sizeof(lookup));
        if (lookup.string_id < string_id) left = middle + 1u;
        else right = middle;
    }
    if (left != image->id_lookup.count)
    {
        athena_dom_id_lookup_t lookup;
        memcpy(&lookup, image->id_lookup.data + (size_t)left * sizeof(lookup),
            sizeof(lookup));
        if (lookup.string_id == string_id) return lookup.node_index;
    }
    return ATHENA_INVALID_ID16;
}
#endif

uint8_t athena_dom_find_id(const athena_semantic_image_t* image,
    athena_text_view_t id, athena_dom_node_t* node) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((node == 0) || !athena_detail_semantic_valid(image)) return 0u;
    memset(node, 0, sizeof(*node));
    return athena_dom_node(image, athena_detail_semantic_find_id(image, id), node);
#else
    (void)image;
    (void)id;
    (void)node;
    return 0u;
#endif
}

uint8_t athena_css_rule(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_css_rule_t* rule) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((rule == 0) || !athena_detail_semantic_valid(image))
    {
        return 0u;
    }
    memset(rule, 0, sizeof(*rule));
    if (rule_index >= image->rules.count)
    {
        return 0u;
    }
    memcpy(rule, image->rules.data + (size_t)rule_index * sizeof(*rule),
        sizeof(*rule));
    return 1u;
#else
    (void)image;
    (void)rule_index;
    (void)rule;
    return 0u;
#endif
}

#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
static athena_status_t athena_detail_semantic_rule_range(
    const athena_semantic_image_t* image, uint16_t rule_index,
    const athena_package_section_view_t* table, uint16_t first, uint16_t count,
    uint16_t stride, athena_package_section_view_t* output) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((output == 0) || !athena_detail_semantic_valid(image))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(output, 0, sizeof(*output));
    if ((rule_index >= image->rules.count) ||
        ((uint32_t)first + count > table->count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    *output = *table;
    output->data += (size_t)first * stride;
    output->count = count;
    output->size = (uint32_t)count * stride;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)image;
    (void)rule_index;
    (void)table;
    (void)first;
    (void)count;
    (void)stride;
    (void)output;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}
#endif

athena_status_t athena_css_selector_parts(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_package_section_view_t* parts)
    ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((image == 0) || (rule_index >= image->rules.count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_css_rule_t rule;
    memcpy(&rule, image->rules.data + (size_t)rule_index * sizeof(rule),
        sizeof(rule));
    return athena_detail_semantic_rule_range(image, rule_index, &image->parts,
        rule.first_part, rule.part_count, (uint16_t)sizeof(athena_css_selector_part_t),
        parts);
#else
    (void)image;
    (void)rule_index;
    (void)parts;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_css_declarations(const athena_semantic_image_t* image,
    uint16_t rule_index, athena_package_section_view_t* declarations)
    ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((image == 0) || (rule_index >= image->rules.count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_css_rule_t rule;
    memcpy(&rule, image->rules.data + (size_t)rule_index * sizeof(rule),
        sizeof(rule));
    return athena_detail_semantic_rule_range(image, rule_index, &image->declarations,
        rule.first_declaration, rule.declaration_count,
        (uint16_t)sizeof(athena_css_declaration_t), declarations);
#else
    (void)image;
    (void)rule_index;
    (void)declarations;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_css_lookup(const athena_semantic_image_t* image,
    athena_text_view_t name, uint16_t kind,
    athena_package_section_view_t* matches) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    uint16_t string_id;
    uint32_t left;
    uint32_t right;
    uint32_t first;
    if ((matches == 0) || !athena_detail_semantic_valid(image))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(matches, 0, sizeof(*matches));
    if ((kind != ATHENA_CSS_LOOKUP_TAG) && (kind != ATHENA_CSS_LOOKUP_ID) &&
        (kind != ATHENA_CSS_LOOKUP_CLASS))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (!athena_detail_semantic_string_find(image, name,
            kind == ATHENA_CSS_LOOKUP_TAG ? 1u : 0u, &string_id))
    {
        *matches = image->lookup;
        matches->data = 0;
        matches->size = 0u;
        matches->count = 0u;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
    left = 0u;
    right = image->lookup.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_css_lookup_t lookup;
        memcpy(&lookup, image->lookup.data + (size_t)middle * sizeof(lookup),
            sizeof(lookup));
        if ((lookup.string_id < string_id) ||
            ((lookup.string_id == string_id) && (lookup.kind < kind)))
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    first = left;
    right = image->lookup.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_css_lookup_t lookup;
        memcpy(&lookup, image->lookup.data + (size_t)middle * sizeof(lookup),
            sizeof(lookup));
        if ((lookup.string_id > string_id) ||
            ((lookup.string_id == string_id) && (lookup.kind > kind)))
        {
            right = middle;
        }
        else
        {
            left = middle + 1u;
        }
    }
    *matches = image->lookup;
    matches->data += (size_t)first * sizeof(athena_css_lookup_t);
    matches->count = (uint16_t)(left - first);
    matches->size = (uint32_t)matches->count * sizeof(athena_css_lookup_t);
    if (matches->count == 0u)
    {
        matches->data = 0;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)image;
    (void)name;
    (void)kind;
    (void)matches;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

/* ========================================================================== */
/* SECTION 29A — RFC 1866 FORM STATE AND URLENCODING                           */
/* ========================================================================== */

#if (ATHENA_HTML20_ENABLED || ATHENA_HTML32_ENABLED || ATHENA_HTML401_ENABLED || \
    ATHENA_XHTML_ENABLED || ATHENA_HTML50_ENABLED) && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
static uint8_t athena_detail_html20_is(const athena_semantic_image_t* image,
    const athena_dom_node_t& node, const char* name) ATHENA_NOEXCEPT
{
    athena_text_view_t text;
    return ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT) &&
        athena_semantic_string(image, node.name_id, &text) &&
        athena_text_view_equal(text, athena_text_view_from_z(name));
}

static uint8_t athena_detail_html20_fold_equal(athena_text_view_t left,
    const char* right) ATHENA_NOEXCEPT
{
    const uint32_t size = (uint32_t)strlen(right);
    if (left.size != size) return 0u;
    for (uint32_t index = 0u; index < size; ++index)
        if (athena_detail_semantic_fold((uint8_t)left.data[index]) !=
            athena_detail_semantic_fold((uint8_t)right[index])) return 0u;
    return 1u;
}

static uint16_t athena_detail_html20_attr(const athena_semantic_image_t* image,
    uint16_t node_index, const char* name) ATHENA_NOEXCEPT
{
    athena_dom_attribute_t attribute;
    return athena_dom_attribute_find(image, node_index,
        athena_text_view_from_z(name), &attribute) ? attribute.value_id : ATHENA_INVALID_ID16;
}

static uint8_t athena_detail_html20_has(const athena_semantic_image_t* image,
    uint16_t node_index, const char* name) ATHENA_NOEXCEPT
{
    return athena_detail_html20_attr(image, node_index, name) != ATHENA_INVALID_ID16;
}

static athena_text_view_t athena_detail_html20_value(const athena_semantic_image_t* image,
    uint16_t node_index, const char* name, const char* fallback) ATHENA_NOEXCEPT
{
    const uint16_t id = athena_detail_html20_attr(image, node_index, name);
    athena_text_view_t text;
    if ((id != ATHENA_INVALID_ID16) && athena_semantic_string(image, id, &text)) return text;
    return athena_text_view_from_z(fallback);
}

#if ATHENA_HTML20_ENABLED || ATHENA_HTML32_ENABLED || ATHENA_HTML401_ENABLED || \
    ATHENA_XHTML_ENABLED
static athena_text_view_t athena_detail_html20_type(const athena_semantic_image_t* image,
    uint16_t node_index) ATHENA_NOEXCEPT
{
    return athena_detail_html20_value(image, node_index, "type", "text");
}

static athena_status_t athena_detail_html20_action(const athena_semantic_image_t* image,
    const athena_dom_node_t& form, uint16_t form_index, athena_text_view_t* action)
    ATHENA_NOEXCEPT
{
    const uint16_t id = athena_detail_html20_attr(image, form_index, "action");
    if ((id != ATHENA_INVALID_ID16) && athena_semantic_string(image, id, action))
        return ATHENA_STATUS_SUCCESS;
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, index, &node) || node.document_id != form.document_id)
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        if (athena_detail_html20_is(image, node, "base"))
        {
            const uint16_t href = athena_detail_html20_attr(image, index, "href");
            if (href != ATHENA_INVALID_ID16 && athena_semantic_string(image, href, action))
                return ATHENA_STATUS_SUCCESS;
        }
    }
    athena_document_record_t document;
    if (!athena_package_document_find(image->package, form.document_id, &document))
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    athena_package_section_t manifest_section;
    athena_package_section_t strings_section;
    athena_package_section_view_t manifest;
    athena_package_section_view_t strings;
    if (!athena_package_section_find(&image->package->header, image->package->payload,
        ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, &manifest_section) ||
        !athena_package_section_find(&image->package->header, image->package->payload,
            ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, &strings_section) ||
        athena_package_section_view(&image->package->header, image->package->payload,
            &manifest_section, &manifest) != ATHENA_STATUS_SUCCESS ||
        athena_package_section_view(&image->package->header, image->package->payload,
            &strings_section, &strings) != ATHENA_STATUS_SUCCESS ||
        document.html_source_index >= manifest.count)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    athena_source_record_t source;
    memcpy(&source, manifest.data + document.html_source_index * sizeof(source), sizeof(source));
    if (source.path_offset > strings.size || source.path_size > strings.size - source.path_offset)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    *action = athena_text_view_make((const char*)strings.data + source.path_offset,
        source.path_size);
    return ATHENA_STATUS_SUCCESS;
}
#endif

static athena_status_t athena_detail_html20_byte(char* output, uint32_t capacity,
    uint32_t* used, uint8_t value) ATHENA_NOEXCEPT
{
    if (*used >= capacity) return ATHENA_STATUS_OUT_OF_MEMORY;
    output[*used] = (char)value;
    ++*used;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html20_bytes(char* output, uint32_t capacity,
    uint32_t* used, athena_text_view_t text) ATHENA_NOEXCEPT
{
    for (uint32_t index = 0u; index < text.size; ++index)
    {
        const athena_status_t status = athena_detail_html20_byte(output, capacity,
            used, (uint8_t)text.data[index]);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

#if ATHENA_HTML20_ENABLED || ATHENA_HTML32_ENABLED || ATHENA_HTML401_ENABLED || \
    ATHENA_XHTML_ENABLED
static athena_status_t athena_detail_html20_escape(char* output, uint32_t capacity,
    uint32_t* used, athena_text_view_t text) ATHENA_NOEXCEPT
{
    static const char hex[] = "0123456789ABCDEF";
    for (uint32_t index = 0u; index < text.size; ++index)
    {
        const uint8_t value = (uint8_t)text.data[index];
        if (value == (uint8_t)'\r' || value == (uint8_t)'\n')
        {
            if (value == (uint8_t)'\n' && index != 0u &&
                text.data[index - 1u] == '\r') continue;
            const athena_status_t status = athena_detail_html20_bytes(output, capacity,
                used, athena_text_view_from_z("%0D%0A"));
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        if (value == (uint8_t)' ')
        {
            const athena_status_t status = athena_detail_html20_byte(output, capacity,
                used, (uint8_t)'+');
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        const uint8_t alpha = (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
            (value >= (uint8_t)'a' && value <= (uint8_t)'z');
        const uint8_t digit = value >= (uint8_t)'0' && value <= (uint8_t)'9';
        if (alpha || digit || value == (uint8_t)'-' || value == (uint8_t)'_' ||
            value == (uint8_t)'.' || value == (uint8_t)'~')
        {
            const athena_status_t status = athena_detail_html20_byte(output, capacity,
                used, value);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        athena_status_t status = athena_detail_html20_byte(output, capacity,
            used, (uint8_t)'%');
        if (status == ATHENA_STATUS_SUCCESS)
            status = athena_detail_html20_byte(output, capacity, used, (uint8_t)hex[value >> 4u]);
        if (status == ATHENA_STATUS_SUCCESS)
            status = athena_detail_html20_byte(output, capacity, used,
                (uint8_t)hex[value & 0x0Fu]);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html20_pair(const athena_semantic_image_t* image,
    athena_text_view_t name, athena_text_view_t value, char* output, uint32_t capacity,
    uint32_t* used, uint16_t* fields, uint8_t* first) ATHENA_NOEXCEPT
{
    (void)image;
    if (*first == 0u)
    {
        const athena_status_t status = athena_detail_html20_byte(output, capacity,
            used, (uint8_t)'&');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    *first = 0u;
    athena_status_t status = athena_detail_html20_escape(output, capacity, used, name);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html20_byte(output, capacity, used, (uint8_t)'=');
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html20_escape(output, capacity, used, value);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (*fields == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
    ++*fields;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html20_content(const athena_semantic_image_t* image,
    const athena_dom_node_t& node, char* output, uint32_t capacity, uint32_t* used)
    ATHENA_NOEXCEPT
{
    uint16_t child = node.first_child;
    while (child != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t text;
        memcpy(&text, image->nodes.data + (size_t)child * sizeof(text), sizeof(text));
        if ((text.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT)
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        athena_text_view_t content;
        if (!athena_semantic_string(image, text.text_id, &content))
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        const athena_status_t status = athena_detail_html20_escape(output, capacity,
            used, content);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        child = text.next_sibling;
    }
    return ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_html20_selected(const athena_semantic_image_t* image,
    const athena_dom_node_t& form, uint16_t form_index, uint16_t input_index) ATHENA_NOEXCEPT
{
    if (athena_detail_html20_has(image, input_index, "checked")) return 1u;
    const athena_text_view_t name = athena_detail_html20_value(image, input_index, "name", "");
    uint8_t has_checked = 0u;
    for (uint16_t index = (uint16_t)(form_index + 1u); index < form.subtree_end; ++index)
    {
        athena_dom_node_t other;
        memcpy(&other, image->nodes.data + (size_t)index * sizeof(other), sizeof(other));
        if (!athena_detail_html20_is(image, other, "input")) continue;
        const athena_text_view_t type = athena_detail_html20_type(image, index);
        if (!athena_detail_html20_fold_equal(type, "radio") ||
            !athena_text_view_equal(athena_detail_html20_value(image, index, "name", ""), name))
            continue;
        if (athena_detail_html20_has(image, index, "checked")) has_checked = 1u;
        if (has_checked != 0u) return 0u;
        return (uint8_t)(index == input_index);
    }
    return 0u;
}
#endif

static uint8_t athena_detail_html20_option_disabled(const athena_semantic_image_t* image,
    uint16_t option_index, uint16_t select_index) ATHENA_NOEXCEPT
{
    if (athena_detail_html20_has(image, option_index, "disabled")) return 1u;
    athena_dom_node_t option;
    memcpy(&option, image->nodes.data + (size_t)option_index * sizeof(option), sizeof(option));
    if (option.parent == select_index || option.parent == ATHENA_INVALID_ID16) return 0u;
    athena_dom_node_t parent;
    memcpy(&parent, image->nodes.data + (size_t)option.parent * sizeof(parent), sizeof(parent));
    return (uint8_t)(athena_detail_html20_is(image, parent, "optgroup") &&
        athena_detail_html20_has(image, option.parent, "disabled"));
}

static uint16_t athena_detail_html20_next_option(const athena_semantic_image_t* image,
    const athena_dom_node_t& select, uint16_t select_index, uint16_t previous) ATHENA_NOEXCEPT
{
    uint16_t current = select.first_child;
    if (previous != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t option;
        memcpy(&option, image->nodes.data + (size_t)previous * sizeof(option), sizeof(option));
        current = option.next_sibling;
        if (current == ATHENA_INVALID_ID16 && option.parent != ATHENA_INVALID_ID16 &&
            option.parent != select_index)
        {
            athena_dom_node_t parent;
            memcpy(&parent, image->nodes.data + (size_t)option.parent * sizeof(parent),
                sizeof(parent));
            current = parent.next_sibling;
        }
    }
    while (current != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t node;
        memcpy(&node, image->nodes.data + (size_t)current * sizeof(node), sizeof(node));
        if (athena_detail_html20_is(image, node, "option")) return current;
        if (athena_detail_html20_is(image, node, "optgroup"))
        {
            uint16_t nested = node.first_child;
            while (nested != ATHENA_INVALID_ID16)
            {
                athena_dom_node_t option;
                memcpy(&option, image->nodes.data + (size_t)nested * sizeof(option),
                    sizeof(option));
                if (athena_detail_html20_is(image, option, "option")) return nested;
                nested = option.next_sibling;
            }
        }
        current = node.next_sibling;
    }
    return ATHENA_INVALID_ID16;
}

athena_status_t athena_html20_form_encode(const athena_semantic_image_t* image,
    uint16_t form_index, athena_html20_form_method_t method,
    char* output, uint32_t output_size, athena_html20_form_request_t* request)
    ATHENA_NOEXCEPT
{
#if !(ATHENA_HTML20_ENABLED || ATHENA_HTML32_ENABLED || ATHENA_HTML401_ENABLED || \
    ATHENA_XHTML_ENABLED)
    (void)image;
    (void)form_index;
    (void)method;
    (void)output;
    (void)output_size;
    (void)request;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#else
    if (!athena_detail_semantic_valid(image) || request == 0 ||
        (method != ATHENA_HTML20_FORM_METHOD_GET &&
            method != ATHENA_HTML20_FORM_METHOD_POST) ||
        (output == 0 && output_size != 0u))
        return ATHENA_STATUS_INVALID_ARGUMENT;
    memset(request, 0, sizeof(*request));
    if (image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_2_0 &&
        image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_3_2 &&
        image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_4_01 &&
        image->package->header.html_profile != ATHENA_HTML_PROFILE_XHTML_1_0 &&
        image->package->header.html_profile != ATHENA_HTML_PROFILE_XHTML_1_1)
        return ATHENA_STATUS_PROFILE_MISMATCH;
#if !ATHENA_XHTML_ENABLED
    if (image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_0 ||
        image->package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_1)
        return ATHENA_STATUS_NOT_COMPILED;
#endif
    if (form_index >= image->nodes.count) return ATHENA_STATUS_INVALID_ARGUMENT;
    athena_dom_node_t form;
    if (!athena_dom_node(image, form_index, &form))
        return ATHENA_STATUS_INVALID_ARGUMENT;
    if (!athena_detail_html20_is(image, form, "form") || form.subtree_end > image->nodes.count)
        return ATHENA_STATUS_INVALID_ARGUMENT;
    athena_text_view_t action;
    athena_status_t status = athena_detail_html20_action(image, form, form_index, &action);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    uint32_t used = 0u;
    status = athena_detail_html20_bytes(output, output_size, &used, action);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    const uint32_t action_size = used;
    if (method == ATHENA_HTML20_FORM_METHOD_GET)
    {
        status = athena_detail_html20_byte(output, output_size, &used, (uint8_t)'?');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    uint16_t fields = 0u;
    uint8_t first = 1u;
    for (uint16_t index = (uint16_t)(form_index + 1u); index < form.subtree_end; ++index)
    {
        athena_dom_node_t node;
        memcpy(&node, image->nodes.data + (size_t)index * sizeof(node), sizeof(node));
        const athena_text_view_t name = athena_detail_html20_value(image, index, "name", "");
        if (athena_detail_html20_is(image, node, "input"))
        {
            if (athena_detail_html20_has(image, index, "disabled")) continue;
            const athena_text_view_t type = athena_detail_html20_type(image, index);
            if (athena_detail_html20_fold_equal(type, "submit") ||
                athena_detail_html20_fold_equal(type, "reset") ||
                athena_detail_html20_fold_equal(type, "image") ||
                athena_detail_html20_fold_equal(type, "file") ||
                athena_detail_html20_fold_equal(type, "button")) continue;
            if (athena_detail_html20_fold_equal(type, "checkbox") &&
                !athena_detail_html20_has(image, index, "checked")) continue;
            if (athena_detail_html20_fold_equal(type, "radio") &&
                !athena_detail_html20_selected(image, form, form_index, index)) continue;
            const athena_text_view_t value = athena_detail_html20_value(image, index, "value", "");
            status = athena_detail_html20_pair(image, name, value, output, output_size,
                &used, &fields, &first);
        }
        else if (athena_detail_html20_is(image, node, "textarea"))
        {
            if (athena_detail_html20_has(image, index, "disabled")) continue;
            const uint32_t begin = used;
            status = athena_detail_html20_pair(image, name,
                athena_text_view_make(output + begin, 0u), output, output_size,
                &used, &fields, &first);
            if (status == ATHENA_STATUS_SUCCESS)
                status = athena_detail_html20_content(image, node, output, output_size, &used);
        }
        else if (athena_detail_html20_is(image, node, "select"))
        {
            if (athena_detail_html20_has(image, index, "disabled")) continue;
            uint16_t first_option = ATHENA_INVALID_ID16;
            uint16_t selected = 0u;
            athena_dom_node_t option;
            for (uint16_t option_index = athena_detail_html20_next_option(image, node, index,
                ATHENA_INVALID_ID16); option_index != ATHENA_INVALID_ID16;)
            {
                memcpy(&option, image->nodes.data + (size_t)option_index * sizeof(option),
                    sizeof(option));
                if (athena_detail_html20_option_disabled(image, option_index, index))
                {
                    option_index = athena_detail_html20_next_option(image, node, index, option_index);
                    continue;
                }
                if (first_option == ATHENA_INVALID_ID16) first_option = option_index;
                if (athena_detail_html20_has(image, option_index, "selected")) ++selected;
                option_index = athena_detail_html20_next_option(image, node, index, option_index);
            }
            const uint8_t multiple = athena_detail_html20_has(image, index, "multiple");
            uint8_t included = 0u;
            for (uint16_t option_index = athena_detail_html20_next_option(image, node, index,
                ATHENA_INVALID_ID16); option_index != ATHENA_INVALID_ID16;)
            {
                memcpy(&option, image->nodes.data + (size_t)option_index * sizeof(option),
                    sizeof(option));
                const uint8_t chosen = athena_detail_html20_has(image, option_index, "selected") ||
                    (selected == 0u && option_index == first_option);
                if (!chosen || athena_detail_html20_option_disabled(image, option_index, index) ||
                    (multiple == 0u && included != 0u))
                {
                    option_index = athena_detail_html20_next_option(image, node, index, option_index);
                    continue;
                }
                const uint16_t value_id = athena_detail_html20_attr(image, option_index, "value");
                if (value_id != ATHENA_INVALID_ID16)
                {
                    athena_text_view_t value;
                    if (!athena_semantic_string(image, value_id, &value))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    status = athena_detail_html20_pair(image, name, value, output, output_size,
                        &used, &fields, &first);
                }
                else
                {
                    status = athena_detail_html20_pair(image, name,
                        athena_text_view_make(0, 0u), output, output_size,
                        &used, &fields, &first);
                    if (status == ATHENA_STATUS_SUCCESS)
                        status = athena_detail_html20_content(image, option, output,
                            output_size, &used);
                }
                if (status != ATHENA_STATUS_SUCCESS) break;
                included = 1u;
                option_index = athena_detail_html20_next_option(image, node, index, option_index);
            }
        }
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (method == ATHENA_HTML20_FORM_METHOD_GET)
    {
        request->target = athena_text_view_make(output, used);
        request->body = athena_text_view_make(0, 0u);
    }
    else
    {
        request->target = athena_text_view_make(output, action_size);
        request->body = athena_text_view_make(output + action_size, used - action_size);
    }
    request->content_type = athena_text_view_from_z("application/x-www-form-urlencoded");
    request->method = method;
    request->field_count = fields;
    return ATHENA_STATUS_SUCCESS;
#endif
}
#else
athena_status_t athena_html20_form_encode(const athena_semantic_image_t* image,
    uint16_t form_index, athena_html20_form_method_t method,
    char* output, uint32_t output_size, athena_html20_form_request_t* request)
    ATHENA_NOEXCEPT
{
    (void)image;
    (void)form_index;
    (void)method;
    (void)output;
    (void)output_size;
    (void)request;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
#endif

#if ATHENA_HTML50_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
enum
{
    ATHENA_DETAIL_HTML50_TEXT = 1,
    ATHENA_DETAIL_HTML50_SEARCH,
    ATHENA_DETAIL_HTML50_TEL,
    ATHENA_DETAIL_HTML50_URL,
    ATHENA_DETAIL_HTML50_EMAIL,
    ATHENA_DETAIL_HTML50_PASSWORD,
    ATHENA_DETAIL_HTML50_HIDDEN,
    ATHENA_DETAIL_HTML50_DATETIME,
    ATHENA_DETAIL_HTML50_DATE,
    ATHENA_DETAIL_HTML50_MONTH,
    ATHENA_DETAIL_HTML50_WEEK,
    ATHENA_DETAIL_HTML50_TIME,
    ATHENA_DETAIL_HTML50_DATETIME_LOCAL,
    ATHENA_DETAIL_HTML50_NUMBER,
    ATHENA_DETAIL_HTML50_RANGE,
    ATHENA_DETAIL_HTML50_COLOR,
    ATHENA_DETAIL_HTML50_CHECKBOX,
    ATHENA_DETAIL_HTML50_RADIO,
    ATHENA_DETAIL_HTML50_FILE,
    ATHENA_DETAIL_HTML50_SUBMIT,
    ATHENA_DETAIL_HTML50_IMAGE,
    ATHENA_DETAIL_HTML50_RESET,
    ATHENA_DETAIL_HTML50_BUTTON
};

static uint8_t athena_detail_html50_space(char value) ATHENA_NOEXCEPT
{
    return (uint8_t)(value == ' ' || value == '\t' || value == '\r' ||
        value == '\n' || value == '\f');
}

static uint8_t athena_detail_html50_type(const athena_semantic_image_t* image,
    uint16_t node_index) ATHENA_NOEXCEPT
{
    static const char* const names[] = {
        "text", "search", "tel", "url", "email", "password", "hidden",
        "datetime", "date", "month", "week", "time", "datetime-local",
        "number", "range", "color", "checkbox", "radio", "file", "submit",
        "image", "reset", "button"
    };
    const athena_text_view_t type = athena_detail_html20_value(image, node_index,
        "type", "text");
    for (uint8_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
        if (athena_detail_html20_fold_equal(type, names[index]))
        {
            const uint8_t result = (uint8_t)(index + 1u);
            if (image->package->header.html_profile == ATHENA_HTML_PROFILE_HTML_5_0 &&
                (result == ATHENA_DETAIL_HTML50_DATETIME || result == ATHENA_DETAIL_HTML50_MONTH ||
                    result == ATHENA_DETAIL_HTML50_WEEK || result == ATHENA_DETAIL_HTML50_DATETIME_LOCAL))
                return ATHENA_DETAIL_HTML50_TEXT;
            return result;
        }
    return ATHENA_DETAIL_HTML50_TEXT;
}

static uint16_t athena_detail_html50_owner(const athena_semantic_image_t* image,
    uint16_t node_index) ATHENA_NOEXCEPT
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, node_index, &node)) return ATHENA_INVALID_ID16;
    const uint16_t form_id = athena_detail_html20_attr(image, node_index, "form");
    if (form_id != ATHENA_INVALID_ID16)
    {
        athena_text_view_t id;
        athena_dom_node_t form;
        const uint16_t owner = athena_semantic_string(image, form_id, &id) ?
            athena_detail_semantic_find_id(image, id) : ATHENA_INVALID_ID16;
        if (owner == ATHENA_INVALID_ID16 || !athena_dom_node(image, owner, &form) ||
            form.document_id != node.document_id ||
            !athena_detail_html20_is(image, form, "form")) return ATHENA_INVALID_ID16;
        return owner;
    }
    uint16_t parent = node.parent;
    while (parent != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t ancestor;
        if (!athena_dom_node(image, parent, &ancestor)) return ATHENA_INVALID_ID16;
        if (athena_detail_html20_is(image, ancestor, "form")) return parent;
        parent = ancestor.parent;
    }
    return ATHENA_INVALID_ID16;
}

static uint8_t athena_detail_html50_disabled(const athena_semantic_image_t* image,
    uint16_t node_index) ATHENA_NOEXCEPT
{
    if (athena_detail_html20_has(image, node_index, "disabled")) return 1u;
    athena_dom_node_t node;
    if (!athena_dom_node(image, node_index, &node)) return 1u;
    uint16_t parent = node.parent;
    while (parent != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t ancestor;
        if (!athena_dom_node(image, parent, &ancestor)) return 1u;
        if (athena_detail_html20_is(image, ancestor, "fieldset") &&
            athena_detail_html20_has(image, parent, "disabled"))
        {
            uint16_t legend = ancestor.first_child;
            while (legend != ATHENA_INVALID_ID16)
            {
                athena_dom_node_t child;
                if (!athena_dom_node(image, legend, &child)) return 1u;
                if (athena_detail_html20_is(image, child, "legend")) break;
                legend = child.next_sibling;
            }
            if (legend == ATHENA_INVALID_ID16) return 1u;
            athena_dom_node_t first_legend;
            if (!athena_dom_node(image, legend, &first_legend)) return 1u;
            if (node_index <= legend || node_index >= first_legend.subtree_end) return 1u;
        }
        parent = ancestor.parent;
    }
    return 0u;
}

static uint8_t athena_detail_html50_in_datalist(const athena_semantic_image_t* image,
    uint16_t node_index) ATHENA_NOEXCEPT
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, node_index, &node)) return 1u;
    uint16_t parent = node.parent;
    while (parent != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t ancestor;
        if (!athena_dom_node(image, parent, &ancestor)) return 1u;
        if (athena_detail_html20_is(image, ancestor, "datalist")) return 1u;
        parent = ancestor.parent;
    }
    return 0u;
}

static athena_text_view_t athena_detail_html50_direction(
    const athena_semantic_image_t* image, uint16_t node_index) ATHENA_NOEXCEPT
{
    while (node_index != ATHENA_INVALID_ID16)
    {
        const athena_text_view_t direction = athena_detail_html20_value(image,
            node_index, "dir", "");
        if (athena_detail_html20_fold_equal(direction, "rtl"))
            return athena_text_view_from_z("rtl");
        if (athena_detail_html20_fold_equal(direction, "ltr"))
            return athena_text_view_from_z("ltr");
        athena_dom_node_t node;
        if (!athena_dom_node(image, node_index, &node)) break;
        node_index = node.parent;
    }
    return athena_text_view_from_z("ltr");
}

static athena_status_t athena_detail_html50_action(const athena_semantic_image_t* image,
    const athena_dom_node_t& form, uint16_t form_index, athena_text_view_t* action)
    ATHENA_NOEXCEPT
{
    const athena_text_view_t specified = athena_detail_html20_value(image, form_index,
        "action", "");
    if (specified.size != 0u)
    {
        *action = specified;
        return ATHENA_STATUS_SUCCESS;
    }
    athena_document_record_t document;
    athena_package_section_t manifest_section;
    athena_package_section_t strings_section;
    athena_package_section_view_t manifest;
    athena_package_section_view_t strings;
    if (!athena_package_document_find(image->package, form.document_id, &document) ||
        !athena_package_section_find(&image->package->header, image->package->payload,
            ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, &manifest_section) ||
        !athena_package_section_find(&image->package->header, image->package->payload,
            ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, &strings_section) ||
        athena_package_section_view(&image->package->header, image->package->payload,
            &manifest_section, &manifest) != ATHENA_STATUS_SUCCESS ||
        athena_package_section_view(&image->package->header, image->package->payload,
            &strings_section, &strings) != ATHENA_STATUS_SUCCESS ||
        document.html_source_index >= manifest.count)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    athena_source_record_t source;
    memcpy(&source, manifest.data + document.html_source_index * sizeof(source), sizeof(source));
    if (source.path_offset > strings.size || source.path_size > strings.size - source.path_offset)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    *action = athena_text_view_make((const char*)strings.data + source.path_offset,
        source.path_size);
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_escape(char* output, uint32_t capacity,
    uint32_t* used, athena_text_view_t text) ATHENA_NOEXCEPT
{
    static const char hex[] = "0123456789ABCDEF";
    for (uint32_t index = 0u; index < text.size; ++index)
    {
        const uint8_t value = (uint8_t)text.data[index];
        if (value == (uint8_t)'\r' || value == (uint8_t)'\n')
        {
            if (value == (uint8_t)'\n' && index != 0u && text.data[index - 1u] == '\r')
                continue;
            const athena_status_t status = athena_detail_html20_bytes(output, capacity,
                used, athena_text_view_from_z("%0D%0A"));
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        if (value == (uint8_t)' ')
        {
            const athena_status_t status = athena_detail_html20_byte(output, capacity,
                used, (uint8_t)'+');
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        const uint8_t alpha = (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
            (value >= (uint8_t)'a' && value <= (uint8_t)'z');
        const uint8_t digit = value >= (uint8_t)'0' && value <= (uint8_t)'9';
        if (alpha || digit || value == (uint8_t)'-' || value == (uint8_t)'_' ||
            value == (uint8_t)'.' || value == (uint8_t)'*')
        {
            const athena_status_t status = athena_detail_html20_byte(output, capacity,
                used, value);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            continue;
        }
        athena_status_t status = athena_detail_html20_byte(output, capacity, used,
            (uint8_t)'%');
        if (status == ATHENA_STATUS_SUCCESS)
            status = athena_detail_html20_byte(output, capacity, used,
                (uint8_t)hex[value >> 4u]);
        if (status == ATHENA_STATUS_SUCCESS)
            status = athena_detail_html20_byte(output, capacity, used,
                (uint8_t)hex[value & 0x0Fu]);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

static athena_text_view_t athena_detail_html50_trim(athena_text_view_t text)
    ATHENA_NOEXCEPT
{
    while (text.size != 0u && athena_detail_html50_space(text.data[0]))
    {
        ++text.data;
        --text.size;
    }
    while (text.size != 0u && athena_detail_html50_space(text.data[text.size - 1u]))
        --text.size;
    return text;
}

static athena_status_t athena_detail_html50_value_bytes(char* output,
    uint32_t capacity, uint32_t* used, athena_text_view_t text, uint8_t strip)
    ATHENA_NOEXCEPT
{
    for (uint32_t index = 0u; index < text.size; ++index)
    {
        if (strip != 0u && (text.data[index] == '\r' || text.data[index] == '\n')) continue;
        const athena_status_t status = athena_detail_html50_escape(output, capacity,
            used, athena_text_view_make(text.data + index, 1u));
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

typedef struct athena_detail_html50_buffer_t
{
    char* data;
    uint32_t capacity;
    uint32_t size;
} athena_detail_html50_buffer_t;

typedef struct athena_detail_html50_clock_t
{
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint16_t millisecond;
    uint8_t fraction_digits;
} athena_detail_html50_clock_t;

static uint8_t athena_detail_html50_digit(char value) ATHENA_NOEXCEPT
{
    return (uint8_t)(value >= '0' && value <= '9');
}

static uint8_t athena_detail_html50_year(athena_text_view_t text, uint32_t* cursor,
    uint16_t* year_mod, uint32_t* year_size) ATHENA_NOEXCEPT
{
    const uint32_t begin = *cursor;
    uint16_t modulo = 0u;
    uint8_t nonzero = 0u;
    while (*cursor < text.size && athena_detail_html50_digit(text.data[*cursor]))
    {
        modulo = (uint16_t)((modulo * 10u + (uint16_t)(text.data[*cursor] - '0')) % 400u);
        nonzero = (uint8_t)(nonzero || text.data[*cursor] != '0');
        ++*cursor;
    }
    if (*cursor - begin < 4u || nonzero == 0u) return 0u;
    *year_mod = modulo;
    *year_size = *cursor - begin;
    return 1u;
}

static uint8_t athena_detail_html50_two(athena_text_view_t text, uint32_t* cursor,
    uint8_t* value) ATHENA_NOEXCEPT
{
    if (*cursor + 2u > text.size || !athena_detail_html50_digit(text.data[*cursor]) ||
        !athena_detail_html50_digit(text.data[*cursor + 1u])) return 0u;
    *value = (uint8_t)((text.data[*cursor] - '0') * 10u + text.data[*cursor + 1u] - '0');
    *cursor += 2u;
    return 1u;
}

static uint8_t athena_detail_html50_month_part(athena_text_view_t text, uint32_t* cursor,
    uint16_t* year_mod, uint32_t* year_size, uint8_t* month) ATHENA_NOEXCEPT
{
    if (!athena_detail_html50_year(text, cursor, year_mod, year_size) ||
        *cursor >= text.size || text.data[*cursor] != '-') return 0u;
    ++*cursor;
    return athena_detail_html50_two(text, cursor, month) && *month >= 1u && *month <= 12u;
}

static uint8_t athena_detail_html50_leap(uint16_t year_mod) ATHENA_NOEXCEPT
{
    return (uint8_t)((year_mod % 4u == 0u && year_mod % 100u != 0u) || year_mod == 0u);
}

static uint8_t athena_detail_html50_days(uint16_t year_mod, uint8_t month) ATHENA_NOEXCEPT
{
    static const uint8_t days[] = {31u, 28u, 31u, 30u, 31u, 30u, 31u, 31u, 30u, 31u, 30u, 31u};
    return (uint8_t)(days[month - 1u] + ((month == 2u && athena_detail_html50_leap(year_mod)) ? 1u : 0u));
}

static uint8_t athena_detail_html50_date_part(athena_text_view_t text, uint32_t* cursor,
    uint16_t* year_mod, uint32_t* year_size, uint8_t* month, uint8_t* day) ATHENA_NOEXCEPT
{
    if (!athena_detail_html50_month_part(text, cursor, year_mod, year_size, month) ||
        *cursor >= text.size || text.data[*cursor] != '-') return 0u;
    ++*cursor;
    return athena_detail_html50_two(text, cursor, day) && *day >= 1u &&
        *day <= athena_detail_html50_days(*year_mod, *month);
}

static uint8_t athena_detail_html50_date(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint8_t month = 0u;
    uint8_t day = 0u;
    return athena_detail_html50_date_part(text, &cursor, &year_mod, &year_size, &month, &day) &&
        cursor == text.size;
}

static uint8_t athena_detail_html50_month(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint8_t month = 0u;
    return athena_detail_html50_month_part(text, &cursor, &year_mod, &year_size, &month) &&
        cursor == text.size;
}

static uint8_t athena_detail_html50_week(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint8_t week = 0u;
    if (!athena_detail_html50_year(text, &cursor, &year_mod, &year_size) ||
        cursor + 4u != text.size || text.data[cursor] != '-' || text.data[cursor + 1u] != 'W')
        return 0u;
    cursor += 2u;
    if (!athena_detail_html50_two(text, &cursor, &week) || cursor != text.size || week == 0u)
        return 0u;
    const uint16_t previous = (uint16_t)((year_mod + 399u) % 400u);
    const uint8_t january = (uint8_t)((previous + previous / 4u - previous / 100u +
        previous / 400u + 1u) % 7u);
    const uint8_t maximum = (uint8_t)((january == 4u ||
        (january == 3u && athena_detail_html50_leap(year_mod))) ? 53u : 52u);
    return week <= maximum;
}

static uint8_t athena_detail_html50_time_part(athena_text_view_t text, uint32_t* cursor,
    athena_detail_html50_clock_t* clock) ATHENA_NOEXCEPT
{
    memset(clock, 0, sizeof(*clock));
    if (!athena_detail_html50_two(text, cursor, &clock->hour) || clock->hour > 23u ||
        *cursor >= text.size || text.data[*cursor] != ':') return 0u;
    ++*cursor;
    if (!athena_detail_html50_two(text, cursor, &clock->minute) || clock->minute > 59u)
        return 0u;
    if (*cursor < text.size && text.data[*cursor] == ':')
    {
        ++*cursor;
        if (!athena_detail_html50_two(text, cursor, &clock->second) || clock->second > 59u)
            return 0u;
        if (*cursor < text.size && text.data[*cursor] == '.')
        {
            ++*cursor;
            const uint32_t begin = *cursor;
            while (*cursor < text.size && athena_detail_html50_digit(text.data[*cursor]) &&
                *cursor - begin < 3u) ++*cursor;
            clock->fraction_digits = (uint8_t)(*cursor - begin);
            if (clock->fraction_digits == 0u) return 0u;
            for (uint8_t index = 0u; index < clock->fraction_digits; ++index)
                clock->millisecond = (uint16_t)(clock->millisecond * 10u +
                    text.data[begin + index] - '0');
            while (clock->fraction_digits < 3u)
            {
                clock->millisecond = (uint16_t)(clock->millisecond * 10u);
                ++clock->fraction_digits;
            }
        }
    }
    return 1u;
}

static uint8_t athena_detail_html50_time(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    athena_detail_html50_clock_t clock;
    return athena_detail_html50_time_part(text, &cursor, &clock) && cursor == text.size;
}

static athena_status_t athena_detail_html50_append(athena_detail_html50_buffer_t* buffer,
    const char* data, uint32_t size) ATHENA_NOEXCEPT
{
    if (size > buffer->capacity - buffer->size) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    if (size != 0u) memcpy(buffer->data + buffer->size, data, size);
    buffer->size += size;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_byte_value(athena_detail_html50_buffer_t* buffer,
    char value) ATHENA_NOEXCEPT
{
    return athena_detail_html50_append(buffer, &value, 1u);
}

static athena_status_t athena_detail_html50_two_value(athena_detail_html50_buffer_t* buffer,
    uint8_t value) ATHENA_NOEXCEPT
{
    char text[2];
    text[0] = (char)('0' + value / 10u);
    text[1] = (char)('0' + value % 10u);
    return athena_detail_html50_append(buffer, text, 2u);
}

static athena_status_t athena_detail_html50_clock_value(athena_detail_html50_buffer_t* buffer,
    const athena_detail_html50_clock_t& clock) ATHENA_NOEXCEPT
{
    athena_status_t status = athena_detail_html50_two_value(buffer, clock.hour);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(buffer, ':');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(buffer, clock.minute);
    if (status != ATHENA_STATUS_SUCCESS || (clock.second == 0u && clock.millisecond == 0u))
        return status;
    status = athena_detail_html50_byte_value(buffer, ':');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(buffer, clock.second);
    if (status != ATHENA_STATUS_SUCCESS || clock.millisecond == 0u) return status;
    status = athena_detail_html50_byte_value(buffer, '.');
    char digits[3] = {'0', '0', '0'};
    uint16_t fraction = clock.millisecond;
    for (uint8_t index = 3u; index != 0u; --index)
    {
        digits[index - 1u] = (char)('0' + fraction % 10u);
        fraction = (uint16_t)(fraction / 10u);
    }
    uint8_t size = 3u;
    while (size > 1u && digits[size - 1u] == '0') --size;
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_append(buffer, digits, size);
    return status;
}

static athena_status_t athena_detail_html50_local(athena_text_view_t text,
    char* storage, uint32_t capacity, uint32_t* result_size) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint8_t month = 0u;
    uint8_t day = 0u;
    athena_detail_html50_clock_t clock;
    *result_size = 0u;
    if (!athena_detail_html50_date_part(text, &cursor, &year_mod, &year_size, &month, &day) ||
        cursor >= text.size || (text.data[cursor] != 'T' && text.data[cursor] != ' ')) return ATHENA_STATUS_SUCCESS;
    ++cursor;
    if (!athena_detail_html50_time_part(text, &cursor, &clock) || cursor != text.size)
        return ATHENA_STATUS_SUCCESS;
    athena_detail_html50_buffer_t buffer = {storage, capacity, 0u};
    athena_status_t status = athena_detail_html50_append(&buffer, text.data, year_size);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '-');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(&buffer, month);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '-');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(&buffer, day);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, 'T');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_clock_value(&buffer, clock);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    *result_size = buffer.size;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_year_value(athena_detail_html50_buffer_t* buffer,
    athena_text_view_t text, uint32_t year_size, int16_t adjustment) ATHENA_NOEXCEPT
{
    if (adjustment == 0) return athena_detail_html50_append(buffer, text.data, year_size);
    if (year_size > 9u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    uint32_t year = 0u;
    for (uint32_t index = 0u; index < year_size; ++index) year = year * 10u + text.data[index] - '0';
    year = (uint32_t)((int32_t)year + adjustment);
    if (year == 0u) return ATHENA_STATUS_SUCCESS;
    char digits[10];
    uint8_t size = 0u;
    do
    {
        digits[size++] = (char)('0' + year % 10u);
        year /= 10u;
    } while (year != 0u);
    while (size < 4u) digits[size++] = '0';
    char ordered[10];
    for (uint8_t index = 0u; index < size; ++index) ordered[index] = digits[size - index - 1u];
    return athena_detail_html50_append(buffer, ordered, size);
}

static athena_status_t athena_detail_html50_global(athena_text_view_t text,
    char* storage, uint32_t capacity, uint32_t* result_size) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint8_t month = 0u;
    uint8_t day = 0u;
    athena_detail_html50_clock_t clock;
    *result_size = 0u;
    if (!athena_detail_html50_date_part(text, &cursor, &year_mod, &year_size, &month, &day) ||
        cursor >= text.size || (text.data[cursor] != 'T' && text.data[cursor] != ' ')) return ATHENA_STATUS_SUCCESS;
    ++cursor;
    if (!athena_detail_html50_time_part(text, &cursor, &clock) || cursor == text.size)
        return ATHENA_STATUS_SUCCESS;
    int16_t zone = 0;
    if (text.data[cursor] == 'Z')
        ++cursor;
    else
    {
        const char sign = text.data[cursor++];
        if ((sign != '+' && sign != '-') || cursor + 5u != text.size || text.data[cursor + 2u] != ':')
            return ATHENA_STATUS_SUCCESS;
        uint8_t zone_hour = 0u;
        uint8_t zone_minute = 0u;
        if (!athena_detail_html50_two(text, &cursor, &zone_hour) || text.data[cursor++] != ':' ||
            !athena_detail_html50_two(text, &cursor, &zone_minute) || zone_hour > 23u || zone_minute > 59u)
            return ATHENA_STATUS_SUCCESS;
        zone = (int16_t)(zone_hour * 60 + zone_minute);
        if (sign == '-') zone = (int16_t)-zone;
    }
    if (cursor != text.size) return ATHENA_STATUS_SUCCESS;
    int16_t minutes = (int16_t)(clock.hour * 60 + clock.minute - zone);
    int16_t date_adjustment = 0;
    if (minutes < 0)
    {
        minutes = (int16_t)(minutes + 1440);
        date_adjustment = -1;
    }
    else if (minutes >= 1440)
    {
        minutes = (int16_t)(minutes - 1440);
        date_adjustment = 1;
    }
    clock.hour = (uint8_t)(minutes / 60);
    clock.minute = (uint8_t)(minutes % 60);
    int16_t year_adjustment = 0;
    if (date_adjustment < 0)
    {
        if (day > 1u) --day;
        else
        {
            if (month == 1u)
            {
                month = 12u;
                year_adjustment = -1;
                year_mod = (uint16_t)((year_mod + 399u) % 400u);
            }
            else --month;
            day = athena_detail_html50_days(year_mod, month);
        }
    }
    else if (date_adjustment > 0)
    {
        if (day < athena_detail_html50_days(year_mod, month)) ++day;
        else
        {
            day = 1u;
            if (month == 12u)
            {
                month = 1u;
                year_adjustment = 1;
                year_mod = (uint16_t)((year_mod + 1u) % 400u);
            }
            else ++month;
        }
    }
    athena_detail_html50_buffer_t buffer = {storage, capacity, 0u};
    athena_status_t status = athena_detail_html50_year_value(&buffer, text, year_size, year_adjustment);
    if (status != ATHENA_STATUS_SUCCESS || (year_adjustment != 0 && buffer.size == 0u))
        return status;
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '-');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(&buffer, month);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '-');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_two_value(&buffer, day);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, 'T');
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_clock_value(&buffer, clock);
    if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, 'Z');
    if (status != ATHENA_STATUS_SUCCESS) return status;
    *result_size = buffer.size;
    return ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_html50_number(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    if (cursor < text.size && text.data[cursor] == '-') ++cursor;
    uint32_t digits = 0u;
    while (cursor < text.size && athena_detail_html50_digit(text.data[cursor]))
    {
        ++cursor;
        ++digits;
    }
    if (cursor < text.size && text.data[cursor] == '.')
    {
        ++cursor;
        const uint32_t fraction = cursor;
        while (cursor < text.size && athena_detail_html50_digit(text.data[cursor]))
        {
            ++cursor;
            ++digits;
        }
        if (cursor == fraction) return 0u;
    }
    if (digits == 0u) return 0u;
    if (cursor < text.size && (text.data[cursor] == 'e' || text.data[cursor] == 'E'))
    {
        ++cursor;
        if (cursor < text.size && (text.data[cursor] == '+' || text.data[cursor] == '-')) ++cursor;
        const uint32_t begin = cursor;
        while (cursor < text.size && athena_detail_html50_digit(text.data[cursor])) ++cursor;
        if (cursor == begin) return 0u;
    }
    return cursor == text.size;
}

typedef struct athena_detail_html50_decimal_t
{
    int64_t value;
    uint8_t scale;
} athena_detail_html50_decimal_t;

static char athena_detail_html50_decimal_digit(athena_text_view_t text,
    uint32_t begin, uint32_t before, uint32_t index) ATHENA_NOEXCEPT
{
    return text.data[begin + index + (index < before ? 0u : 1u)];
}

static uint8_t athena_detail_html50_scaled(athena_text_view_t text,
    athena_detail_html50_decimal_t* result) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint8_t negative = 0u;
    if (cursor < text.size && text.data[cursor] == '-')
    {
        negative = 1u;
        ++cursor;
    }
    const uint32_t begin = cursor;
    while (cursor < text.size && athena_detail_html50_digit(text.data[cursor])) ++cursor;
    const uint32_t before = cursor - begin;
    uint32_t after = 0u;
    if (cursor < text.size && text.data[cursor] == '.')
    {
        ++cursor;
        const uint32_t fraction = cursor;
        while (cursor < text.size && athena_detail_html50_digit(text.data[cursor])) ++cursor;
        after = cursor - fraction;
    }
    int32_t exponent = 0;
    if (cursor < text.size && (text.data[cursor] == 'e' || text.data[cursor] == 'E'))
    {
        ++cursor;
        int32_t sign = 1;
        if (text.data[cursor] == '+' || text.data[cursor] == '-') sign = text.data[cursor] == '-' ? -1 : 1;
        if (text.data[cursor] == '+' || text.data[cursor] == '-') ++cursor;
        while (cursor < text.size && athena_detail_html50_digit(text.data[cursor]))
        {
            if (exponent > 99) exponent = 100;
            else exponent = exponent * 10 + text.data[cursor] - '0';
            ++cursor;
        }
        exponent *= sign;
    }
    const uint32_t total = before + after;
    uint32_t first = total;
    uint32_t last = 0u;
    for (uint32_t index = 0u; index < total; ++index)
        if (athena_detail_html50_decimal_digit(text, begin, before, index) != '0')
        {
            if (first == total) first = index;
            last = index;
        }
    if (first == total)
    {
        result->value = 0;
        result->scale = 0u;
        return 1u;
    }
    exponent += (int32_t)(total - 1u - last);
    exponent -= (int32_t)after;
    int64_t coefficient = 0;
    for (uint32_t index = first; index <= last; ++index)
    {
        coefficient = coefficient * 10 + athena_detail_html50_decimal_digit(text, begin, before, index) - '0';
        if (coefficient > 2147483647LL) return 0u;
    }
    if (exponent > 0)
    {
        result->scale = 0u;
        while (exponent-- != 0)
        {
            if (coefficient > 214748364LL) return 0u;
            coefficient *= 10;
        }
    }
    else if (exponent < 0)
    {
        if (exponent < -9) return 0u;
        result->scale = (uint8_t)-exponent;
    }
    else result->scale = 0u;
    result->value = negative != 0u ? -coefficient : coefficient;
    return 1u;
}

static athena_status_t athena_detail_html50_range_number(const athena_semantic_image_t* image,
    uint16_t node_index, const char* name, const char* fallback,
    athena_detail_html50_decimal_t* value, athena_text_view_t* literal) ATHENA_NOEXCEPT
{
    const uint16_t id = athena_detail_html20_attr(image, node_index, name);
    athena_text_view_t text = athena_text_view_from_z(fallback);
    if (id != ATHENA_INVALID_ID16 && !athena_semantic_string(image, id, &text))
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    if (!athena_detail_html50_number(text)) text = athena_text_view_from_z(fallback);
    if (!athena_detail_html50_scaled(text, value)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    *literal = text;
    return ATHENA_STATUS_SUCCESS;
}

static int64_t athena_detail_html50_rescale(athena_detail_html50_decimal_t value,
    uint8_t scale) ATHENA_NOEXCEPT
{
    while (value.scale < scale)
    {
        value.value *= 10;
        ++value.scale;
    }
    return value.value;
}

static athena_status_t athena_detail_html50_range_string(int64_t value, uint8_t scale,
    char* storage, uint32_t capacity, uint32_t* result_size) ATHENA_NOEXCEPT
{
    athena_detail_html50_buffer_t buffer = {storage, capacity, 0u};
    if (value < 0)
    {
        const athena_status_t status = athena_detail_html50_byte_value(&buffer, '-');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    uint64_t magnitude = (uint64_t)(value < 0 ? -value : value);
    while (scale != 0u && magnitude % 10u == 0u)
    {
        magnitude /= 10u;
        --scale;
    }
    char reverse[24];
    uint8_t digits = 0u;
    do
    {
        reverse[digits++] = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude != 0u);
    if (scale == 0u)
    {
        for (uint8_t index = digits; index != 0u; --index)
        {
            const athena_status_t status = athena_detail_html50_byte_value(&buffer, reverse[index - 1u]);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
    }
    else if (digits <= scale)
    {
        athena_status_t status = athena_detail_html50_byte_value(&buffer, '0');
        if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '.');
        for (uint8_t index = digits; index < scale; ++index)
            if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, '0');
        for (uint8_t index = digits; index != 0u; --index)
            if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, reverse[index - 1u]);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    else
    {
        for (uint8_t index = digits; index > scale; --index)
        {
            const athena_status_t status = athena_detail_html50_byte_value(&buffer, reverse[index - 1u]);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
        athena_status_t status = athena_detail_html50_byte_value(&buffer, '.');
        for (uint8_t index = scale; index != 0u; --index)
            if (status == ATHENA_STATUS_SUCCESS) status = athena_detail_html50_byte_value(&buffer, reverse[index - 1u]);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    *result_size = buffer.size;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_range(const athena_semantic_image_t* image,
    uint16_t node_index, char* storage, uint32_t capacity, uint32_t* result_size)
    ATHENA_NOEXCEPT
{
    athena_detail_html50_decimal_t minimum = {0, 0u};
    athena_detail_html50_decimal_t maximum = {0, 0u};
    athena_detail_html50_decimal_t step = {0, 0u};
    athena_text_view_t minimum_literal = {0, 0u};
    athena_text_view_t maximum_literal = {0, 0u};
    athena_text_view_t step_literal = {0, 0u};
    athena_status_t status = athena_detail_html50_range_number(image, node_index,
        "min", "0", &minimum, &minimum_literal);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_range_number(image, node_index, "max", "100",
            &maximum, &maximum_literal);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_range_number(image, node_index, "step", "1",
            &step, &step_literal);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (step.value <= 0)
    {
        if (!athena_detail_html50_scaled(athena_text_view_from_z("1"), &step))
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    const athena_text_view_t raw = athena_detail_html20_value(image, node_index, "value", "");
    const uint8_t valid = athena_detail_html50_number(raw);
    athena_detail_html50_decimal_t value = {0, 0u};
    if (valid && !athena_detail_html50_scaled(raw, &value)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    uint8_t scale = minimum.scale > maximum.scale ? minimum.scale : maximum.scale;
    if (step.scale > scale) scale = step.scale;
    if (valid && value.scale > scale) scale = value.scale;
    if (!valid) ++scale;
    if (scale > 10u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    const int64_t low = athena_detail_html50_rescale(minimum, scale);
    const int64_t high = athena_detail_html50_rescale(maximum, scale);
    const int64_t increment = athena_detail_html50_rescale(step, scale);
    int64_t current;
    if (valid) current = athena_detail_html50_rescale(value, scale);
    else if (high < low) current = low;
    else
    {
        const int64_t sum = athena_detail_html50_rescale(minimum, (uint8_t)(scale - 1u)) +
            athena_detail_html50_rescale(maximum, (uint8_t)(scale - 1u));
        if (sum > 1844674407370955161LL || sum < -1844674407370955161LL)
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        current = sum * 5;
    }
    int64_t candidate = current;
    athena_text_view_t literal = athena_text_view_make(0, 0u);
    if (candidate < low)
    {
        candidate = low;
        literal = minimum_literal;
    }
    else if (high >= low && candidate > high)
    {
        candidate = high;
        literal = maximum_literal;
    }
    const int64_t clamped = candidate;
    const athena_text_view_t step_text = athena_detail_html20_value(image, node_index, "step", "");
    if (!athena_detail_html20_fold_equal(step_text, "any") && increment > 0)
    {
        const int64_t base = low;
        const int64_t difference = candidate - base;
        int64_t quotient = difference / increment;
        int64_t remainder = difference % increment;
        if (remainder < 0)
        {
            --quotient;
            remainder += increment;
        }
        if (remainder * 2 >= increment) ++quotient;
        candidate = base + quotient * increment;
        if (candidate < low) candidate = low;
        if (high >= low && candidate > high) candidate = high;
    }
    if (candidate == clamped && literal.size != 0u)
    {
        athena_detail_html50_buffer_t buffer = {storage, capacity, 0u};
        const athena_status_t write_status = athena_detail_html50_append(&buffer, literal.data, literal.size);
        if (write_status == ATHENA_STATUS_SUCCESS) *result_size = buffer.size;
        return write_status;
    }
    if (valid && candidate == current)
    {
        athena_detail_html50_buffer_t buffer = {storage, capacity, 0u};
        const athena_status_t write_status = athena_detail_html50_append(&buffer, raw.data, raw.size);
        if (write_status == ATHENA_STATUS_SUCCESS) *result_size = buffer.size;
        return write_status;
    }
    return athena_detail_html50_range_string(candidate, scale, storage, capacity, result_size);
}

static athena_status_t athena_detail_html50_value(const athena_semantic_image_t* image,
    uint16_t node_index, uint8_t type, char* output, uint32_t capacity, uint32_t* used)
    ATHENA_NOEXCEPT
{
    athena_text_view_t value;
    if (type == ATHENA_DETAIL_HTML50_FILE)
        value = athena_text_view_make(0, 0u);
    else if (type == ATHENA_DETAIL_HTML50_CHECKBOX || type == ATHENA_DETAIL_HTML50_RADIO)
        value = athena_detail_html20_value(image, node_index, "value", "on");
    else
        value = athena_detail_html20_value(image, node_index, "value", "");
    if (type >= ATHENA_DETAIL_HTML50_DATETIME && type <= ATHENA_DETAIL_HTML50_COLOR)
    {
        char normalized[64];
        uint32_t normalized_size = 0u;
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (type == ATHENA_DETAIL_HTML50_DATETIME)
            status = athena_detail_html50_global(value, normalized,
                (uint32_t)sizeof(normalized), &normalized_size);
        else if (type == ATHENA_DETAIL_HTML50_DATETIME_LOCAL)
            status = athena_detail_html50_local(value, normalized,
                (uint32_t)sizeof(normalized), &normalized_size);
        else if (type == ATHENA_DETAIL_HTML50_RANGE)
            status = athena_detail_html50_range(image, node_index, normalized,
                (uint32_t)sizeof(normalized), &normalized_size);
        else if (type == ATHENA_DETAIL_HTML50_DATE && !athena_detail_html50_date(value))
            value.size = 0u;
        else if (type == ATHENA_DETAIL_HTML50_MONTH && !athena_detail_html50_month(value))
            value.size = 0u;
        else if (type == ATHENA_DETAIL_HTML50_WEEK && !athena_detail_html50_week(value))
            value.size = 0u;
        else if (type == ATHENA_DETAIL_HTML50_TIME && !athena_detail_html50_time(value))
            value.size = 0u;
        else if (type == ATHENA_DETAIL_HTML50_NUMBER && !athena_detail_html50_number(value))
            value.size = 0u;
        else if (type == ATHENA_DETAIL_HTML50_COLOR)
        {
            uint8_t valid = (uint8_t)(value.size == 7u && value.data[0] == '#');
            for (uint32_t index = 0u; index < 6u && valid != 0u; ++index)
            {
                const char digit = value.data[index + 1u];
                if (!athena_detail_html50_digit(digit) &&
                    !((digit >= 'a' && digit <= 'f') || (digit >= 'A' && digit <= 'F'))) valid = 0u;
                normalized[index + 1u] = (char)athena_detail_semantic_fold((uint8_t)digit);
            }
            if (valid == 0u)
            {
                value = athena_text_view_from_z("#000000");
            }
            else
            {
                normalized[0] = '#';
                value = athena_text_view_make(normalized, 7u);
            }
        }
        if (status != ATHENA_STATUS_SUCCESS) return status;
        if (type == ATHENA_DETAIL_HTML50_DATETIME ||
            type == ATHENA_DETAIL_HTML50_DATETIME_LOCAL || type == ATHENA_DETAIL_HTML50_RANGE)
            value = athena_text_view_make(normalized, normalized_size);
        return athena_detail_html50_escape(output, capacity, used, value);
    }
    if (type == ATHENA_DETAIL_HTML50_EMAIL &&
        athena_detail_html20_has(image, node_index, "multiple"))
    {
        uint32_t begin = 0u;
        for (uint32_t index = 0u; index <= value.size; ++index)
        {
            if (index != value.size && value.data[index] != ',') continue;
            const athena_status_t status = athena_detail_html50_value_bytes(output,
                capacity, used, athena_detail_html50_trim(athena_text_view_make(
                    value.data + begin, index - begin)), 1u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (index != value.size)
            {
                const athena_status_t comma = athena_detail_html50_escape(output,
                    capacity, used, athena_text_view_from_z(","));
                if (comma != ATHENA_STATUS_SUCCESS) return comma;
            }
            begin = index + 1u;
        }
        return ATHENA_STATUS_SUCCESS;
    }
    if (type == ATHENA_DETAIL_HTML50_URL || type == ATHENA_DETAIL_HTML50_EMAIL)
        value = athena_detail_html50_trim(value);
    const uint8_t strip = (uint8_t)(type == ATHENA_DETAIL_HTML50_TEXT ||
        type == ATHENA_DETAIL_HTML50_SEARCH || type == ATHENA_DETAIL_HTML50_TEL ||
        type == ATHENA_DETAIL_HTML50_URL || type == ATHENA_DETAIL_HTML50_EMAIL ||
        type == ATHENA_DETAIL_HTML50_PASSWORD);
    return athena_detail_html50_value_bytes(output, capacity, used, value, strip);
}

static athena_status_t athena_detail_html50_pair(const athena_semantic_image_t* image,
    uint16_t node_index, athena_text_view_t name, uint8_t type, char* output,
    uint32_t capacity, uint32_t* used, uint16_t* fields, uint8_t* first)
    ATHENA_NOEXCEPT
{
    if (*first == 0u)
    {
        const athena_status_t status = athena_detail_html20_byte(output, capacity,
            used, (uint8_t)'&');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    *first = 0u;
    athena_status_t status = athena_detail_html50_escape(output, capacity, used, name);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html20_byte(output, capacity, used, (uint8_t)'=');
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_value(image, node_index, type, output, capacity, used);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (*fields == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
    ++*fields;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_literal_pair(const athena_semantic_image_t* image,
    athena_text_view_t name, athena_text_view_t value, char* output, uint32_t capacity,
    uint32_t* used, uint16_t* fields, uint8_t* first) ATHENA_NOEXCEPT
{
    (void)image;
    if (*first == 0u)
    {
        const athena_status_t status = athena_detail_html20_byte(output, capacity,
            used, (uint8_t)'&');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    *first = 0u;
    athena_status_t status = athena_detail_html50_escape(output, capacity, used, name);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html20_byte(output, capacity, used, (uint8_t)'=');
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_escape(output, capacity, used, value);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (*fields == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
    ++*fields;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_text(const athena_semantic_image_t* image,
    const athena_dom_node_t& node, char* output, uint32_t capacity, uint32_t* used,
    uint8_t option) ATHENA_NOEXCEPT
{
    uint8_t wrote = 0u;
    uint8_t pending_space = 0u;
    uint16_t child = node.first_child;
    while (child != ATHENA_INVALID_ID16)
    {
        athena_dom_node_t text;
        athena_text_view_t content;
        if (!athena_dom_node(image, child, &text) ||
            (text.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, text.text_id, &content))
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        if (option == 0u)
        {
            const athena_status_t status = athena_detail_html50_escape(output, capacity,
                used, content);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            child = text.next_sibling;
            continue;
        }
        for (uint32_t index = 0u; index < content.size; ++index)
        {
            if (athena_detail_html50_space(content.data[index]))
            {
                pending_space = wrote;
                continue;
            }
            if (pending_space != 0u)
            {
                const athena_status_t status = athena_detail_html20_byte(output, capacity,
                    used, (uint8_t)' ');
                if (status != ATHENA_STATUS_SUCCESS) return status;
                pending_space = 0u;
            }
            const athena_status_t status = athena_detail_html50_escape(output, capacity,
                used, athena_text_view_make(content.data + index, 1u));
            if (status != ATHENA_STATUS_SUCCESS) return status;
            wrote = 1u;
        }
        child = text.next_sibling;
    }
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_option(const athena_semantic_image_t* image,
    uint16_t option_index, athena_text_view_t name, char* output, uint32_t capacity,
    uint32_t* used, uint16_t* fields, uint8_t* first) ATHENA_NOEXCEPT
{
    const uint16_t value_id = athena_detail_html20_attr(image, option_index, "value");
    if (value_id != ATHENA_INVALID_ID16)
        return athena_detail_html50_literal_pair(image, name,
            athena_detail_html20_value(image, option_index, "value", ""), output,
            capacity, used, fields, first);
    const athena_status_t status = athena_detail_html50_literal_pair(image, name,
        athena_text_view_make(0, 0u), output, capacity, used, fields, first);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    athena_dom_node_t option;
    if (!athena_dom_node(image, option_index, &option)) return ATHENA_STATUS_INVALID_ARGUMENT;
    return athena_detail_html50_text(image, option, output, capacity, used, 1u);
}

#define ATHENA_DETAIL_HTML50_REGEX_LIMIT 64u
#define ATHENA_DETAIL_HTML50_REGEX_INVALID_ID 0xFFFFu

enum
{
    ATHENA_DETAIL_HTML50_REGEX_CLASS = 1,
    ATHENA_DETAIL_HTML50_REGEX_SPLIT,
    ATHENA_DETAIL_HTML50_REGEX_MATCH,
    ATHENA_DETAIL_HTML50_REGEX_REPEAT,
    ATHENA_DETAIL_HTML50_REGEX_CAT,
    ATHENA_DETAIL_HTML50_REGEX_ALT,
    ATHENA_DETAIL_HTML50_REGEX_STAR,
    ATHENA_DETAIL_HTML50_REGEX_PLUS,
    ATHENA_DETAIL_HTML50_REGEX_OPTIONAL
};

typedef struct athena_detail_html50_regex_state_t
{
    uint16_t next;
    uint16_t alt;
    uint16_t first_range;
    uint8_t range_count;
    uint8_t kind;
    uint8_t negate;
} athena_detail_html50_regex_state_t;

typedef struct athena_detail_html50_regex_range_t
{
    uint32_t first;
    uint32_t last;
} athena_detail_html50_regex_range_t;

typedef struct athena_detail_html50_regex_term_t
{
    uint16_t first;
    uint16_t second;
    uint16_t kind;
    uint16_t flags;
} athena_detail_html50_regex_term_t;

typedef struct athena_detail_html50_regex_fragment_t
{
    uint16_t start;
    uint64_t next_out;
    uint64_t alt_out;
    uint64_t states;
} athena_detail_html50_regex_fragment_t;

typedef struct athena_detail_html50_regex_t
{
    athena_detail_html50_regex_state_t states[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    athena_detail_html50_regex_range_t ranges[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    uint16_t state_count;
    uint16_t range_count;
    uint16_t start;
    uint16_t match;
} athena_detail_html50_regex_t;

static int16_t athena_detail_html50_regex_state(athena_detail_html50_regex_t* regex,
    uint16_t next, uint16_t alt, uint16_t first_range, uint8_t range_count,
    uint8_t kind, uint8_t negate) ATHENA_NOEXCEPT
{
    if (regex->state_count == ATHENA_DETAIL_HTML50_REGEX_LIMIT) return -1;
    const uint16_t index = regex->state_count++;
    athena_detail_html50_regex_state_t* state = regex->states + index;
    state->next = next;
    state->alt = alt;
    state->first_range = first_range;
    state->range_count = range_count;
    state->kind = kind;
    state->negate = negate;
    return (int16_t)index;
}

static int16_t athena_detail_html50_regex_range(athena_detail_html50_regex_t* regex,
    uint32_t first, uint32_t last) ATHENA_NOEXCEPT
{
    if (regex->range_count == ATHENA_DETAIL_HTML50_REGEX_LIMIT || first > last) return -1;
    const uint16_t index = regex->range_count++;
    regex->ranges[index].first = first;
    regex->ranges[index].last = last;
    return (int16_t)index;
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_new_fragment(
    uint16_t index) ATHENA_NOEXCEPT
{
    athena_detail_html50_regex_fragment_t result;
    result.start = index < ATHENA_DETAIL_HTML50_REGEX_LIMIT ? index :
        ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
    result.next_out = index < ATHENA_DETAIL_HTML50_REGEX_LIMIT ? (uint64_t)1u << index : 0u;
    result.alt_out = 0u;
    result.states = index < ATHENA_DETAIL_HTML50_REGEX_LIMIT ? (uint64_t)1u << index : 0u;
    return result;
}

static void athena_detail_html50_regex_patch(athena_detail_html50_regex_t* regex,
    const athena_detail_html50_regex_fragment_t& fragment, uint16_t target) ATHENA_NOEXCEPT
{
    for (uint16_t index = 0u; index < regex->state_count; ++index)
    {
        if ((fragment.next_out & ((uint64_t)1u << index)) != 0u) regex->states[index].next = target;
        if ((fragment.alt_out & ((uint64_t)1u << index)) != 0u) regex->states[index].alt = target;
    }
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_concat(
    athena_detail_html50_regex_t* regex, athena_detail_html50_regex_fragment_t left,
    athena_detail_html50_regex_fragment_t right) ATHENA_NOEXCEPT
{
    athena_detail_html50_regex_patch(regex, left, right.start);
    athena_detail_html50_regex_fragment_t result;
    result.start = left.start;
    result.next_out = right.next_out;
    result.alt_out = right.alt_out;
    result.states = left.states | right.states;
    return result;
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_alternate(
    athena_detail_html50_regex_t* regex, athena_detail_html50_regex_fragment_t left,
    athena_detail_html50_regex_fragment_t right) ATHENA_NOEXCEPT
{
    const int16_t index = athena_detail_html50_regex_state(regex, left.start, right.start,
        0u, 0u, ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
    athena_detail_html50_regex_fragment_t result = athena_detail_html50_regex_new_fragment(
        (uint16_t)index);
    result.next_out = left.next_out | right.next_out;
    result.alt_out = left.alt_out | right.alt_out;
    result.states = left.states | right.states;
    if (index >= 0) result.states |= (uint64_t)1u << index;
    return result;
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_clone(
    athena_detail_html50_regex_t* regex,
    const athena_detail_html50_regex_fragment_t& fragment) ATHENA_NOEXCEPT
{
    uint16_t mapping[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    uint8_t overflow = 0u;
    for (uint16_t index = 0u; index < ATHENA_DETAIL_HTML50_REGEX_LIMIT; ++index)
        mapping[index] = ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
    for (uint16_t old = 0u; old < regex->state_count; ++old)
        if ((fragment.states & ((uint64_t)1u << old)) != 0u)
        {
            const athena_detail_html50_regex_state_t& source = regex->states[old];
            mapping[old] = (uint16_t)athena_detail_html50_regex_state(regex, 0u, 0u,
                source.first_range, source.range_count, source.kind, source.negate);
            if (mapping[old] >= ATHENA_DETAIL_HTML50_REGEX_LIMIT) overflow = 1u;
        }
    athena_detail_html50_regex_fragment_t result;
    result.start = mapping[fragment.start] < ATHENA_DETAIL_HTML50_REGEX_LIMIT ?
        mapping[fragment.start] : ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
    if (overflow != 0u || result.start == ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
    {
        result.next_out = 0u;
        result.alt_out = 0u;
        result.states = 0u;
        return result;
    }
    result.next_out = 0u;
    result.alt_out = 0u;
    result.states = 0u;
    for (uint16_t old = 0u; old < regex->state_count; ++old)
        if (mapping[old] != ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
        {
            const athena_detail_html50_regex_state_t& source = regex->states[old];
            const uint16_t target = mapping[old];
            regex->states[target].next = source.next < ATHENA_DETAIL_HTML50_REGEX_LIMIT ?
                mapping[source.next] : ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
            regex->states[target].alt = source.alt < ATHENA_DETAIL_HTML50_REGEX_LIMIT ?
                mapping[source.alt] : ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
            result.next_out |= ((fragment.next_out & ((uint64_t)1u << old)) != 0u ?
                ((uint64_t)1u << target) : 0u);
            result.alt_out |= ((fragment.alt_out & ((uint64_t)1u << old)) != 0u ?
                ((uint64_t)1u << target) : 0u);
            result.states |= (uint64_t)1u << target;
        }
    return result;
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_repeat(
    athena_detail_html50_regex_t* regex, athena_detail_html50_regex_fragment_t fragment,
    uint16_t minimum, uint16_t maximum) ATHENA_NOEXCEPT
{
    athena_detail_html50_regex_fragment_t result;
    uint16_t count;
    if (minimum == 0u)
    {
        const int16_t index = athena_detail_html50_regex_state(regex,
            ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, ATHENA_DETAIL_HTML50_REGEX_INVALID_ID,
            0u, 0u, ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
        result = athena_detail_html50_regex_new_fragment((uint16_t)index);
        count = 0u;
    }
    else
    {
        result = fragment;
        count = 1u;
    }
    while (count < minimum)
    {
        result = athena_detail_html50_regex_concat(regex, result,
            athena_detail_html50_regex_clone(regex, fragment));
        ++count;
    }
    if (maximum == ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
    {
        const int16_t index = athena_detail_html50_regex_state(regex, result.start,
            ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, 0u, 0u,
            ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
        const uint64_t owned = result.states;
        athena_detail_html50_regex_patch(regex, result, (uint16_t)index);
        result = athena_detail_html50_regex_new_fragment((uint16_t)index);
        result.next_out = 0u;
        result.alt_out = index >= 0 ? (uint64_t)1u << index : 0u;
        result.states |= owned;
        return result;
    }
    while (count < maximum)
    {
        athena_detail_html50_regex_fragment_t optional = athena_detail_html50_regex_clone(
            regex, fragment);
        const int16_t index = athena_detail_html50_regex_state(regex, optional.start,
            ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, 0u, 0u,
            ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
        if (index >= 0)
        {
            optional.start = (uint16_t)index;
            optional.alt_out |= (uint64_t)1u << index;
        }
        else optional.start = ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
        result = athena_detail_html50_regex_concat(regex, result, optional);
        ++count;
    }
    return result;
}

static athena_detail_html50_regex_fragment_t athena_detail_html50_regex_repeat_kind(
    athena_detail_html50_regex_t* regex, athena_detail_html50_regex_fragment_t fragment,
    uint16_t kind) ATHENA_NOEXCEPT
{
    const int16_t index = athena_detail_html50_regex_state(regex, fragment.start,
        ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, 0u, 0u,
        ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
    if (index < 0) return athena_detail_html50_regex_new_fragment(
        ATHENA_DETAIL_HTML50_REGEX_INVALID_ID);
    athena_detail_html50_regex_fragment_t result;
    result.start = kind == ATHENA_DETAIL_HTML50_REGEX_PLUS ? fragment.start : (uint16_t)index;
    result.next_out = kind == ATHENA_DETAIL_HTML50_REGEX_OPTIONAL ? fragment.next_out : 0u;
    result.alt_out = (uint64_t)1u << index;
    result.states = fragment.states | ((uint64_t)1u << index);
    if (kind == ATHENA_DETAIL_HTML50_REGEX_OPTIONAL)
    {
        result.alt_out |= fragment.alt_out;
        return result;
    }
    athena_detail_html50_regex_patch(regex, fragment, (uint16_t)index);
    return result;
}

static uint64_t athena_detail_html50_regex_closure(athena_detail_html50_regex_t* regex,
    uint64_t active) ATHENA_NOEXCEPT
{
    for (;;)
    {
        uint64_t additions = 0u;
        for (uint16_t index = 0u; index < regex->state_count; ++index)
            if ((active & ((uint64_t)1u << index)) != 0u &&
                regex->states[index].kind == ATHENA_DETAIL_HTML50_REGEX_SPLIT)
            {
                const uint16_t next = regex->states[index].next;
                const uint16_t alt = regex->states[index].alt;
                if (next != ATHENA_DETAIL_HTML50_REGEX_INVALID_ID &&
                    (active & ((uint64_t)1u << next)) == 0u) additions |= (uint64_t)1u << next;
                if (alt != ATHENA_DETAIL_HTML50_REGEX_INVALID_ID &&
                    (active & ((uint64_t)1u << alt)) == 0u) additions |= (uint64_t)1u << alt;
            }
        if (additions == 0u) return active;
        active |= additions;
    }
}

static uint8_t athena_detail_html50_regex_cp(athena_text_view_t text, uint32_t* cursor,
    uint32_t* codepoint) ATHENA_NOEXCEPT
{
    if (*cursor >= text.size) return 0u;
    const uint8_t first = (uint8_t)text.data[(*cursor)++];
    if (first < 0x80u)
    {
        *codepoint = first;
        return 1u;
    }
    if (first < 0xC2u || first > 0xF4u) return 0u;
    const uint8_t length = first < 0xE0u ? 2u : (first < 0xF0u ? 3u : 4u);
    if (length - 1u > text.size - *cursor) return 0u;
    uint32_t value = first & (length == 2u ? 0x1Fu : (length == 3u ? 0x0Fu : 0x07u));
    for (uint8_t index = 1u; index < length; ++index)
    {
        const uint8_t next = (uint8_t)text.data[(*cursor)++];
        if ((next & 0xC0u) != 0x80u) return 0u;
        value = (value << 6u) | (next & 0x3Fu);
    }
    if ((length == 2u && value < 0x80u) || (length == 3u && value < 0x800u) ||
        (length == 4u && value < 0x10000u) || value > 0x10FFFFu ||
        (value >= 0xD800u && value <= 0xDFFFu)) return 0u;
    *codepoint = value;
    return 1u;
}

static uint8_t athena_detail_html50_regex_hex(athena_text_view_t pattern,
    uint32_t* cursor, uint8_t digits, uint32_t* value) ATHENA_NOEXCEPT
{
    static const char hex[] = "0123456789abcdef";
    *value = 0u;
    for (uint8_t index = 0u; index < digits; ++index)
    {
        if (*cursor >= pattern.size) return 0u;
        const char* found = strchr(hex, (char)athena_detail_semantic_fold(
            (uint8_t)pattern.data[(*cursor)++]));
        if (found == 0) return 0u;
        *value = (*value << 4u) | (uint32_t)(found - hex);
    }
    return 1u;
}

static athena_status_t athena_detail_html50_regex_escape(athena_detail_html50_regex_t* regex,
    athena_text_view_t pattern, uint32_t* cursor,
    athena_detail_html50_regex_term_t* term) ATHENA_NOEXCEPT
{
    if (*cursor >= pattern.size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    const char value = pattern.data[(*cursor)++];
    uint8_t negate = 0u;
    uint16_t first = 0u;
    uint16_t count = 0u;
    if (value == 'd' || value == 'D' || value == 'w' || value == 'W' ||
        value == 's' || value == 'S')
    {
        negate = (uint8_t)(value == 'D' || value == 'W' || value == 'S');
        if (value == 'd' || value == 'D')
        {
            first = regex->range_count;
            if (athena_detail_html50_regex_range(regex, '0', '9') < 0)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            count = 1u;
        }
        else if (value == 'w' || value == 'W')
        {
            first = regex->range_count;
            if (athena_detail_html50_regex_range(regex, '0', '9') < 0 ||
                athena_detail_html50_regex_range(regex, 'A', 'Z') < 0 ||
                athena_detail_html50_regex_range(regex, 'a', 'z') < 0 ||
                athena_detail_html50_regex_range(regex, '_', '_') < 0)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            count = 4u;
        }
        else
        {
            first = regex->range_count;
            if (athena_detail_html50_regex_range(regex, 9u, 13u) < 0 ||
                athena_detail_html50_regex_range(regex, 32u, 32u) < 0)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            count = 2u;
        }
    }
    else
    {
        uint32_t codepoint = 0u;
        if (value == 'b' || value == 'B' || value == 'p' || value == 'P' ||
            value == 'k' || athena_detail_html50_digit(value)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        if (value == 'x')
        {
            if (!athena_detail_html50_regex_hex(pattern, cursor, 2u, &codepoint))
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        else if (value == 'u')
        {
            if (*cursor < pattern.size && pattern.data[*cursor] == '{')
            {
                ++*cursor;
                uint32_t begin = *cursor;
                while (*cursor < pattern.size && pattern.data[*cursor] != '}')
                {
                    if (*cursor - begin > 6u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    ++*cursor;
                }
                if (*cursor == begin || *cursor >= pattern.size ||
                    !athena_detail_html50_regex_hex(pattern, &begin,
                        (uint8_t)(*cursor - begin), &codepoint))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                ++*cursor;
            }
            else if (!athena_detail_html50_regex_hex(pattern, cursor, 4u, &codepoint))
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        else
        {
            const uint8_t byte = (uint8_t)(unsigned char)value;
            if (byte >= 0x80u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (value == 'n') codepoint = 10u;
            else if (value == 'r') codepoint = 13u;
            else if (value == 't') codepoint = 9u;
            else if (value == 'f') codepoint = 12u;
            else if (value == 'v') codepoint = 11u;
            else if (strchr("^$\\.*+?()[]{}|/-", value) != 0) codepoint = byte;
            else return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        if (codepoint > 0x10FFFFu || (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        first = regex->range_count;
        if (athena_detail_html50_regex_range(regex, codepoint, codepoint) < 0)
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        count = 1u;
    }
    term->kind = ATHENA_DETAIL_HTML50_REGEX_CLASS;
    term->first = first;
    term->second = count;
    term->flags = negate;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_class(athena_detail_html50_regex_t* regex,
    athena_text_view_t pattern, uint32_t* cursor,
    athena_detail_html50_regex_term_t* term) ATHENA_NOEXCEPT
{
    uint8_t negate = 0u;
    if (*cursor < pattern.size && pattern.data[*cursor] == '^')
    {
        negate = 1u;
        ++*cursor;
    }
    const uint16_t first = regex->range_count;
    uint16_t count = 0u;
    if (*cursor < pattern.size && pattern.data[*cursor] == ']')
    {
        ++*cursor;
        term->kind = ATHENA_DETAIL_HTML50_REGEX_CLASS;
        term->first = first;
        term->second = 0u;
        term->flags = negate;
        return ATHENA_STATUS_SUCCESS;
    }
    while (*cursor < pattern.size && pattern.data[*cursor] != ']')
    {
        uint32_t codepoint = 0u;
        athena_detail_html50_regex_term_t part;
        part.kind = ATHENA_DETAIL_HTML50_REGEX_CLASS;
        part.first = regex->range_count;
        part.second = 0u;
        part.flags = 0u;
        if (pattern.data[*cursor] == '\\')
        {
            ++*cursor;
            const athena_status_t status = athena_detail_html50_regex_escape(regex,
                pattern, cursor, &part);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < part.second; ++index)
                if (regex->ranges[part.first + index].first ==
                    regex->ranges[part.first + index].last)
                    codepoint = regex->ranges[part.first + index].first;
        }
        else if (!athena_detail_html50_regex_cp(pattern, cursor, &codepoint))
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        if (*cursor < pattern.size && pattern.data[*cursor] == '-' &&
            *cursor + 1u < pattern.size && pattern.data[*cursor + 1u] != ']' &&
            (part.second == 0u || (part.second == 1u &&
                regex->ranges[part.first].first == regex->ranges[part.first].last)))
        {
            ++*cursor;
            uint32_t last = 0u;
            if (*cursor < pattern.size && pattern.data[*cursor] == '\\')
            {
                ++*cursor;
                athena_detail_html50_regex_term_t end;
                const athena_status_t status = athena_detail_html50_regex_escape(regex,
                    pattern, cursor, &end);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (end.second != 1u || regex->ranges[end.first].first !=
                    regex->ranges[end.first].last) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                last = regex->ranges[end.first].first;
            }
            else if (!athena_detail_html50_regex_cp(pattern, cursor, &last))
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (codepoint > last) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (part.second != 0u) regex->range_count = part.first;
            if (athena_detail_html50_regex_range(regex, codepoint, last) < 0)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            ++count;
        }
        else
        {
            if (part.second != 0u) count = (uint16_t)(count + part.second);
            else
            {
                if (athena_detail_html50_regex_range(regex, codepoint, codepoint) < 0)
                    return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                ++count;
            }
        }
    }
    if (*cursor >= pattern.size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    ++*cursor;
    term->kind = ATHENA_DETAIL_HTML50_REGEX_CLASS;
    term->first = first;
    term->second = count;
    term->flags = negate;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_atom(athena_detail_html50_regex_t* regex,
    athena_text_view_t pattern, uint32_t* cursor,
    athena_detail_html50_regex_term_t* term) ATHENA_NOEXCEPT
{
    term->kind = ATHENA_DETAIL_HTML50_REGEX_CLASS;
    term->flags = 0u;
    if (*cursor >= pattern.size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    if (pattern.data[*cursor] == '\\')
    {
        ++*cursor;
        return athena_detail_html50_regex_escape(regex, pattern, cursor, term);
    }
    uint32_t codepoint = 0u;
    if (!athena_detail_html50_regex_cp(pattern, cursor, &codepoint))
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    term->first = regex->range_count;
    if (athena_detail_html50_regex_range(regex, codepoint, codepoint) < 0)
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    term->second = 1u;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_push_term(
    athena_detail_html50_regex_term_t* terms, uint16_t* count,
    athena_detail_html50_regex_term_t term) ATHENA_NOEXCEPT
{
    if (*count == ATHENA_DETAIL_HTML50_REGEX_LIMIT) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    terms[(*count)++] = term;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_push_cat(
    athena_detail_html50_regex_term_t* terms, uint16_t* count,
    char* operators, uint16_t* depth) ATHENA_NOEXCEPT
{
    if (*depth != 0u && operators[*depth - 1u] == 'c')
    {
        --*depth;
        athena_detail_html50_regex_term_t term = {0u, 0u, ATHENA_DETAIL_HTML50_REGEX_CAT, 0u};
        const athena_status_t status = athena_detail_html50_regex_push_term(terms, count, term);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (*depth == ATHENA_DETAIL_HTML50_REGEX_LIMIT) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    operators[(*depth)++] = 'c';
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_pop(
    athena_detail_html50_regex_term_t* terms, uint16_t* count,
    char* operators, uint16_t* depth) ATHENA_NOEXCEPT
{
    if (*depth == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    const char op = operators[--*depth];
    if (op == '(') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    athena_detail_html50_regex_term_t term = {0u, 0u,
        (uint16_t)(op == 'c' ? ATHENA_DETAIL_HTML50_REGEX_CAT :
            ATHENA_DETAIL_HTML50_REGEX_ALT), 0u};
    return athena_detail_html50_regex_push_term(terms, count, term);
}

static athena_status_t athena_detail_html50_regex_number(athena_text_view_t pattern,
    uint32_t* cursor, uint16_t* value) ATHENA_NOEXCEPT
{
    if (*cursor >= pattern.size || !athena_detail_html50_digit(pattern.data[*cursor]))
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    uint32_t result = 0u;
    while (*cursor < pattern.size && athena_detail_html50_digit(pattern.data[*cursor]))
    {
        result = result * 10u + (uint32_t)(pattern.data[*cursor] - '0');
        ++*cursor;
        if (result > 65535u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    *value = (uint16_t)result;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_regex_compile(athena_detail_html50_regex_t* regex,
    athena_text_view_t pattern) ATHENA_NOEXCEPT
{
    athena_detail_html50_regex_term_t terms[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    athena_detail_html50_regex_fragment_t fragments[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    char operators[ATHENA_DETAIL_HTML50_REGEX_LIMIT];
    uint16_t term_count = 0u;
    uint16_t fragment_count = 0u;
    uint16_t depth = 0u;
    uint32_t cursor = 0u;
    uint8_t previous = 0u;
    while (cursor < pattern.size)
    {
        const char current = pattern.data[cursor];
        if (current == '*' || current == '+' || current == '?')
        {
            if (previous == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (previous == 2u)
            {
                if (current == '?') return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            athena_detail_html50_regex_term_t term = {0u, 0u,
                (uint16_t)(current == '*' ? ATHENA_DETAIL_HTML50_REGEX_STAR :
                    (current == '+' ? ATHENA_DETAIL_HTML50_REGEX_PLUS :
                        ATHENA_DETAIL_HTML50_REGEX_OPTIONAL)), 0u};
            athena_status_t status = athena_detail_html50_regex_push_term(terms,
                &term_count, term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            previous = 2u;
            ++cursor;
            continue;
        }
        if (current == '{')
        {
            if (previous != 1u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            ++cursor;
            uint16_t minimum = 0u;
            athena_status_t status = athena_detail_html50_regex_number(pattern, &cursor, &minimum);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint16_t maximum = minimum;
            if (cursor < pattern.size && pattern.data[cursor] == ',')
            {
                ++cursor;
                if (cursor < pattern.size && pattern.data[cursor] == '}')
                    maximum = ATHENA_DETAIL_HTML50_REGEX_INVALID_ID;
                else
                {
                    status = athena_detail_html50_regex_number(pattern, &cursor, &maximum);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            if (cursor >= pattern.size || pattern.data[cursor] != '}' || minimum > 8u ||
                (maximum != ATHENA_DETAIL_HTML50_REGEX_INVALID_ID &&
                    (maximum > 8u || maximum < minimum))) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            ++cursor;
            athena_detail_html50_regex_term_t term = {minimum, maximum,
                ATHENA_DETAIL_HTML50_REGEX_REPEAT, 0u};
            status = athena_detail_html50_regex_push_term(terms, &term_count, term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            previous = 2u;
            continue;
        }
        if (current != ')' && current != '|' && previous != 0u)
        {
            const athena_status_t status = athena_detail_html50_regex_push_cat(terms,
                &term_count, operators, &depth);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
        if (current == '(')
        {
            if (cursor + 1u < pattern.size && pattern.data[cursor + 1u] == '?')
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (depth == ATHENA_DETAIL_HTML50_REGEX_LIMIT) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            operators[depth++] = '(';
            previous = 0u;
            ++cursor;
        }
        else if (current == ')')
        {
            while (depth != 0u && operators[depth - 1u] != '(')
            {
                const athena_status_t status = athena_detail_html50_regex_pop(terms,
                    &term_count, operators, &depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if (depth == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            --depth;
            previous = 1u;
            ++cursor;
        }
        else if (current == '|')
        {
            if (previous == 0u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            while (depth != 0u && operators[depth - 1u] != '(')
            {
                const athena_status_t status = athena_detail_html50_regex_pop(terms,
                    &term_count, operators, &depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if (depth == ATHENA_DETAIL_HTML50_REGEX_LIMIT) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            operators[depth++] = '|';
            previous = 0u;
            ++cursor;
        }
        else if (current == '[')
        {
            ++cursor;
            athena_detail_html50_regex_term_t term;
            const athena_status_t status = athena_detail_html50_regex_class(regex,
                pattern, &cursor, &term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            const athena_status_t push = athena_detail_html50_regex_push_term(terms,
                &term_count, term);
            if (push != ATHENA_STATUS_SUCCESS) return push;
            previous = 1u;
        }
        else if (current == '.')
        {
            athena_detail_html50_regex_term_t term = {regex->range_count, 4u,
                ATHENA_DETAIL_HTML50_REGEX_CLASS, 0u};
            if (athena_detail_html50_regex_range(regex, 0u, 9u) < 0 ||
                athena_detail_html50_regex_range(regex, 11u, 12u) < 0 ||
                athena_detail_html50_regex_range(regex, 14u, 0x2027u) < 0 ||
                athena_detail_html50_regex_range(regex, 0x202Au, 0x10FFFFu) < 0)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            const athena_status_t status = athena_detail_html50_regex_push_term(terms,
                &term_count, term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            previous = 1u;
            ++cursor;
        }
        else if (current == '^' || current == '$')
        {
            if ((current == '^' && cursor != 0u) ||
                (current == '$' && cursor + 1u != pattern.size))
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            athena_detail_html50_regex_term_t term = {0u, 0u,
                ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u};
            const athena_status_t status = athena_detail_html50_regex_push_term(terms,
                &term_count, term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            previous = 1u;
            ++cursor;
        }
        else
        {
            athena_detail_html50_regex_term_t term;
            const athena_status_t status = athena_detail_html50_regex_atom(regex,
                pattern, &cursor, &term);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            const athena_status_t push = athena_detail_html50_regex_push_term(terms,
                &term_count, term);
            if (push != ATHENA_STATUS_SUCCESS) return push;
            previous = 1u;
        }
    }
    if (previous == 0u && term_count != 0u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    while (depth != 0u)
    {
        const athena_status_t status = athena_detail_html50_regex_pop(terms,
            &term_count, operators, &depth);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (term_count == 0u)
    {
        const int16_t start = athena_detail_html50_regex_state(regex, 1u,
            ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, 0u, 0u,
            ATHENA_DETAIL_HTML50_REGEX_SPLIT, 0u);
        const int16_t match = athena_detail_html50_regex_state(regex,
            ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, ATHENA_DETAIL_HTML50_REGEX_INVALID_ID,
            0u, 0u, ATHENA_DETAIL_HTML50_REGEX_MATCH, 0u);
        if (start < 0 || match < 0) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        regex->start = (uint16_t)start;
        regex->match = (uint16_t)match;
        return ATHENA_STATUS_SUCCESS;
    }
    for (uint16_t index = 0u; index < term_count; ++index)
    {
        const athena_detail_html50_regex_term_t& term = terms[index];
        if (term.kind == ATHENA_DETAIL_HTML50_REGEX_CLASS ||
            term.kind == ATHENA_DETAIL_HTML50_REGEX_SPLIT)
        {
            const int16_t state = athena_detail_html50_regex_state(regex,
                ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, ATHENA_DETAIL_HTML50_REGEX_INVALID_ID,
                term.first, (uint8_t)term.second, (uint8_t)term.kind, (uint8_t)term.flags);
            if (state < 0) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (fragment_count == ATHENA_DETAIL_HTML50_REGEX_LIMIT)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            fragments[fragment_count++] = athena_detail_html50_regex_new_fragment((uint16_t)state);
        }
        else if (term.kind == ATHENA_DETAIL_HTML50_REGEX_REPEAT)
        {
            if (fragment_count == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            fragments[fragment_count - 1u] = athena_detail_html50_regex_repeat(regex,
                fragments[fragment_count - 1u], term.first, term.second);
            if (fragments[fragment_count - 1u].start == ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        else if (term.kind == ATHENA_DETAIL_HTML50_REGEX_CAT ||
            term.kind == ATHENA_DETAIL_HTML50_REGEX_ALT)
        {
            if (fragment_count < 2u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            const athena_detail_html50_regex_fragment_t right = fragments[--fragment_count];
            const athena_detail_html50_regex_fragment_t left = fragments[--fragment_count];
            fragments[fragment_count++] = term.kind == ATHENA_DETAIL_HTML50_REGEX_CAT ?
                athena_detail_html50_regex_concat(regex, left, right) :
                athena_detail_html50_regex_alternate(regex, left, right);
            if (fragments[fragment_count - 1u].start == ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        else
        {
            if (fragment_count == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            fragments[fragment_count - 1u] = athena_detail_html50_regex_repeat_kind(regex,
                fragments[fragment_count - 1u], term.kind);
            if (fragments[fragment_count - 1u].start == ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
    }
    if (fragment_count != 1u || fragments[0].start >= ATHENA_DETAIL_HTML50_REGEX_LIMIT)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    const int16_t match = athena_detail_html50_regex_state(regex,
        ATHENA_DETAIL_HTML50_REGEX_INVALID_ID, ATHENA_DETAIL_HTML50_REGEX_INVALID_ID,
        0u, 0u, ATHENA_DETAIL_HTML50_REGEX_MATCH, 0u);
    if (match < 0) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    athena_detail_html50_regex_patch(regex, fragments[0], (uint16_t)match);
    regex->start = fragments[0].start;
    regex->match = (uint16_t)match;
    return ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_html50_regex_accept_filtered(athena_detail_html50_regex_t* regex,
    athena_text_view_t text, uint8_t strip_newlines) ATHENA_NOEXCEPT
{
    uint64_t active = athena_detail_html50_regex_closure(regex, (uint64_t)1u << regex->start);
    uint32_t cursor = 0u;
    while (cursor < text.size)
    {
        if (strip_newlines != 0u && (text.data[cursor] == '\r' || text.data[cursor] == '\n'))
        {
            ++cursor;
            continue;
        }
        uint32_t codepoint = 0u;
        if (!athena_detail_html50_regex_cp(text, &cursor, &codepoint)) return 0u;
        uint64_t following = 0u;
        for (uint16_t index = 0u; index < regex->state_count; ++index)
            if ((active & ((uint64_t)1u << index)) != 0u &&
                regex->states[index].kind == ATHENA_DETAIL_HTML50_REGEX_CLASS)
            {
                const athena_detail_html50_regex_state_t& state = regex->states[index];
                uint8_t found = 0u;
                for (uint8_t range = 0u; range < state.range_count; ++range)
                {
                    const athena_detail_html50_regex_range_t& item = regex->ranges[
                        state.first_range + range];
                    if (codepoint >= item.first && codepoint <= item.last)
                    {
                        found = 1u;
                        break;
                    }
                }
                if (found != state.negate && state.next != ATHENA_DETAIL_HTML50_REGEX_INVALID_ID)
                    following |= (uint64_t)1u << state.next;
            }
        active = athena_detail_html50_regex_closure(regex, following);
    }
    return (active & ((uint64_t)1u << regex->match)) != 0u;
}

static athena_status_t athena_detail_html50_regex_evaluate(athena_text_view_t pattern,
    athena_text_view_t text, uint8_t strip_newlines, uint8_t* matches) ATHENA_NOEXCEPT
{
    athena_detail_html50_regex_t regex;
    memset(&regex, 0, sizeof(regex));
    const athena_status_t status = athena_detail_html50_regex_compile(&regex, pattern);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    *matches = athena_detail_html50_regex_accept_filtered(&regex, text, strip_newlines);
    return ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_html50_empty_text(const athena_semantic_image_t* image,
    uint16_t node_index, uint8_t type) ATHENA_NOEXCEPT;

static athena_status_t athena_detail_html50_pattern_mismatch(
    const athena_semantic_image_t* image, uint16_t node_index, uint8_t type,
    uint16_t* validity) ATHENA_NOEXCEPT
{
    const uint16_t pattern_id = athena_detail_html20_attr(image, node_index, "pattern");
    if (pattern_id == ATHENA_INVALID_ID16) return ATHENA_STATUS_SUCCESS;
    athena_text_view_t pattern;
    if (!athena_semantic_string(image, pattern_id, &pattern)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    const athena_text_view_t raw = athena_detail_html20_value(image, node_index, "value", "");
    if (type == ATHENA_DETAIL_HTML50_EMAIL &&
        athena_detail_html20_has(image, node_index, "multiple"))
    {
        uint32_t begin = 0u;
        for (uint32_t index = 0u; index <= raw.size; ++index)
        {
            if (index != raw.size && raw.data[index] != ',') continue;
            const athena_text_view_t token = athena_detail_html50_trim(
                athena_text_view_make(raw.data + begin, index - begin));
            uint8_t matches = 0u;
            const athena_status_t status = athena_detail_html50_regex_evaluate(pattern,
                token, 1u, &matches);
            if (status == ATHENA_STATUS_UNSUPPORTED_FORMAT) continue;
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (matches == 0u)
            {
                *validity |= ATHENA_HTML50_FORM_VALIDITY_PATTERN_MISMATCH;
                return ATHENA_STATUS_SUCCESS;
            }
            begin = index + 1u;
        }
        return ATHENA_STATUS_SUCCESS;
    }
    if (athena_detail_html50_empty_text(image, node_index, type)) return ATHENA_STATUS_SUCCESS;
    const athena_text_view_t value = (type == ATHENA_DETAIL_HTML50_URL ||
        type == ATHENA_DETAIL_HTML50_EMAIL) ? athena_detail_html50_trim(raw) : raw;
    uint8_t matches = 0u;
    const athena_status_t status = athena_detail_html50_regex_evaluate(pattern, value, 1u, &matches);
    if (status == ATHENA_STATUS_UNSUPPORTED_FORMAT) return ATHENA_STATUS_SUCCESS;
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (matches == 0u) *validity |= ATHENA_HTML50_FORM_VALIDITY_PATTERN_MISMATCH;
    return ATHENA_STATUS_SUCCESS;
}

static athena_html50_control_kind_t athena_detail_html50_associated(
    const athena_semantic_image_t* image, uint16_t node_index,
    const athena_dom_node_t& node) ATHENA_NOEXCEPT
{
    if (athena_detail_html20_is(image, node, "input"))
        return (athena_html50_control_kind_t)athena_detail_html50_type(image, node_index);
    if (athena_detail_html20_is(image, node, "select"))
        return (athena_html50_control_kind_t)(athena_detail_html20_has(image, node_index, "multiple") ?
            ATHENA_HTML50_CONTROL_SELECT_MULTIPLE : ATHENA_HTML50_CONTROL_SELECT_ONE);
    if (athena_detail_html20_is(image, node, "textarea")) return ATHENA_HTML50_CONTROL_TEXTAREA;
    if (athena_detail_html20_is(image, node, "button")) return ATHENA_HTML50_CONTROL_BUTTON_ELEMENT;
    if (athena_detail_html20_is(image, node, "keygen")) return ATHENA_HTML50_CONTROL_KEYGEN;
    if (athena_detail_html20_is(image, node, "output")) return ATHENA_HTML50_CONTROL_OUTPUT;
    if (athena_detail_html20_is(image, node, "object")) return ATHENA_HTML50_CONTROL_OBJECT;
    if (athena_detail_html20_is(image, node, "fieldset")) return ATHENA_HTML50_CONTROL_FIELDSET;
    return (athena_html50_control_kind_t)0u;
}

static uint8_t athena_detail_html50_empty_text(const athena_semantic_image_t* image,
    uint16_t node_index, uint8_t type) ATHENA_NOEXCEPT
{
    if (type == ATHENA_DETAIL_HTML50_FILE) return 1u;
    if (type == ATHENA_DETAIL_HTML50_RANGE || type == ATHENA_DETAIL_HTML50_COLOR) return 0u;
    const athena_text_view_t text = athena_detail_html20_value(image, node_index, "value", "");
    if (type == ATHENA_DETAIL_HTML50_NUMBER) return text.size == 0u || !athena_detail_html50_number(text);
    if (type == ATHENA_DETAIL_HTML50_DATE) return text.size == 0u || !athena_detail_html50_date(text);
    if (type == ATHENA_DETAIL_HTML50_MONTH) return text.size == 0u || !athena_detail_html50_month(text);
    if (type == ATHENA_DETAIL_HTML50_WEEK) return text.size == 0u || !athena_detail_html50_week(text);
    if (type == ATHENA_DETAIL_HTML50_TIME) return text.size == 0u || !athena_detail_html50_time(text);
    if (type == ATHENA_DETAIL_HTML50_DATETIME || type == ATHENA_DETAIL_HTML50_DATETIME_LOCAL)
    {
        char normalized[64];
        uint32_t size = 0u;
        const athena_status_t status = type == ATHENA_DETAIL_HTML50_DATETIME ?
            athena_detail_html50_global(text, normalized, sizeof(normalized), &size) :
            athena_detail_html50_local(text, normalized, sizeof(normalized), &size);
        return status != ATHENA_STATUS_SUCCESS || size == 0u;
    }
    const uint8_t trim = (uint8_t)(type == ATHENA_DETAIL_HTML50_URL || type == ATHENA_DETAIL_HTML50_EMAIL);
    for (uint32_t index = 0u; index < text.size; ++index)
        if (text.data[index] != '\r' && text.data[index] != '\n' &&
            (trim == 0u || !athena_detail_html50_space(text.data[index]))) return 0u;
    return 1u;
}

static uint8_t athena_detail_html50_email(athena_text_view_t text) ATHENA_NOEXCEPT
{
    uint32_t at = text.size;
    for (uint32_t index = 0u; index < text.size; ++index)
        if (text.data[index] == '@')
        {
            if (at != text.size) return 0u;
            at = index;
        }
    if (at == 0u || at == text.size || at + 1u == text.size) return 0u;
    static const char special[] = ".!#$%&'*+/=?^_`{|}~-";
    for (uint32_t index = 0u; index < at; ++index)
    {
        const char value = text.data[index];
        const uint8_t alpha = (uint8_t)((value >= 'a' && value <= 'z') ||
            (value >= 'A' && value <= 'Z'));
        if (!alpha && !athena_detail_html50_digit(value) && strchr(special, value) == 0)
            return 0u;
    }
    uint32_t label = at + 1u;
    for (uint32_t index = label; index <= text.size; ++index)
    {
        if (index != text.size && text.data[index] != '.') continue;
        const uint32_t size = index - label;
        if (size == 0u || size > 63u) return 0u;
        for (uint32_t part = 0u; part < size; ++part)
        {
            const char value = text.data[label + part];
            const uint8_t alpha = (uint8_t)((value >= 'a' && value <= 'z') ||
                (value >= 'A' && value <= 'Z'));
            if (part == 0u || part + 1u == size)
            {
                if (!alpha && !athena_detail_html50_digit(value)) return 0u;
            }
            else if (!alpha && !athena_detail_html50_digit(value) && value != '-') return 0u;
        }
        label = index + 1u;
    }
    return 1u;
}

static uint8_t athena_detail_html50_url(athena_text_view_t text) ATHENA_NOEXCEPT
{
    if (text.size < 2u || !((text.data[0] >= 'a' && text.data[0] <= 'z') ||
        (text.data[0] >= 'A' && text.data[0] <= 'Z'))) return 0u;
    uint32_t cursor = 1u;
    while (cursor < text.size && ((text.data[cursor] >= 'a' && text.data[cursor] <= 'z') ||
        (text.data[cursor] >= 'A' && text.data[cursor] <= 'Z') ||
        athena_detail_html50_digit(text.data[cursor]) || text.data[cursor] == '+' ||
        text.data[cursor] == '-' || text.data[cursor] == '.')) ++cursor;
    if (cursor == text.size || text.data[cursor] != ':') return 0u;
    for (++cursor; cursor < text.size; ++cursor)
        if ((uint8_t)text.data[cursor] <= 0x20u || (uint8_t)text.data[cursor] == 0x7Fu)
            return 0u;
    return 1u;
}

static uint8_t athena_detail_html50_type_mismatch(const athena_semantic_image_t* image,
    uint16_t node_index, uint8_t type) ATHENA_NOEXCEPT
{
    const athena_text_view_t raw = athena_detail_html20_value(image, node_index, "value", "");
    if (type == ATHENA_DETAIL_HTML50_EMAIL)
    {
        if (athena_detail_html20_has(image, node_index, "multiple"))
        {
            uint32_t begin = 0u;
            for (uint32_t index = 0u; index <= raw.size; ++index)
            {
                if (index != raw.size && raw.data[index] != ',') continue;
                const athena_text_view_t token = athena_detail_html50_trim(
                    athena_text_view_make(raw.data + begin, index - begin));
                if (token.size == 0u || !athena_detail_html50_email(token)) return 1u;
                begin = index + 1u;
            }
            return 0u;
        }
        const athena_text_view_t value = athena_detail_html50_trim(raw);
        return value.size != 0u && !athena_detail_html50_email(value);
    }
    if (type == ATHENA_DETAIL_HTML50_URL)
    {
        const athena_text_view_t value = athena_detail_html50_trim(raw);
        return value.size != 0u && !athena_detail_html50_url(value);
    }
    return 0u;
}

static athena_status_t athena_detail_html50_decimal_attribute(
    const athena_semantic_image_t* image, uint16_t node_index, const char* name,
    athena_detail_html50_decimal_t* value, uint8_t* present) ATHENA_NOEXCEPT
{
    *present = 0u;
    const uint16_t id = athena_detail_html20_attr(image, node_index, name);
    if (id == ATHENA_INVALID_ID16) return ATHENA_STATUS_SUCCESS;
    athena_text_view_t text;
    if (!athena_semantic_string(image, id, &text)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    if (!athena_detail_html50_number(text)) return ATHENA_STATUS_SUCCESS;
    if (!athena_detail_html50_scaled(text, value)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    *present = 1u;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_number_validity(
    const athena_semantic_image_t* image, uint16_t node_index, uint16_t* validity)
    ATHENA_NOEXCEPT
{
    const athena_text_view_t raw = athena_detail_html20_value(image, node_index, "value", "");
    if (raw.size == 0u || !athena_detail_html50_number(raw)) return ATHENA_STATUS_SUCCESS;
    athena_detail_html50_decimal_t value = {0, 0u};
    athena_detail_html50_decimal_t minimum = {0, 0u};
    athena_detail_html50_decimal_t maximum = {0, 0u};
    athena_detail_html50_decimal_t step = {1, 0u};
    if (!athena_detail_html50_scaled(raw, &value)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    uint8_t has_minimum = 0u;
    uint8_t has_maximum = 0u;
    uint8_t has_step = 0u;
    athena_status_t status = athena_detail_html50_decimal_attribute(image, node_index,
        "min", &minimum, &has_minimum);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_decimal_attribute(image, node_index, "max", &maximum, &has_maximum);
    if (status == ATHENA_STATUS_SUCCESS)
        status = athena_detail_html50_decimal_attribute(image, node_index, "step", &step, &has_step);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (has_step != 0u && step.value <= 0)
    {
        step.value = 1;
        step.scale = 0u;
    }
    uint8_t scale = value.scale;
    if (has_minimum != 0u && minimum.scale > scale) scale = minimum.scale;
    if (has_maximum != 0u && maximum.scale > scale) scale = maximum.scale;
    if (has_step != 0u && step.scale > scale) scale = step.scale;
    const int64_t current = athena_detail_html50_rescale(value, scale);
    if (has_minimum != 0u)
    {
        const int64_t minimum_value = athena_detail_html50_rescale(minimum, scale);
        if (current < minimum_value) *validity |= ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW;
    }
    if (has_maximum != 0u)
    {
        const int64_t maximum_value = athena_detail_html50_rescale(maximum, scale);
        if (current > maximum_value) *validity |= ATHENA_HTML50_FORM_VALIDITY_RANGE_OVERFLOW;
    }
    const athena_text_view_t step_text = athena_detail_html20_value(image, node_index, "step", "");
    if (has_step != 0u && !athena_detail_html20_fold_equal(step_text, "any"))
    {
        const int64_t increment = athena_detail_html50_rescale(step, scale);
        const int64_t base = has_minimum != 0u ? athena_detail_html50_rescale(minimum, scale) : current;
        if (increment > 0 && (current - base) % increment != 0)
            *validity |= ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH;
    }
    return ATHENA_STATUS_SUCCESS;
}

static int64_t athena_detail_html50_days(uint32_t year, uint8_t month, uint8_t day)
    ATHENA_NOEXCEPT
{
    static const uint16_t offsets[] = {0u, 31u, 59u, 90u, 120u, 151u, 181u, 212u, 243u, 273u, 304u, 334u};
    const int64_t previous = (int64_t)year - 1;
    int64_t result = previous * 365 + previous / 4 - previous / 100 + previous / 400;
    result += offsets[month - 1u] + day - 1;
    if (month > 2u && athena_detail_html50_leap((uint16_t)(year % 400u))) ++result;
    return result;
}

static uint8_t athena_detail_html50_small_year(athena_text_view_t text,
    uint32_t size, uint32_t* year) ATHENA_NOEXCEPT
{
    if (size > 9u) return 0u;
    *year = 0u;
    for (uint32_t index = 0u; index < size; ++index) *year = *year * 10u + text.data[index] - '0';
    return 1u;
}

static athena_status_t athena_detail_html50_date_scalar(athena_text_view_t text,
    int64_t* result) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    uint16_t year_mod = 0u;
    uint32_t year_size = 0u;
    uint32_t year = 0u;
    uint8_t month = 0u;
    uint8_t day = 0u;
    if (!athena_detail_html50_date_part(text, &cursor, &year_mod, &year_size, &month, &day) ||
        cursor != text.size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    if (!athena_detail_html50_small_year(text, year_size, &year)) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    *result = athena_detail_html50_days(year, month, day);
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_time_scalar(athena_text_view_t text,
    int64_t* result) ATHENA_NOEXCEPT
{
    uint32_t cursor = 0u;
    athena_detail_html50_clock_t clock;
    if (!athena_detail_html50_time_part(text, &cursor, &clock) || cursor != text.size)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    *result = (int64_t)clock.hour * 3600000 + (int64_t)clock.minute * 60000 +
        (int64_t)clock.second * 1000 + clock.millisecond;
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_html50_temporal_validity(
    const athena_semantic_image_t* image, uint16_t node_index, uint8_t type,
    uint16_t* validity) ATHENA_NOEXCEPT
{
    const athena_text_view_t raw = athena_detail_html20_value(image, node_index, "value", "");
    if (raw.size == 0u) return ATHENA_STATUS_SUCCESS;
    int64_t current = 0;
    athena_status_t status = type == ATHENA_DETAIL_HTML50_DATE ?
        athena_detail_html50_date_scalar(raw, &current) : athena_detail_html50_time_scalar(raw, &current);
    if (status == ATHENA_STATUS_UNSUPPORTED_FORMAT) return ATHENA_STATUS_SUCCESS;
    if (status != ATHENA_STATUS_SUCCESS) return status;
    const char* const names[] = {"min", "max"};
    for (uint8_t index = 0u; index < 2u; ++index)
    {
        const uint16_t id = athena_detail_html20_attr(image, node_index, names[index]);
        if (id == ATHENA_INVALID_ID16) continue;
        athena_text_view_t text;
        if (!athena_semantic_string(image, id, &text)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        int64_t boundary = 0;
        const athena_status_t boundary_status = type == ATHENA_DETAIL_HTML50_DATE ?
            athena_detail_html50_date_scalar(text, &boundary) :
            athena_detail_html50_time_scalar(text, &boundary);
        if (boundary_status == ATHENA_STATUS_UNSUPPORTED_FORMAT) continue;
        if (boundary_status != ATHENA_STATUS_SUCCESS) return boundary_status;
        if (index == 0u && current < boundary) *validity |= ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW;
        if (index != 0u && current > boundary) *validity |= ATHENA_HTML50_FORM_VALIDITY_RANGE_OVERFLOW;
    }
    const athena_text_view_t step_text = athena_detail_html20_value(image, node_index, "step", "");
    if (athena_detail_html20_fold_equal(step_text, "any")) return ATHENA_STATUS_SUCCESS;
    athena_detail_html50_decimal_t step = {0, 0u};
    uint8_t has_step = 0u;
    status = athena_detail_html50_decimal_attribute(image, node_index, "step", &step, &has_step);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    if (has_step == 0u || step.value <= 0)
    {
        step.value = type == ATHENA_DETAIL_HTML50_DATE ? 1 : 60;
        step.scale = 0u;
    }
    const uint16_t min_id = athena_detail_html20_attr(image, node_index, "min");
    int64_t base = current;
    if (min_id != ATHENA_INVALID_ID16)
    {
        athena_text_view_t text;
        if (!athena_semantic_string(image, min_id, &text)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        int64_t minimum = 0;
        const athena_status_t minimum_status = type == ATHENA_DETAIL_HTML50_DATE ?
            athena_detail_html50_date_scalar(text, &minimum) :
            athena_detail_html50_time_scalar(text, &minimum);
        if (minimum_status == ATHENA_STATUS_SUCCESS) base = minimum;
        else if (minimum_status != ATHENA_STATUS_UNSUPPORTED_FORMAT) return minimum_status;
    }
    const int64_t difference = current - base;
    if (type == ATHENA_DETAIL_HTML50_TIME && has_step != 0u && step.scale > 3u)
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    int64_t increment = athena_detail_html50_rescale(step, step.scale);
    if (type == ATHENA_DETAIL_HTML50_TIME)
        for (uint8_t index = step.scale; index < 3u; ++index) increment *= 10;
    if (increment > 0 && difference % increment != 0)
        *validity |= ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH;
    return ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_html50_option_empty(const athena_semantic_image_t* image,
    uint16_t option_index) ATHENA_NOEXCEPT
{
    const uint16_t value_id = athena_detail_html20_attr(image, option_index, "value");
    if (value_id != ATHENA_INVALID_ID16)
        return athena_detail_html20_value(image, option_index, "value", "").size == 0u;
    athena_dom_node_t option;
    if (!athena_dom_node(image, option_index, &option)) return 1u;
    for (uint16_t child = option.first_child; child != ATHENA_INVALID_ID16;)
    {
        athena_dom_node_t text;
        athena_text_view_t content;
        if (!athena_dom_node(image, child, &text)) return 1u;
        if ((text.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, text.text_id, &content)) return 1u;
        for (uint32_t index = 0u; index < content.size; ++index)
            if (!athena_detail_html50_space(content.data[index])) return 0u;
        child = text.next_sibling;
    }
    return 1u;
}

static uint8_t athena_detail_html50_select_missing(const athena_semantic_image_t* image,
    const athena_dom_node_t& select, uint16_t select_index) ATHENA_NOEXCEPT
{
    const uint8_t multiple = athena_detail_html20_has(image, select_index, "multiple");
    uint16_t first_option = ATHENA_INVALID_ID16;
    uint16_t selected_option = ATHENA_INVALID_ID16;
    uint16_t placeholder = ATHENA_INVALID_ID16;
    uint8_t selected = 0u;
    uint32_t display_size = 1u;
    const athena_text_view_t size = athena_detail_html20_value(image, select_index, "size", "");
    if (size.size != 0u)
    {
        uint32_t parsed = 0u;
        uint8_t valid_size = 1u;
        for (uint32_t index = 0u; index < size.size; ++index)
        {
            if (!athena_detail_html50_digit(size.data[index]))
            {
                valid_size = 0u;
                break;
            }
            if (parsed < 65535u) parsed = parsed * 10u + size.data[index] - '0';
        }
        if (valid_size != 0u && parsed > 1u) display_size = parsed;
    }
    for (uint16_t option = athena_detail_html20_next_option(image, select, select_index,
        ATHENA_INVALID_ID16); option != ATHENA_INVALID_ID16;
        option = athena_detail_html20_next_option(image, select, select_index, option))
    {
        if (first_option == ATHENA_INVALID_ID16)
        {
            athena_dom_node_t option_node;
            if (!athena_dom_node(image, option, &option_node)) return 1u;
            if (option_node.parent == select_index && multiple == 0u && display_size == 1u &&
                athena_detail_html50_option_empty(image, option)) placeholder = option;
        }
        if (athena_detail_html20_has(image, option, "selected")) selected = 1u;
        if (athena_detail_html20_option_disabled(image, option, select_index)) continue;
        if (first_option == ATHENA_INVALID_ID16) first_option = option;
        if (athena_detail_html20_has(image, option, "selected")) selected_option = option;
    }
    if (multiple != 0u) return selected == 0u;
    if (selected_option == ATHENA_INVALID_ID16) selected_option = first_option;
    return selected_option == ATHENA_INVALID_ID16 || selected_option == placeholder;
}

static uint8_t athena_detail_html50_radio_missing(const athena_semantic_image_t* image,
    const athena_dom_node_t& radio, uint16_t radio_index) ATHENA_NOEXCEPT
{
    const athena_text_view_t name = athena_detail_html20_value(image, radio_index, "name", "");
    const uint16_t owner = athena_detail_html50_owner(image, radio_index);
    uint8_t required = 0u;
    uint8_t checked = 0u;
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, index, &node)) return 1u;
        if (node.document_id != radio.document_id ||
            !athena_detail_html20_is(image, node, "input") ||
            athena_detail_html50_type(image, index) != ATHENA_DETAIL_HTML50_RADIO ||
            athena_detail_html50_owner(image, index) != owner ||
            !athena_text_view_equal(name, athena_detail_html20_value(image, index, "name", "")))
            continue;
        if (athena_detail_html20_has(image, index, "required")) required = 1u;
        if (athena_detail_html20_has(image, index, "checked")) checked = 1u;
    }
    return required != 0u && checked == 0u;
}

static uint8_t athena_detail_html50_textarea_empty(const athena_semantic_image_t* image,
    const athena_dom_node_t& textarea) ATHENA_NOEXCEPT
{
    for (uint16_t child = textarea.first_child; child != ATHENA_INVALID_ID16;)
    {
        athena_dom_node_t text;
        athena_text_view_t content;
        if (!athena_dom_node(image, child, &text)) return 1u;
        if ((text.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, text.text_id, &content)) return 1u;
        if (content.size != 0u) return 0u;
        child = text.next_sibling;
    }
    return 1u;
}

athena_status_t athena_html50_form_control_state(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t control_index,
    athena_html50_form_validity_t* state) ATHENA_NOEXCEPT
{
    if (state != 0) memset(state, 0, sizeof(*state));
    if (!athena_detail_semantic_valid(image) || state == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    const athena_status_t config_status = athena_config_validate(config);
    if (config_status != ATHENA_STATUS_SUCCESS) return config_status;
    if ((config->enabled_features[ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] &
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 % ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    if (image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_5_0)
        return ATHENA_STATUS_PROFILE_MISMATCH;
    athena_dom_node_t node;
    if (control_index >= image->nodes.count || !athena_dom_node(image, control_index, &node))
        return ATHENA_STATUS_INVALID_ARGUMENT;
    const athena_html50_control_kind_t kind = athena_detail_html50_associated(image, control_index, node);
    if (kind == 0u) return ATHENA_STATUS_INVALID_ARGUMENT;
    state->control_kind = (uint8_t)kind;
    state->form_node = athena_detail_html50_owner(image, control_index);
    if (athena_detail_html20_has(image, control_index, "required")) state->flags |= ATHENA_HTML50_FORM_CONTROL_REQUIRED;
    if (athena_detail_html20_has(image, control_index, "checked")) state->flags |= ATHENA_HTML50_FORM_CONTROL_CHECKED;
    if (athena_detail_html20_has(image, control_index, "multiple")) state->flags |= ATHENA_HTML50_FORM_CONTROL_MULTIPLE;
    const uint8_t input = athena_detail_html20_is(image, node, "input");
    const uint8_t textarea = athena_detail_html20_is(image, node, "textarea");
    const uint8_t readonly = (uint8_t)((input != 0u || textarea != 0u) &&
        athena_detail_html20_has(image, control_index, "readonly"));
    if (readonly != 0u) state->flags |= ATHENA_HTML50_FORM_CONTROL_READONLY;
    const uint8_t disabled = athena_detail_html50_disabled(image, control_index);
    if (disabled != 0u) state->flags |= ATHENA_HTML50_FORM_CONTROL_DISABLED;
    const uint8_t datalist = athena_detail_html50_in_datalist(image, control_index);
    uint8_t barred = (uint8_t)(disabled || readonly || datalist);
    uint8_t datalist_state = 0u;
    if (input != 0u)
    {
        const uint8_t type = athena_detail_html50_type(image, control_index);
        datalist_state = (uint8_t)(datalist != 0u && disabled == 0u && readonly == 0u &&
            type != ATHENA_DETAIL_HTML50_HIDDEN && type != ATHENA_DETAIL_HTML50_RESET &&
            type != ATHENA_DETAIL_HTML50_IMAGE && type != ATHENA_DETAIL_HTML50_BUTTON);
        if (type == ATHENA_DETAIL_HTML50_HIDDEN || type == ATHENA_DETAIL_HTML50_RESET ||
            type == ATHENA_DETAIL_HTML50_IMAGE || type == ATHENA_DETAIL_HTML50_BUTTON) barred = 1u;
    }
    if (kind == ATHENA_HTML50_CONTROL_OUTPUT || kind == ATHENA_HTML50_CONTROL_OBJECT ||
        kind == ATHENA_HTML50_CONTROL_FIELDSET) barred = 1u;
    if (kind == ATHENA_HTML50_CONTROL_BUTTON_ELEMENT)
    {
        const uint8_t type = athena_detail_html50_type(image, control_index);
        if (type != ATHENA_DETAIL_HTML50_SUBMIT) barred = 1u;
    }
    if (barred != 0u)
    {
        state->flags |= ATHENA_HTML50_FORM_CONTROL_BARRED;
        if (datalist_state == 0u) return ATHENA_STATUS_SUCCESS;
    }
    if (barred == 0u) state->flags |= ATHENA_HTML50_FORM_CONTROL_CANDIDATE;
    const uint8_t type = input != 0u ? athena_detail_html50_type(image, control_index) : 0u;
    if (input != 0u && (type == ATHENA_DETAIL_HTML50_DATETIME || type == ATHENA_DETAIL_HTML50_MONTH ||
        type == ATHENA_DETAIL_HTML50_WEEK || type == ATHENA_DETAIL_HTML50_DATETIME_LOCAL) &&
        (athena_detail_html20_has(image, control_index, "min") ||
            athena_detail_html20_has(image, control_index, "max") ||
            athena_detail_html20_has(image, control_index, "step"))) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    if (input != 0u && (type == ATHENA_DETAIL_HTML50_TEXT || type == ATHENA_DETAIL_HTML50_SEARCH ||
        type == ATHENA_DETAIL_HTML50_TEL || type == ATHENA_DETAIL_HTML50_URL ||
        type == ATHENA_DETAIL_HTML50_EMAIL || type == ATHENA_DETAIL_HTML50_PASSWORD))
    {
        const athena_status_t status = athena_detail_html50_pattern_mismatch(image,
            control_index, type, &state->validity);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if ((state->flags & ATHENA_HTML50_FORM_CONTROL_REQUIRED) != 0u ||
        (input != 0u && type == ATHENA_DETAIL_HTML50_RADIO))
    {
        uint8_t missing = 0u;
        if (input != 0u && type == ATHENA_DETAIL_HTML50_CHECKBOX)
            missing = (uint8_t)((state->flags & ATHENA_HTML50_FORM_CONTROL_CHECKED) == 0u);
        else if (input != 0u && type == ATHENA_DETAIL_HTML50_RADIO)
            missing = athena_detail_html50_radio_missing(image, node, control_index);
        else if (kind == ATHENA_HTML50_CONTROL_SELECT_ONE || kind == ATHENA_HTML50_CONTROL_SELECT_MULTIPLE)
            missing = athena_detail_html50_select_missing(image, node, control_index);
        else if (kind == ATHENA_HTML50_CONTROL_TEXTAREA)
            missing = athena_detail_html50_textarea_empty(image, node);
        else if (input != 0u && type != ATHENA_DETAIL_HTML50_HIDDEN &&
            type != ATHENA_DETAIL_HTML50_RANGE && type != ATHENA_DETAIL_HTML50_COLOR &&
            type < ATHENA_DETAIL_HTML50_SUBMIT)
            missing = athena_detail_html50_empty_text(image, control_index, type);
        if (missing != 0u) state->validity |= ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING;
    }
    if (input != 0u && (type == ATHENA_DETAIL_HTML50_EMAIL || type == ATHENA_DETAIL_HTML50_URL) &&
        athena_detail_html50_type_mismatch(image, control_index, type))
        state->validity |= ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH;
    if (input != 0u && type == ATHENA_DETAIL_HTML50_NUMBER)
    {
        const athena_status_t status = athena_detail_html50_number_validity(image, control_index,
            &state->validity);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (input != 0u && (type == ATHENA_DETAIL_HTML50_DATE || type == ATHENA_DETAIL_HTML50_TIME))
    {
        const athena_status_t status = athena_detail_html50_temporal_validity(image,
            control_index, type, &state->validity);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_html50_form_validate(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_index, uint16_t* invalid_nodes,
    uint16_t capacity, uint16_t* invalid_count, uint8_t* valid) ATHENA_NOEXCEPT
{
    if (invalid_count != 0) *invalid_count = 0u;
    if (valid != 0) *valid = 0u;
    if (!athena_detail_semantic_valid(image) || invalid_count == 0 || valid == 0 ||
        (invalid_nodes == 0 && capacity != 0u)) return ATHENA_STATUS_INVALID_ARGUMENT;
    const athena_status_t config_status = athena_config_validate(config);
    if (config_status != ATHENA_STATUS_SUCCESS) return config_status;
    if ((config->enabled_features[ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] &
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 % ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    if (image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_5_0)
        return ATHENA_STATUS_PROFILE_MISMATCH;
    athena_dom_node_t form;
    if (form_index >= image->nodes.count || !athena_dom_node(image, form_index, &form) ||
        !athena_detail_html20_is(image, form, "form")) return ATHENA_STATUS_INVALID_ARGUMENT;
    uint16_t count = 0u;
    uint8_t overflow = 0u;
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, index, &node) || node.document_id != form.document_id)
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT ||
            athena_detail_html50_associated(image, index, node) == 0u ||
            athena_detail_html50_owner(image, index) != form_index) continue;
        athena_html50_form_validity_t state;
        const athena_status_t status = athena_html50_form_control_state(image, config, index, &state);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        if (state.form_node != form_index || (state.flags & ATHENA_HTML50_FORM_CONTROL_CANDIDATE) == 0u ||
            state.validity == 0u) continue;
        if (invalid_nodes != 0)
        {
            if (count < capacity) invalid_nodes[count] = index;
            else overflow = 1u;
        }
        if (count != 65535u) ++count;
        else return ATHENA_STATUS_OUT_OF_MEMORY;
    }
    *invalid_count = count;
    *valid = (uint8_t)(count == 0u);
    return (athena_status_t)(overflow != 0u ? ATHENA_STATUS_OUT_OF_MEMORY : ATHENA_STATUS_SUCCESS);
}

static athena_status_t athena_detail_html50_select(const athena_semantic_image_t* image,
    const athena_dom_node_t& select, uint16_t select_index, athena_text_view_t name,
    char* output, uint32_t capacity, uint32_t* used, uint16_t* fields, uint8_t* first)
    ATHENA_NOEXCEPT
{
    const uint8_t multiple = athena_detail_html20_has(image, select_index, "multiple");
    uint16_t first_option = ATHENA_INVALID_ID16;
    uint16_t selected_option = ATHENA_INVALID_ID16;
    for (uint16_t option = athena_detail_html20_next_option(image, select, select_index,
        ATHENA_INVALID_ID16); option != ATHENA_INVALID_ID16;
        option = athena_detail_html20_next_option(image, select, select_index, option))
    {
        if (athena_detail_html20_option_disabled(image, option, select_index)) continue;
        if (first_option == ATHENA_INVALID_ID16) first_option = option;
        if (athena_detail_html20_has(image, option, "selected")) selected_option = option;
    }
    if (selected_option == ATHENA_INVALID_ID16) selected_option = first_option;
    for (uint16_t option = athena_detail_html20_next_option(image, select, select_index,
        ATHENA_INVALID_ID16); option != ATHENA_INVALID_ID16;
        option = athena_detail_html20_next_option(image, select, select_index, option))
    {
        const uint8_t selected = athena_detail_html20_has(image, option, "selected");
        if (athena_detail_html20_option_disabled(image, option, select_index) ||
            (multiple == 0u && option != selected_option) ||
            (multiple != 0u && selected == 0u)) continue;
        const athena_status_t status = athena_detail_html50_option(image, option, name,
            output, capacity, used, fields, first);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    return ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_html50_form_encode(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_index,
    athena_html50_form_method_t method, char* output, uint32_t output_size,
    athena_html50_form_request_t* request) ATHENA_NOEXCEPT
{
    if (request != 0) memset(request, 0, sizeof(*request));
    if (!athena_detail_semantic_valid(image) || request == 0 ||
        (method != ATHENA_HTML20_FORM_METHOD_GET &&
            method != ATHENA_HTML20_FORM_METHOD_POST) ||
        (output == 0 && output_size != 0u)) return ATHENA_STATUS_INVALID_ARGUMENT;
    const athena_status_t config_status = athena_config_validate(config);
    if (config_status != ATHENA_STATUS_SUCCESS) return config_status;
    if ((config->enabled_features[ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] &
        (uint16_t)((uint16_t)1u <<
            (ATHENA_FEATURE_HTML_5_0 % ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    if (image->package->header.html_profile != ATHENA_HTML_PROFILE_HTML_5_0)
        return ATHENA_STATUS_PROFILE_MISMATCH;
    athena_dom_node_t form;
    if (form_index >= image->nodes.count || !athena_dom_node(image, form_index, &form) ||
        !athena_detail_html20_is(image, form, "form") || form.subtree_end > image->nodes.count)
        return ATHENA_STATUS_INVALID_ARGUMENT;
    const athena_text_view_t charset = athena_detail_html20_value(image, form_index,
        "accept-charset", "");
    if (charset.size != 0u && !athena_detail_html20_fold_equal(charset, "utf-8") &&
        !athena_detail_html20_fold_equal(charset, "utf8")) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    athena_text_view_t action;
    athena_status_t status = athena_detail_html50_action(image, form, form_index, &action);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    uint32_t used = 0u;
    status = athena_detail_html20_bytes(output, output_size, &used, action);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    const uint32_t action_size = used;
    if (method == ATHENA_HTML20_FORM_METHOD_GET)
    {
        status = athena_detail_html20_byte(output, output_size, &used, (uint8_t)'?');
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    uint16_t fields = 0u;
    uint8_t first = 1u;
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, index, &node) || node.document_id != form.document_id)
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT) continue;
        const uint8_t input = athena_detail_html20_is(image, node, "input");
        const uint8_t select = athena_detail_html20_is(image, node, "select");
        const uint8_t textarea = athena_detail_html20_is(image, node, "textarea");
        const uint8_t keygen = athena_detail_html20_is(image, node, "keygen");
        if (input == 0u && select == 0u && textarea == 0u && keygen == 0u) continue;
        if (athena_detail_html50_owner(image, index) != form_index ||
            athena_detail_html50_in_datalist(image, index) ||
            athena_detail_html50_disabled(image, index)) continue;
        const athena_text_view_t name = athena_detail_html20_value(image, index, "name", "");
        if (name.size == 0u) continue;
        if (keygen != 0u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        if (input != 0u)
        {
            const uint8_t type = athena_detail_html50_type(image, index);
            if (type >= ATHENA_DETAIL_HTML50_SUBMIT) continue;
            if ((type == ATHENA_DETAIL_HTML50_CHECKBOX || type == ATHENA_DETAIL_HTML50_RADIO) &&
                !athena_detail_html20_has(image, index, "checked")) continue;
            if (type == ATHENA_DETAIL_HTML50_HIDDEN &&
                athena_text_view_equal(name, athena_text_view_from_z("_charset_")))
                status = athena_detail_html50_literal_pair(image, name,
                    athena_text_view_from_z("UTF-8"), output, output_size,
                    &used, &fields, &first);
            else
                status = athena_detail_html50_pair(image, index, name, type, output,
                    output_size, &used, &fields, &first);
        }
        else if (select != 0u)
            status = athena_detail_html50_select(image, node, index, name, output,
                output_size, &used, &fields, &first);
        else
        {
            status = athena_detail_html50_literal_pair(image, name,
                athena_text_view_make(0, 0u), output, output_size, &used, &fields, &first);
            if (status == ATHENA_STATUS_SUCCESS)
                status = athena_detail_html50_text(image, node, output, output_size, &used, 0u);
        }
        if (status != ATHENA_STATUS_SUCCESS) return status;
        const athena_text_view_t dirname = athena_detail_html20_value(image, index,
            "dirname", "");
        if (dirname.size != 0u && (textarea != 0u ||
            (input != 0u && (athena_detail_html50_type(image, index) == ATHENA_DETAIL_HTML50_TEXT ||
                athena_detail_html50_type(image, index) == ATHENA_DETAIL_HTML50_SEARCH))))
        {
            status = athena_detail_html50_literal_pair(image, dirname,
                athena_detail_html50_direction(image, index), output, output_size,
                &used, &fields, &first);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
    }
    if (method == ATHENA_HTML20_FORM_METHOD_GET)
    {
        request->target = athena_text_view_make(output, used);
        request->body = athena_text_view_make(0, 0u);
    }
    else
    {
        request->target = athena_text_view_make(output, action_size);
        request->body = athena_text_view_make(output + action_size, used - action_size);
    }
    request->content_type = athena_text_view_from_z("application/x-www-form-urlencoded");
    request->method = method;
    request->field_count = fields;
    return ATHENA_STATUS_SUCCESS;
}
#else
athena_status_t athena_html50_form_encode(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_index,
    athena_html50_form_method_t method, char* output, uint32_t output_size,
    athena_html50_form_request_t* request) ATHENA_NOEXCEPT
{
    (void)image;
    (void)config;
    (void)form_index;
    (void)method;
    (void)output;
    (void)output_size;
    (void)request;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_html50_form_control_state(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t control_index,
    athena_html50_form_validity_t* state) ATHENA_NOEXCEPT
{
    (void)image;
    (void)config;
    (void)control_index;
    (void)state;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_html50_form_validate(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form_index, uint16_t* invalid_nodes,
    uint16_t capacity, uint16_t* invalid_count, uint8_t* valid) ATHENA_NOEXCEPT
{
    (void)image;
    (void)config;
    (void)form_index;
    (void)invalid_nodes;
    (void)capacity;
    (void)invalid_count;
    (void)valid;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
#endif

/* ======================== END SECTION 29 ================================== */
#endif
#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 30 — SEMANTIC CHUNK STREAMING IMPLEMENTATION                       */
/*                                                                            */
/* Fixed slots are leased to readers. Only unleased resident entries may be  */
/* evicted. CPU callbacks run exclusively through the explicit I/O pump.      */
/* ========================================================================== */

#if ATHENA_SEMANTIC_STREAM_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_CPU_STREAMING_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
#include <atomic>
namespace athena
{
    namespace detail
    {
        enum semantic_entry_state
        {
            semantic_entry_empty = 0,
            semantic_entry_pending = 1,
            semantic_entry_resident = 2,
            semantic_entry_cancelled = 3
        };

        struct semantic_resident_entry
        {
            std::atomic<uint16_t> chunk_id;
            std::atomic<uint16_t> state;
            std::atomic<uint16_t> leases;
            std::atomic<uint16_t> generation;
            std::atomic<uint32_t> age;
            std::atomic<uint32_t> offset;
            std::atomic<uint32_t> bytes;
            std::atomic<uintptr_t> data;
            athena_cpu_stream_request_t request;
        };

        struct semantic_stream_state
        {
            semantic_stream_state(const athena_semantic_stream_config_t& value,
                const athena_package_t* owner,
                const athena_package_section_view_t& chunk_view,
                const athena_package_section_t* section_records,
                uint32_t sidecar_size) :
                config(value), package(owner), directory(chunk_view),
                active_range(0), clock(0u), hits(0u), misses(0u), evictions(0u),
                file_size(sidecar_size)
            {
                memset(&cpu, 0, sizeof(cpu));
                memcpy(sections, section_records, sizeof(sections));
                for (uint16_t index = 0u; index < ATHENA_CPU_STREAM_MAX_REQUESTS;
                     ++index)
                {
                    entries[index].chunk_id.store(
                        (uint16_t)ATHENA_INVALID_ID16);
                    entries[index].state.store(athena::detail::semantic_entry_empty);
                    entries[index].leases.store(0u);
                    entries[index].generation.store(1u);
                    entries[index].age.store(0u);
                    entries[index].offset.store(0u);
                    entries[index].bytes.store(0u);
                    entries[index].data.store(0);
                    entries[index].request.index =
                        (uint16_t)ATHENA_INVALID_ID16;
                    entries[index].request.generation = 0u;
                }
            }

            athena_semantic_stream_config_t config;
            const athena_package_t* package;
            athena_package_section_view_t directory;
            athena_package_section_t sections[23];
            athena_cpu_stream_t cpu;
            semantic_resident_entry entries[ATHENA_CPU_STREAM_MAX_REQUESTS];
            athena_semantic_stream_range_t* active_range;
            std::atomic<uint32_t> clock;
            std::atomic<uint32_t> hits;
            std::atomic<uint32_t> misses;
            std::atomic<uint32_t> evictions;
            uint32_t file_size;
        };

        inline athena_cpu_stream_config_t athena_detail_semantic_cpu_config(
            const athena_semantic_stream_config_t& config) ATHENA_NOEXCEPT
        {
            athena_cpu_stream_config_t cpu;
            memset(&cpu, 0, sizeof(cpu));
            cpu.struct_size = (uint16_t)sizeof(cpu);
            cpu.struct_version = (uint16_t)ATHENA_CPU_STREAM_CONFIG_VERSION;
            cpu.slot_count = config.slot_count;
            cpu.max_requests = config.max_requests;
            cpu.slot_bytes = config.slot_bytes;
            cpu.scratch_bytes = config.scratch_bytes;
            cpu.runtime_flags = config.runtime_flags;
            return cpu;
        }

        inline uint8_t athena_detail_semantic_stream_valid(
            const athena_semantic_stream_t* stream)
        {
            return (stream != 0) && (stream->state != 0) &&
                (stream->struct_size == sizeof(athena_semantic_stream_t)) &&
                (stream->struct_version == ATHENA_SEMANTIC_STREAM_HANDLE_VERSION);
        }

        inline semantic_stream_state* athena_detail_semantic_stream_state(
            athena_semantic_stream_t* stream)
        {
            return (semantic_stream_state*)stream->state;
        }

        inline const semantic_stream_state* athena_detail_semantic_stream_state(
            const athena_semantic_stream_t* stream)
        {
            return (const semantic_stream_state*)stream->state;
        }

        inline uint16_t athena_detail_semantic_stride(uint16_t section_id)
        {
            switch (section_id)
            {
                case ATHENA_PACKAGE_SECTION_DOM:
                    return (uint16_t)sizeof(athena_dom_node_t);
                case ATHENA_PACKAGE_SECTION_CSS:
                    return (uint16_t)sizeof(athena_css_rule_t);
                case ATHENA_PACKAGE_SECTION_STRING_TABLE:
                    return (uint16_t)sizeof(athena_interned_string_t);
                case ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES:
                    return (uint16_t)sizeof(athena_dom_attribute_t);
                case ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS:
                    return (uint16_t)sizeof(athena_css_selector_part_t);
                case ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS:
                    return (uint16_t)sizeof(athena_css_declaration_t);
                case ATHENA_PACKAGE_SECTION_CSS_LOOKUP:
                    return (uint16_t)sizeof(athena_css_lookup_t);
                case ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP:
                    return (uint16_t)sizeof(athena_dom_id_lookup_t);
                case ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES:
                    return (uint16_t)sizeof(uint16_t);
                case ATHENA_PACKAGE_SECTION_STRINGS:
                    return 1u;
                default:
                    return 0u;
            }
        }

        inline void athena_detail_semantic_chunk_at(
            const semantic_stream_state* state, uint16_t index,
            athena_semantic_chunk_t* chunk)
        {
            memcpy(chunk, state->directory.data +
                (size_t)index * sizeof(*chunk), sizeof(*chunk));
        }

        inline void athena_detail_semantic_entry_reset(
            athena::detail::semantic_resident_entry& entry, uint16_t next_state)
        {
            entry.chunk_id.store((uint16_t)ATHENA_INVALID_ID16);
            entry.state.store(next_state);
            entry.leases.store(0u);
            entry.generation.store((uint16_t)(entry.generation.load() + 1u) != 0u ?
                (uint16_t)(entry.generation.load() + 1u) : 1u);
            entry.age.store(0u);
            entry.offset.store(0u);
            entry.bytes.store(0u);
            entry.data.store(0);
            entry.request.index = (uint16_t)ATHENA_INVALID_ID16;
            entry.request.generation = 0u;
        }
    }
}
#endif

athena_semantic_stream_config_t athena_semantic_stream_config_create(void)
    ATHENA_NOEXCEPT
{
    athena_semantic_stream_config_t config;
    memset(&config, 0, sizeof(config));
    config.struct_size = (uint16_t)sizeof(config);
    config.struct_version = (uint16_t)ATHENA_SEMANTIC_STREAM_CONFIG_VERSION;
    config.slot_count = 4u;
    config.max_requests = 4u;
    config.slot_bytes = 256u;
    config.scratch_bytes = 256u;
    config.runtime_flags = ATHENA_STREAM_RUNTIME_CPU;
    return config;
}

athena_status_t athena_semantic_stream_layout(
    const athena_semantic_stream_config_t* config,
    uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_STREAM_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_CPU_STREAMING_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((bytes == 0) || (alignment == 0) || (config == 0) ||
        (config->struct_size != sizeof(athena_semantic_stream_config_t)) ||
        (config->struct_version != ATHENA_SEMANTIC_STREAM_CONFIG_VERSION) ||
        (config->read_ahead >= config->slot_count) ||
        (config->reserved[0] != 0u) || (config->reserved[1] != 0u) ||
        (config->reserved[2] != 0u) || (config->reserved16 != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    const athena_cpu_stream_config_t cpu_config =
        athena::detail::athena_detail_semantic_cpu_config(*config);
    uint32_t cpu_bytes = 0u;
    uint16_t cpu_alignment = 0u;
    const athena_status_t status = athena_cpu_stream_layout(
        &cpu_config, &cpu_bytes, &cpu_alignment);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    const size_t state_bytes =
        (sizeof(athena::detail::semantic_stream_state) + 15u) & ~(size_t)15u;
    if (state_bytes > 0xFFFFFFFFu - cpu_bytes)
    {
        return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
    }
    *bytes = (uint32_t)(state_bytes + cpu_bytes);
    *alignment = cpu_alignment;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)config;
    (void)bytes;
    (void)alignment;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_semantic_stream_open(const athena_package_t* package,
    const athena_chunk_file_header_t* file_header, uint32_t file_size,
    void* memory, uint32_t memory_bytes,
    const athena_semantic_stream_config_t* config,
    athena_cpu_stream_read_callback_t read_callback, void* user_data,
    athena_semantic_stream_t* stream) ATHENA_NOEXCEPT
{
#if ATHENA_SEMANTIC_STREAM_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_CPU_STREAMING_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (stream == 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(stream, 0, sizeof(*stream));
    if ((package == 0) || (package->payload == 0) || (file_header == 0) ||
        (config == 0) || (file_header->magic[0] != (uint8_t)'A') ||
        (file_header->magic[1] != (uint8_t)'T') ||
        (file_header->magic[2] != (uint8_t)'C') ||
        (file_header->magic[3] != (uint8_t)'H') ||
        (file_header->format_version != ATHENA_CHUNK_FILE_VERSION) ||
        (file_header->reserved != 0u) || (file_size < 16u) ||
        (file_header->payload_size != file_size - 16u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    const athena_status_t header_status =
        athena_binary_header_validate(&package->header);
    if (header_status != ATHENA_STATUS_SUCCESS)
    {
        return header_status;
    }
    if ((package->header.required_features[
             ATHENA_FEATURE_SEMANTIC_STREAM / ATHENA_FEATURE_BITS_PER_WORD] &
         (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SEMANTIC_STREAM %
             ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    if ((package->payload_size != package->header.payload_size) ||
        (athena_package_directory_validate(&package->header, package->payload,
             package->payload_size) != ATHENA_STATUS_SUCCESS))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    athena_package_section_t directory_record;
    athena_package_section_view_t directory;
    if ((athena_package_section_find(&package->header, package->payload,
             ATHENA_PACKAGE_SECTION_CHUNK_DIRECTORY, &directory_record) == 0u) ||
        (athena_package_section_view(&package->header, package->payload,
             &directory_record, &directory) != ATHENA_STATUS_SUCCESS) ||
        (directory.stride != sizeof(athena_semantic_chunk_t)) ||
        (directory.version != ATHENA_PACKAGE_SECTION_VERSION) ||
        (directory.flags != 0u) ||
        (directory.count != file_header->chunk_count))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    athena_package_section_t sections[23];
    memset(sections, 0, sizeof(sections));
    for (uint16_t id = 1u; id <= 22u; ++id)
    {
        if ((id > ATHENA_PACKAGE_SECTION_STRINGS) &&
            (id < ATHENA_PACKAGE_SECTION_STRING_TABLE))
        {
            continue;
        }
        athena_package_section_t record;
        if (athena_package_section_find(&package->header, package->payload, id,
                &record) == 0u)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        const uint16_t allowed = (uint16_t)(ATHENA_PACKAGE_SECTION_EXTERNAL |
            ATHENA_PACKAGE_SECTION_CHUNKED);
        if ((record.id != id) ||
            ((record.stride != athena::detail::athena_detail_semantic_stride(id)) &&
             (id != ATHENA_PACKAGE_SECTION_STRINGS)) ||
            (record.version != ATHENA_PACKAGE_SECTION_VERSION) ||
            ((record.flags & ATHENA_PACKAGE_SECTION_EXTERNAL) == 0u) ||
            ((record.flags & (uint16_t)~allowed) != 0u) ||
            ((record.size != 0u) &&
             ((record.flags & ATHENA_PACKAGE_SECTION_CHUNKED) == 0u)) ||
            ((record.size == 0u) && (record.chunk_count != 0u)) ||
            (record.offset < 16u) || (record.offset > file_size) ||
            (record.size > file_size - record.offset))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        sections[id] = record;
    }
    uint32_t next_offsets[23];
    uint16_t next_records[23];
    uint16_t chunk_counts[23];
    memset(next_offsets, 0, sizeof(next_offsets));
    memset(next_records, 0, sizeof(next_records));
    memset(chunk_counts, 0, sizeof(chunk_counts));
    for (uint16_t id = 1u; id <= 22u; ++id)
    {
        if ((id > ATHENA_PACKAGE_SECTION_STRINGS) &&
            (id < ATHENA_PACKAGE_SECTION_STRING_TABLE)) continue;
        next_offsets[id] = sections[id].offset;
    }
    uint16_t previous_section = 0u;
    for (uint16_t index = 0u; index < directory.count; ++index)
    {
        athena_semantic_chunk_t chunk;
        memcpy(&chunk, directory.data + (size_t)index * sizeof(chunk),
            sizeof(chunk));
        const uint16_t id = chunk.section_id;
        if ((id == 0u) || (id > 22u) || (sections[id].id != id) ||
            ((id > ATHENA_PACKAGE_SECTION_STRINGS) &&
             (id < ATHENA_PACKAGE_SECTION_STRING_TABLE)) ||
            (id < previous_section) ||
            ((id == ATHENA_PACKAGE_SECTION_STRINGS) !=
             ((chunk.flags & ATHENA_SEMANTIC_CHUNK_BYTE_RANGE) != 0u)) ||
            ((chunk.flags & (uint16_t)(0xFFFFu & ~(uint32_t)ATHENA_SEMANTIC_CHUNK_BYTE_RANGE)) != 0u) ||
            (chunk.size == 0u) || (chunk.size > config->slot_bytes) ||
            (chunk.offset < 16u) || (chunk.offset > file_size) ||
            (chunk.size > file_size - chunk.offset) ||
            (chunk.offset < sections[id].offset) ||
            (chunk.size > sections[id].offset + sections[id].size - chunk.offset))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (id != previous_section)
        {
            next_offsets[id] = sections[id].offset;
            previous_section = id;
        }
        if (chunk.offset != next_offsets[id])
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if ((chunk.flags & ATHENA_SEMANTIC_CHUNK_BYTE_RANGE) != 0u)
        {
            if ((chunk.first_record != 0u) || (chunk.record_count != 0u))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else
        {
            if ((chunk.size % sections[id].stride != 0u) ||
                (chunk.first_record != next_records[id]) ||
                (chunk.record_count != chunk.size / sections[id].stride) ||
                (chunk.record_count == 0u) ||
                (chunk.first_record > sections[id].count) ||
                (chunk.record_count > sections[id].count - chunk.first_record))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            next_records[id] = (uint16_t)(chunk.first_record + chunk.record_count);
        }
        next_offsets[id] = chunk.offset + chunk.size;
        ++chunk_counts[id];
    }
    for (uint16_t id = 1u; id <= 22u; ++id)
    {
        if ((id > ATHENA_PACKAGE_SECTION_STRINGS) &&
            (id < ATHENA_PACKAGE_SECTION_STRING_TABLE))
        {
            continue;
        }
        if ((next_offsets[id] != sections[id].offset + sections[id].size) ||
            (chunk_counts[id] != sections[id].chunk_count))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
    }
    uint32_t layout_bytes = 0u;
    uint16_t alignment = 0u;
    athena_status_t status = athena_semantic_stream_layout(
        config, &layout_bytes, &alignment);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    if ((memory == 0) ||
        (((uintptr_t)memory & (uintptr_t)(alignment - 1u)) != 0u) ||
        (memory_bytes < layout_bytes))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    const athena_cpu_stream_config_t cpu_config =
        athena::detail::athena_detail_semantic_cpu_config(*config);
    uint32_t cpu_bytes = 0u;
    uint16_t cpu_alignment = 0u;
    status = athena_cpu_stream_layout(&cpu_config, &cpu_bytes, &cpu_alignment);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    uint8_t* bytes = (uint8_t*)memory;
    const size_t state_bytes =
        (sizeof(athena::detail::semantic_stream_state) + 15u) & ~(size_t)15u;
    athena::detail::semantic_stream_state* state =
        new (memory) athena::detail::semantic_stream_state(*config, package,
            directory, sections, file_size);
    status = athena_cpu_stream_init(&state->cpu, bytes + state_bytes, cpu_bytes,
        &cpu_config, read_callback, user_data);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        memset(stream, 0, sizeof(*stream));
        return status;
    }
    stream->state = state;
    stream->state_bytes = layout_bytes;
    stream->struct_size = (uint16_t)sizeof(*stream);
    stream->struct_version = (uint16_t)ATHENA_SEMANTIC_STREAM_HANDLE_VERSION;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)package;
    (void)file_header;
    (void)file_size;
    (void)memory;
    (void)memory_bytes;
    (void)config;
    (void)read_callback;
    (void)user_data;
    (void)stream;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

#if ATHENA_SEMANTIC_STREAM_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_CPU_STREAMING_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
namespace athena
{
    namespace detail
    {
        inline uint8_t athena_detail_semantic_find_record(
            const semantic_stream_state* state, uint16_t section_id,
            uint16_t record_index, uint16_t* chunk_id)
        {
            uint32_t left = 0u;
            uint32_t right = state->directory.count;
            while (left < right)
            {
                const uint32_t middle = left + (right - left) / 2u;
                athena_semantic_chunk_t chunk;
                athena_detail_semantic_chunk_at(state, (uint16_t)middle, &chunk);
                if ((chunk.section_id < section_id) ||
                    ((chunk.section_id == section_id) &&
                     (chunk.first_record <= record_index)))
                {
                    left = middle + 1u;
                }
                else
                {
                    right = middle;
                }
            }
            if (left == 0u)
            {
                return 0u;
            }
            athena_semantic_chunk_t chunk;
            athena_detail_semantic_chunk_at(state, (uint16_t)(left - 1u), &chunk);
            if ((chunk.section_id != section_id) ||
                ((chunk.flags & ATHENA_SEMANTIC_CHUNK_BYTE_RANGE) != 0u) ||
                (record_index < chunk.first_record) ||
                (record_index >= chunk.first_record + chunk.record_count))
            {
                return 0u;
            }
            *chunk_id = (uint16_t)(left - 1u);
            return 1u;
        }

        inline uint8_t athena_detail_semantic_find_offset(
            const semantic_stream_state* state, uint16_t section_id,
            uint32_t offset, uint16_t* chunk_id)
        {
            uint32_t left = 0u;
            uint32_t right = state->directory.count;
            while (left < right)
            {
                const uint32_t middle = left + (right - left) / 2u;
                athena_semantic_chunk_t chunk;
                athena_detail_semantic_chunk_at(state, (uint16_t)middle, &chunk);
                if ((chunk.section_id < section_id) ||
                    ((chunk.section_id == section_id) && (chunk.offset <= offset)))
                {
                    left = middle + 1u;
                }
                else
                {
                    right = middle;
                }
            }
            if (left == 0u)
            {
                return 0u;
            }
            athena_semantic_chunk_t chunk;
            athena_detail_semantic_chunk_at(state, (uint16_t)(left - 1u), &chunk);
            if ((chunk.section_id != section_id) || (offset < chunk.offset) ||
                (offset >= chunk.offset + chunk.size))
            {
                return 0u;
            }
            *chunk_id = (uint16_t)(left - 1u);
            return 1u;
        }

        inline void athena_detail_semantic_make_view(semantic_stream_state* state,
            uint16_t slot, uint16_t chunk_id, uint32_t offset, uint32_t bytes,
            uint16_t flags, athena_semantic_stream_view_t* view)
        {
            athena::detail::semantic_resident_entry& entry = state->entries[slot];
            athena_semantic_chunk_t chunk;
            athena_detail_semantic_chunk_at(state, chunk_id, &chunk);
            memset(view, 0, sizeof(*view));
            const uint32_t base = entry.offset.load();
            const uint8_t* data =
                reinterpret_cast<const uint8_t*>(entry.data.load());
            view->data = data != 0 ? data + (offset - base) : 0;
            view->offset = offset;
            view->bytes = bytes;
            view->section_id = chunk.section_id;
            view->first_record = chunk.first_record;
            view->record_count = chunk.record_count;
            view->slot = slot;
            view->generation = entry.generation.load();
            view->flags = flags;
        }

        inline athena_status_t athena_detail_semantic_request(
            semantic_stream_state* state, uint16_t chunk_id, uint32_t offset,
            uint32_t bytes, uint8_t priority, uint8_t hints, uint16_t flags,
            uint8_t acquire_lease, athena_semantic_stream_view_t* view)
        {
            athena_semantic_chunk_t chunk;
            athena_detail_semantic_chunk_at(state, chunk_id, &chunk);
            if ((bytes == 0u) || (offset < chunk.offset) ||
                (bytes > chunk.offset + chunk.size - offset))
            {
                return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
            }
            for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
            {
                athena::detail::semantic_resident_entry& entry = state->entries[slot];
                if ((entry.chunk_id.load() != chunk_id) ||
                    (entry.state.load() == athena::detail::semantic_entry_empty) ||
                    (entry.state.load() == athena::detail::semantic_entry_cancelled))
                {
                    continue;
                }
                const uint32_t base = entry.offset.load();
                const uint32_t entry_bytes = entry.bytes.load();
                if ((offset < base) || (bytes > base + entry_bytes - offset))
                {
                    continue;
                }
                if (entry.state.load() == athena::detail::semantic_entry_pending)
                {
                    if (view != 0)
                    {
                        athena_detail_semantic_make_view(state, slot, chunk_id,
                            offset, bytes, flags, view);
                    }
                    return (athena_status_t)ATHENA_STATUS_PENDING;
                }
                if (acquire_lease != 0u)
                {
                    if (entry.leases.load() == 65535u)
                    {
                        return (athena_status_t)ATHENA_STATUS_BUSY;
                    }
                    entry.leases.fetch_add(1u);
                }
                entry.age.store(++state->clock);
                state->hits.fetch_add(1u);
                if (view != 0)
                {
                    athena_detail_semantic_make_view(state, slot, chunk_id,
                        offset, bytes, flags, view);
                }
                return (athena_status_t)ATHENA_STATUS_SUCCESS;
            }
            uint16_t selected = (uint16_t)ATHENA_INVALID_ID16;
            uint32_t oldest = 0xFFFFFFFFu;
            for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
            {
                athena::detail::semantic_resident_entry& entry = state->entries[slot];
                if ((entry.state.load() == athena::detail::semantic_entry_empty) &&
                    (selected == (uint16_t)ATHENA_INVALID_ID16))
                {
                    selected = slot;
                }
                if ((entry.state.load() == athena::detail::semantic_entry_resident) &&
                    (entry.leases.load() == 0u) &&
                    ((oldest == 0xFFFFFFFFu) ||
                     (entry.age.load() < oldest)))
                {
                    oldest = entry.age.load();
                    if (selected >= state->config.slot_count ||
                        state->entries[selected].state.load() != athena::detail::semantic_entry_empty)
                    {
                        selected = slot;
                    }
                }
            }
            if (selected != (uint16_t)ATHENA_INVALID_ID16)
            {
                for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
                {
                    if (state->entries[slot].state.load() ==
                        athena::detail::semantic_entry_empty)
                    {
                        selected = slot;
                        break;
                    }
                }
            }
            if (selected == (uint16_t)ATHENA_INVALID_ID16)
            {
                return (athena_status_t)ATHENA_STATUS_BUSY;
            }
            athena::detail::semantic_resident_entry& entry = state->entries[selected];
            if (entry.state.load() == athena::detail::semantic_entry_resident)
            {
                athena_detail_semantic_entry_reset(entry, athena::detail::semantic_entry_empty);
                state->evictions.fetch_add(1u);
            }
            entry.chunk_id.store(chunk_id);
            entry.offset.store(offset);
            entry.bytes.store(bytes);
            entry.age.store(++state->clock);
            entry.data.store(0);
            entry.leases.store(0u);
            const athena_status_t status = athena_cpu_stream_enqueue_slot(
                &state->cpu, selected, chunk_id, offset, bytes, priority, hints,
                &entry.request);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                athena_detail_semantic_entry_reset(entry, athena::detail::semantic_entry_empty);
                return status;
            }
            entry.state.store(athena::detail::semantic_entry_pending);
            state->misses.fetch_add(1u);
            if (view != 0)
            {
                athena_detail_semantic_make_view(state, selected, chunk_id,
                    offset, bytes, flags, view);
            }
            return (athena_status_t)ATHENA_STATUS_PENDING;
        }

        inline void athena_detail_semantic_schedule(semantic_stream_state* state,
            uint16_t chunk_id, uint8_t priority)
        {
            for (uint16_t index = 0u; index < state->config.read_ahead; ++index)
            {
                const uint32_t next = (uint32_t)chunk_id + index + 1u;
                if (next >= state->directory.count)
                {
                    break;
                }
                athena_semantic_chunk_t chunk;
                athena_detail_semantic_chunk_at(state, (uint16_t)next, &chunk);
                const athena_status_t status = athena_detail_semantic_request(
                    state, (uint16_t)next, chunk.offset, chunk.size,
                    priority != 0u ? (uint8_t)(priority - 1u) : 0u, 0u, 0u, 0u, 0);
                if (status == ATHENA_STATUS_BUSY)
                {
                    break;
                }
            }
        }

        inline athena_status_t athena_detail_semantic_cancel_chunk(
            semantic_stream_state* state, uint16_t chunk_id)
        {
            uint8_t found = 0u;
            for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
            {
                athena::detail::semantic_resident_entry& entry = state->entries[slot];
                if (entry.chunk_id.load() != chunk_id)
                {
                    continue;
                }
                if (entry.state.load() == athena::detail::semantic_entry_pending)
                {
                    entry.state.store(athena::detail::semantic_entry_cancelled);
                    const athena_status_t status = athena_cpu_stream_cancel(
                        &state->cpu, entry.request);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    found = 1u;
                }
                else if (entry.state.load() == athena::detail::semantic_entry_resident)
                {
                    if (entry.leases.load() != 0u)
                    {
                        return (athena_status_t)ATHENA_STATUS_BUSY;
                    }
                    athena_detail_semantic_entry_reset(entry, athena::detail::semantic_entry_empty);
                    found = 1u;
                }
            }
            return found != 0u ? (athena_status_t)ATHENA_STATUS_SUCCESS :
                (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
    }
}

athena_status_t athena_semantic_stream_set_enabled(
    athena_semantic_stream_t* stream, uint8_t enabled) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    return athena_cpu_stream_set_enabled(
        &athena::detail::athena_detail_semantic_stream_state(stream)->cpu, enabled);
}

void athena_semantic_stream_release(athena_semantic_stream_t* stream)
    ATHENA_NOEXCEPT
{
    if (athena::detail::athena_detail_semantic_stream_valid(stream))
    {
        athena::detail::semantic_stream_state* state =
            athena::detail::athena_detail_semantic_stream_state(stream);
        ATHENA_ASSERT(state->active_range == 0);
        for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
        {
            ATHENA_ASSERT(
                state->entries[slot].state.load() != athena::detail::semantic_entry_pending);
            ATHENA_ASSERT(
                state->entries[slot].state.load() != athena::detail::semantic_entry_cancelled);
            ATHENA_ASSERT(state->entries[slot].leases.load() == 0u);
        }
        athena_cpu_stream_release(&state->cpu);
    }
    if (stream != 0)
    {
        memset(stream, 0, sizeof(*stream));
    }
}

athena_status_t athena_semantic_stream_acquire(
    athena_semantic_stream_t* stream, uint16_t section_id,
    uint16_t record_index, uint8_t priority,
    athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT
{
    if (view != 0)
    {
        memset(view, 0, sizeof(*view));
    }
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (view == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if ((section_id >= 23u) || (state->sections[section_id].id != section_id) ||
        (section_id == ATHENA_PACKAGE_SECTION_STRINGS) ||
        (record_index >= state->sections[section_id].count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    uint16_t chunk_id = ATHENA_INVALID_ID16;
    if (!athena::detail::athena_detail_semantic_find_record(state, section_id,
            record_index, &chunk_id))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_semantic_chunk_t chunk;
    athena::detail::athena_detail_semantic_chunk_at(state, chunk_id, &chunk);
    const athena_status_t status = athena::detail::athena_detail_semantic_request(
        state, chunk_id, chunk.offset, chunk.size, priority, 0u, 0u, 1u, view);
    if (status == ATHENA_STATUS_PENDING)
    {
        athena::detail::athena_detail_semantic_schedule(state, chunk_id, priority);
    }
    return status;
}

athena_status_t athena_semantic_stream_prefetch(
    athena_semantic_stream_t* stream, uint16_t chunk_id, uint8_t priority,
    uint8_t hints) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if ((chunk_id >= state->directory.count) || ((hints & 0xC0u) != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_semantic_chunk_t chunk;
    athena::detail::athena_detail_semantic_chunk_at(state, chunk_id, &chunk);
    return athena::detail::athena_detail_semantic_request(state, chunk_id,
        chunk.offset, chunk.size, priority, hints, 0u, 0u, 0);
}

athena_status_t athena_semantic_stream_pump_io(
    athena_semantic_stream_t* stream, uint16_t max_requests,
    uint16_t* completed) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) ||
        (completed == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    const athena_status_t pump_status = athena_cpu_stream_pump_io(&state->cpu,
        max_requests, completed);
    if (pump_status != ATHENA_STATUS_SUCCESS)
    {
        return pump_status;
    }
    athena_status_t first_error = (athena_status_t)ATHENA_STATUS_SUCCESS;
    for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
    {
        athena::detail::semantic_resident_entry& entry = state->entries[slot];
        if (entry.state.load() == athena::detail::semantic_entry_cancelled)
        {
            athena::detail::athena_detail_semantic_entry_reset(entry,
                athena::detail::semantic_entry_empty);
            continue;
        }
        if (entry.state.load() != athena::detail::semantic_entry_pending)
        {
            continue;
        }
        athena_cpu_stream_view_t cpu_view;
        const athena_status_t status = athena_cpu_stream_consume(&state->cpu,
            entry.request, &cpu_view);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            entry.data.store((uintptr_t)cpu_view.data);
            entry.offset.store(cpu_view.offset);
            entry.bytes.store(cpu_view.bytes);
            entry.state.store(athena::detail::semantic_entry_resident);
            (void)athena_cpu_stream_release_request(&state->cpu, entry.request);
        }
        else if (status == ATHENA_STATUS_CANCELLED)
        {
            athena::detail::athena_detail_semantic_entry_reset(entry,
                athena::detail::semantic_entry_empty);
        }
        else if (status != ATHENA_STATUS_PENDING)
        {
            (void)athena_cpu_stream_cancel(&state->cpu, entry.request);
            athena::detail::athena_detail_semantic_entry_reset(entry,
                athena::detail::semantic_entry_empty);
            if (first_error == ATHENA_STATUS_SUCCESS)
            {
                first_error = status;
            }
        }
    }
    return first_error;
}

athena_status_t athena_semantic_stream_release_view(
    athena_semantic_stream_t* stream,
    const athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (view == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if ((view->slot >= state->config.slot_count) ||
        ((view->flags & (uint16_t)(0xFFFFu & ~(uint32_t)ATHENA_SEMANTIC_STREAM_VIEW_RANGE)) != 0u) ||
        (view->reserved != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_resident_entry& entry = state->entries[view->slot];
    const uint32_t base = entry.offset.load();
    const uint32_t entry_bytes = entry.bytes.load();
    const uint8_t* data = reinterpret_cast<const uint8_t*>(entry.data.load());
    if ((entry.state.load() != athena::detail::semantic_entry_resident) ||
        (entry.generation.load() != view->generation) ||
        (entry.leases.load() == 0u) || (view->offset < base) ||
        (view->bytes > base + entry_bytes - view->offset) ||
        (view->data != data + (view->offset - base)))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((view->flags & ATHENA_SEMANTIC_STREAM_VIEW_RANGE) != 0u)
    {
        if ((state->active_range == 0) ||
            (state->active_range->slot != view->slot) ||
            (state->active_range->generation != view->generation))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
        }
        state->active_range->slot = (uint16_t)ATHENA_INVALID_ID16;
        if (state->active_range->remaining_bytes == 0u)
        {
            state->active_range = 0;
        }
    }
    entry.leases.fetch_sub(1u);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_semantic_stream_cancel(
    athena_semantic_stream_t* stream, uint16_t chunk_id) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if (chunk_id >= state->directory.count)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    return athena::detail::athena_detail_semantic_cancel_chunk(state, chunk_id);
}

athena_status_t athena_semantic_stream_range_start(
    athena_semantic_stream_t* stream, uint16_t section_id, uint32_t offset,
    uint32_t total_bytes, uint8_t priority, uint8_t hints,
    athena_semantic_stream_range_t* range) ATHENA_NOEXCEPT
{
    if (range != 0)
    {
        memset(range, 0, sizeof(*range));
    }
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (range == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if (state->active_range != 0)
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    if ((section_id >= 23u) || (state->sections[section_id].id != section_id) ||
        (offset > state->sections[section_id].size) ||
        (total_bytes > state->sections[section_id].size - offset) ||
        ((hints & 0xC0u) != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((total_bytes == 0u) || (offset == state->sections[section_id].size))
    {
        return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
    }
    range->section_id = section_id;
    range->next_offset = offset;
    range->remaining_bytes = total_bytes;
    range->slot = (uint16_t)ATHENA_INVALID_ID16;
    range->priority = priority;
    range->hints = hints;
    state->active_range = range;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_semantic_stream_range_next(
    athena_semantic_stream_t* stream, athena_semantic_stream_range_t* range,
    athena_semantic_stream_view_t* view) ATHENA_NOEXCEPT
{
    if (view != 0)
    {
        memset(view, 0, sizeof(*view));
    }
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (range == 0) ||
        (view == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if ((state->active_range != 0) && (state->active_range != range))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    if ((state->active_range == range) &&
        (range->slot != (uint16_t)ATHENA_INVALID_ID16))
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    if (range->remaining_bytes == 0u)
    {
        state->active_range = 0;
        return (athena_status_t)ATHENA_STATUS_END_OF_STREAM;
    }
    if ((state->active_range != range) || (range->section_id >= 23u) ||
        (state->sections[range->section_id].id != range->section_id) ||
        (range->next_offset > state->sections[range->section_id].size) ||
        (range->remaining_bytes >
         state->sections[range->section_id].size - range->next_offset))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    if (range->slot != (uint16_t)ATHENA_INVALID_ID16)
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    const athena_package_section_t& section = state->sections[range->section_id];
    const uint32_t absolute = section.offset + range->next_offset;
    uint16_t chunk_id = ATHENA_INVALID_ID16;
    if (!athena::detail::athena_detail_semantic_find_offset(state,
            range->section_id, absolute, &chunk_id))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_semantic_chunk_t chunk;
    athena::detail::athena_detail_semantic_chunk_at(state, chunk_id, &chunk);
    const uint32_t available = chunk.offset + chunk.size - absolute;
    const uint32_t bytes = range->remaining_bytes < available ?
        range->remaining_bytes : available;
    const athena_status_t status = athena::detail::athena_detail_semantic_request(
        state, chunk_id, absolute, bytes, range->priority, range->hints,
        ATHENA_SEMANTIC_STREAM_VIEW_RANGE, 1u, view);
    if (status == ATHENA_STATUS_SUCCESS)
    {
        range->slot = view->slot;
        range->generation = view->generation;
        range->next_offset += bytes;
        range->remaining_bytes -= bytes;
    }
    return status;
}

athena_status_t athena_semantic_stream_range_cancel(
    athena_semantic_stream_t* stream, athena_semantic_stream_range_t* range)
    ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (range == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    if ((state->active_range != range) || (range->section_id >= 23u) ||
        (state->sections[range->section_id].id != range->section_id) ||
        (range->next_offset > state->sections[range->section_id].size) ||
        (range->remaining_bytes >
         state->sections[range->section_id].size - range->next_offset))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    if (range->slot != (uint16_t)ATHENA_INVALID_ID16)
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    athena_status_t status = (athena_status_t)ATHENA_STATUS_SUCCESS;
    if (range->remaining_bytes != 0u)
    {
        const uint32_t absolute = state->sections[range->section_id].offset +
            range->next_offset;
        uint16_t chunk_id = ATHENA_INVALID_ID16;
        if (athena::detail::athena_detail_semantic_find_offset(state,
                range->section_id, absolute, &chunk_id))
        {
            status = athena::detail::athena_detail_semantic_cancel_chunk(state,
                chunk_id);
        }
    }
    state->active_range = 0;
    memset(range, 0, sizeof(*range));
    return status;
}

athena_status_t athena_semantic_stream_get_stats(
    const athena_semantic_stream_t* stream,
    athena_semantic_stream_stats_t* stats) ATHENA_NOEXCEPT
{
    if (!athena::detail::athena_detail_semantic_stream_valid(stream) || (stats == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(stats, 0, sizeof(*stats));
    const athena::detail::semantic_stream_state* state =
        athena::detail::athena_detail_semantic_stream_state(stream);
    athena_cpu_stream_stats_t cpu_stats;
    const athena_status_t status = athena_cpu_stream_get_stats(&state->cpu,
        &cpu_stats);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    stats->completed = cpu_stats.completed;
    stats->cancelled = cpu_stats.cancelled;
    stats->failures = cpu_stats.failures;
    stats->evictions = state->evictions.load();
    stats->hits = state->hits.load();
    stats->misses = state->misses.load();
    uint16_t used = 0u;
    for (uint16_t slot = 0u; slot < state->config.slot_count; ++slot)
    {
        const athena::detail::semantic_resident_entry& entry = state->entries[slot];
        if (entry.state.load() != athena::detail::semantic_entry_empty)
        {
            ++used;
        }
        if (entry.state.load() == athena::detail::semantic_entry_resident)
        {
            ++stats->resident_chunks;
            if (entry.leases.load() != 0u)
            {
                ++stats->leased_chunks;
            }
        }
        else if (entry.state.load() == athena::detail::semantic_entry_pending)
        {
            ++stats->pending_requests;
        }
    }
    stats->free_slots = (uint16_t)(state->config.slot_count - used);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}
#else
athena_status_t athena_semantic_stream_set_enabled(
    athena_semantic_stream_t*, uint8_t) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
void athena_semantic_stream_release(athena_semantic_stream_t* stream)
    ATHENA_NOEXCEPT
{
    if (stream != 0)
    {
        memset(stream, 0, sizeof(*stream));
    }
}
athena_status_t athena_semantic_stream_acquire(athena_semantic_stream_t*,
    uint16_t, uint16_t, uint8_t, athena_semantic_stream_view_t*) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_prefetch(athena_semantic_stream_t*,
    uint16_t, uint8_t, uint8_t) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_pump_io(athena_semantic_stream_t*,
    uint16_t, uint16_t*) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_release_view(athena_semantic_stream_t*,
    const athena_semantic_stream_view_t*) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_cancel(athena_semantic_stream_t*, uint16_t)
    ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_range_start(athena_semantic_stream_t*,
    uint16_t, uint32_t, uint32_t, uint8_t, uint8_t,
    athena_semantic_stream_range_t*) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_range_next(athena_semantic_stream_t*,
    athena_semantic_stream_range_t*, athena_semantic_stream_view_t*)
    ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_range_cancel(athena_semantic_stream_t*,
    athena_semantic_stream_range_t*) ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
athena_status_t athena_semantic_stream_get_stats(
    const athena_semantic_stream_t*, athena_semantic_stream_stats_t*)
    ATHENA_NOEXCEPT
{
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}
#endif

#endif

#ifdef ATHENA_IMPLEMENTATION
/* ========================================================================== */
/* SECTION 31 — OFFLINE LAYOUT IMPLEMENTATION                                 */
/*                                                                            */
/* Validation-only runtime path. No layout, shaping, allocation or recursion. */
/* ========================================================================== */

#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
static uint8_t athena_detail_layout_valid(const athena_layout_image_t* image)
    ATHENA_NOEXCEPT
{
    return (image != 0) && (image->struct_size == sizeof(athena_layout_image_t)) &&
        (image->struct_version == ATHENA_LAYOUT_IMAGE_VERSION) &&
        (image->flags == 0u) && (image->reserved == 0u) && (image->package != 0);
}

static uint8_t athena_detail_layout_number(float value) ATHENA_NOEXCEPT
{
    return (value == value) && (value >= -1000000.0f) && (value <= 1000000.0f);
}

static uint8_t athena_detail_layout_section(const athena_package_t* package,
    uint16_t id, uint16_t stride, athena_package_section_view_t* view)
    ATHENA_NOEXCEPT
{
    return athena_detail_document_section(package, id, stride, view) &&
        (view->flags == 0u) && (view->reserved == 0u);
}
#endif

#if ATHENA_ZOOM_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
static athena_status_t athena_detail_zoom_section(const athena_package_t* package,
    uint16_t percent, uint16_t id, uint16_t stride,
    athena_package_section_view_t* view, uint16_t* base_width,
    uint16_t* base_height) ATHENA_NOEXCEPT
{
    if ((percent == 0u) || (percent == 100u))
    {
        return athena_detail_layout_section(package, id, stride, view) ?
            (athena_status_t)ATHENA_STATUS_SUCCESS :
            (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    athena_package_section_view_t variants;
    athena_package_section_view_t directories;
    if (!athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_ZOOM_VARIANTS,
            (uint16_t)sizeof(athena_zoom_variant_t), &variants) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_ZOOM_DIRECTORIES,
            (uint16_t)sizeof(athena_package_section_t), &directories) ||
        (variants.count == 0u))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    uint16_t previous_percent = 0u;
    for (uint16_t index = 0u; index < variants.count; ++index)
    {
        athena_zoom_variant_t variant;
        memcpy(&variant, variants.data + (size_t)index * sizeof(variant),
            sizeof(variant));
        if ((variant.percent <= previous_percent) || (variant.percent == 100u) ||
            (variant.percent < ATHENA_ZOOM_MIN_PERCENT) ||
            (variant.percent > ATHENA_ZOOM_MAX_PERCENT) ||
            (variant.document_id != 0u) || (variant.base_viewport_width == 0u) ||
            (variant.base_viewport_height == 0u) ||
            (variant.directory_size != 7u * sizeof(athena_package_section_t)) ||
            ((variant.directory_offset % 4u) != 0u) ||
            (variant.directory_offset > directories.size) ||
            (variant.directory_size > directories.size - variant.directory_offset))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        previous_percent = variant.percent;
    }
    uint32_t left = 0u;
    uint32_t right = variants.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_zoom_variant_t variant;
        memcpy(&variant, variants.data + (size_t)middle * sizeof(variant),
            sizeof(variant));
        if (variant.percent < percent)
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    if (left >= variants.count)
    {
        return (athena_status_t)ATHENA_STATUS_PROFILE_MISMATCH;
    }
    athena_zoom_variant_t selected;
    memcpy(&selected, variants.data + (size_t)left * sizeof(selected),
        sizeof(selected));
    if (selected.percent != percent)
    {
        return (athena_status_t)ATHENA_STATUS_PROFILE_MISMATCH;
    }
    uint16_t stored_id = 0u;
    switch (id)
    {
        case ATHENA_PACKAGE_SECTION_LAYOUT: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_LAYOUT; break;
        case ATHENA_PACKAGE_SECTION_LAYOUT_TEXT: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_TEXT; break;
        case ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_GLYPHS; break;
        case ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_PROFILE; break;
        case ATHENA_PACKAGE_SECTION_PAINT: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_PAINT; break;
        case ATHENA_PACKAGE_SECTION_PAINT_BATCHES: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_BATCHES; break;
        case ATHENA_PACKAGE_SECTION_PAINT_CLIPS: stored_id = ATHENA_PACKAGE_SECTION_ZOOM_CLIPS; break;
        default: return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    athena_package_section_view_t stored;
    if (!athena_detail_layout_section(package, stored_id, stride, &stored))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    uint16_t previous_id = 0u;
    athena_package_section_t match;
    memset(&match, 0, sizeof(match));
    for (uint16_t index = 0u; index < 7u; ++index)
    {
        athena_package_section_t record;
        memcpy(&record, directories.data + selected.directory_offset +
            (size_t)index * sizeof(record), sizeof(record));
        if ((record.id <= previous_id) || (record.version != ATHENA_ZOOM_VARIANT_VERSION) ||
            (record.flags != 0u) || (record.reserved != 0u) || (record.alignment != 4u) ||
            (record.stride == 0u) || (record.size % record.stride != 0u) ||
            (record.size / record.stride != record.count) ||
            (record.chunk_count != (record.count != 0u ? 1u : 0u)))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (record.id == id)
        {
            if ((record.stride != stride) || (record.offset > stored.size) ||
                (record.size > stored.size - record.offset) ||
                ((record.offset % 4u) != 0u))
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            match = record;
        }
        previous_id = record.id;
    }
    if (match.id != id)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    memset(view, 0, sizeof(*view));
    view->data = match.size != 0u ? stored.data + match.offset : 0;
    view->size = match.size;
    view->count = match.count;
    view->chunk_count = match.chunk_count;
    view->stride = match.stride;
    view->version = match.version;
    if (base_width != 0) *base_width = selected.base_viewport_width;
    if (base_height != 0) *base_height = selected.base_viewport_height;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}
#endif

static athena_status_t athena_detail_layout_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_layout_image_t* image,
    uint16_t zoom_percent, uint16_t* base_width, uint16_t* base_height)
    ATHENA_NOEXCEPT
{
#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (image == 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(image, 0, sizeof(*image));
    if ((package == 0) || (package->payload == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((package->header.required_features[
             ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD] &
         (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_LAYOUT %
             ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    athena_package_section_view_t profile_view;
#if ATHENA_ZOOM_ENABLED
    const athena_status_t profile_status = athena_detail_zoom_section(package,
        zoom_percent, ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE,
        (uint16_t)sizeof(athena_layout_profile_t), &profile_view,
        base_width, base_height);
    if (profile_status != ATHENA_STATUS_SUCCESS)
    {
        memset(image, 0, sizeof(*image));
        return profile_status;
    }
    for (uint8_t part = 0u; part < 3u; ++part)
    {
        const uint16_t ids[3] = {ATHENA_PACKAGE_SECTION_LAYOUT,
            ATHENA_PACKAGE_SECTION_LAYOUT_TEXT, ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS};
        const uint16_t strides[3] = {(uint16_t)sizeof(athena_layout_box_t),
            (uint16_t)sizeof(athena_layout_text_t),
            (uint16_t)sizeof(athena_layout_glyph_t)};
        athena_package_section_view_t* views[3] = {&image->boxes, &image->texts,
            &image->glyphs};
        const athena_status_t section_status = athena_detail_zoom_section(package,
            zoom_percent, ids[part], strides[part], views[part], 0, 0);
        if (section_status != ATHENA_STATUS_SUCCESS)
        {
            memset(image, 0, sizeof(*image));
            return section_status;
        }
    }
#else
    (void)zoom_percent;
    (void)base_width;
    (void)base_height;
    if (!athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE,
            (uint16_t)sizeof(athena_layout_profile_t), &profile_view) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_LAYOUT,
            (uint16_t)sizeof(athena_layout_box_t), &image->boxes) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_LAYOUT_TEXT,
            (uint16_t)sizeof(athena_layout_text_t), &image->texts) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS,
            (uint16_t)sizeof(athena_layout_glyph_t), &image->glyphs))
    {
        memset(image, 0, sizeof(*image));
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
#endif
    if ((profile_view.count != 1u) || (image->boxes.count == 0u))
    {
        memset(image, 0, sizeof(*image));
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    memcpy(&image->profile, profile_view.data, sizeof(image->profile));
    image->package = package;
    image->struct_size = (uint16_t)sizeof(*image);
    image->struct_version = (uint16_t)ATHENA_LAYOUT_IMAGE_VERSION;
    const athena_layout_profile_t& profile = image->profile;
    if ((profile.struct_version != ATHENA_LAYOUT_IMAGE_VERSION) ||
        (profile.profile != ATHENA_LAYOUT_PROFILE_BASIC) ||
        (profile.viewport_width == 0u) || (profile.viewport_height == 0u) ||
        (profile.font_size == 0u) || (profile.font_size > 256u) ||
        (profile.flags != 0u) || (profile.reserved != 0u))
    {
        memset(image, 0, sizeof(*image));
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
#if ATHENA_ZOOM_ENABLED
    if ((zoom_percent != 0u) && (zoom_percent != 100u))
    {
        athena_zoom_config_t zoom = athena_zoom_create();
        uint16_t expected_width = 0u;
        uint16_t expected_height = 0u;
        if ((athena_zoom_set_percent(&zoom, zoom_percent) != ATHENA_STATUS_SUCCESS) ||
            (athena_zoom_effective_viewport(&zoom, *base_width, *base_height,
                &expected_width, &expected_height) != ATHENA_STATUS_SUCCESS) ||
            (expected_width != profile.viewport_width) ||
            (expected_height != profile.viewport_height))
        {
            memset(image, 0, sizeof(*image));
            return (athena_status_t)ATHENA_STATUS_PROFILE_MISMATCH;
        }
    }
#endif
    if ((expected != 0) && (memcmp(expected, &profile, sizeof(profile)) != 0))
    {
        memset(image, 0, sizeof(*image));
        return (athena_status_t)ATHENA_STATUS_PROFILE_MISMATCH;
    }
    athena_semantic_image_t semantic;
    const athena_status_t semantic_status = athena_semantic_open(package, &semantic);
    if (semantic_status != ATHENA_STATUS_SUCCESS)
    {
        memset(image, 0, sizeof(*image));
        return semantic_status;
    }
    uint16_t previous_node = 0u;
    for (uint16_t index = 0u; index < image->boxes.count; ++index)
    {
        athena_layout_box_t box;
        memcpy(&box, image->boxes.data + (size_t)index * sizeof(box), sizeof(box));
        athena_dom_node_t node;
        const uint32_t text_end = (uint32_t)box.first_text + box.text_count;
        if ((athena_dom_node(&semantic, box.node_index, &node) == 0u) ||
            ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT) ||
            ((index != 0u) && (box.node_index <= previous_node)) ||
            (box.subtree_end <= index) || (box.subtree_end > image->boxes.count) ||
            (text_end > image->texts.count) ||
            ((box.flags & (uint16_t)~ATHENA_LAYOUT_DISPLAY_MASK) != 0u) ||
            ((box.flags & ATHENA_LAYOUT_DISPLAY_MASK) == 0u) ||
            (box.font_size == 0u) || (box.font_size > 256u) || (box.reserved != 0u) ||
            !athena_detail_layout_number(box.x) ||
            !athena_detail_layout_number(box.y) ||
            !athena_detail_layout_number(box.width) ||
            !athena_detail_layout_number(box.height) || (box.width < 0.0f) ||
            (box.height < 0.0f))
        {
            memset(image, 0, sizeof(*image));
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (index == 0u)
        {
            if ((box.parent != ATHENA_INVALID_ID16) ||
                (box.subtree_end != image->boxes.count) || (box.first_text != 0u) ||
                (box.text_count != image->texts.count))
            {
                memset(image, 0, sizeof(*image));
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        else
        {
            athena_layout_box_t parent;
            if (box.parent >= index)
            {
                memset(image, 0, sizeof(*image));
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            memcpy(&parent, image->boxes.data + (size_t)box.parent * sizeof(parent),
                sizeof(parent));
            if ((box.subtree_end > parent.subtree_end) ||
                (box.first_text < parent.first_text) ||
                (text_end > (uint32_t)parent.first_text + parent.text_count))
            {
                memset(image, 0, sizeof(*image));
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        previous_node = box.node_index;
        for (uint16_t side = 0u; side < 4u; ++side)
        {
            if (!athena_detail_layout_number(box.padding[side]) ||
                (box.padding[side] < 0.0f) ||
                !athena_detail_layout_number(box.margin[side]))
            {
                memset(image, 0, sizeof(*image));
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
    }
    uint16_t next_glyph = 0u;
    for (uint16_t index = 0u; index < image->texts.count; ++index)
    {
        athena_layout_text_t text;
        memcpy(&text, image->texts.data + (size_t)index * sizeof(text), sizeof(text));
        athena_dom_node_t node;
        const uint8_t control = (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) != 0u;
        athena_text_view_t control_name;
        const uint8_t control_input = athena_dom_node(&semantic, text.node_index, &node) &&
            ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT) &&
            athena_semantic_string(&semantic, node.name_id, &control_name) &&
            (athena_text_view_equal(control_name, athena_text_view_from_z("input")) ||
                athena_text_view_equal(control_name, athena_text_view_from_z("select"))) &&
            athena_semantic_string(&semantic, text.text_id, &control_name) &&
            ((semantic.package->header.html_profile == ATHENA_HTML_PROFILE_HTML_2_0 &&
                (semantic.package->header.optional_features[
                    ATHENA_FEATURE_HTML_2_0 / ATHENA_FEATURE_BITS_PER_WORD] &
                    (uint16_t)(1u << (ATHENA_FEATURE_HTML_2_0 % ATHENA_FEATURE_BITS_PER_WORD))) != 0u) ||
            (semantic.package->header.html_profile == ATHENA_HTML_PROFILE_HTML_3_2 &&
                (semantic.package->header.optional_features[
                    ATHENA_FEATURE_HTML_3_2 / ATHENA_FEATURE_BITS_PER_WORD] &
                    (uint16_t)(1u << (ATHENA_FEATURE_HTML_3_2 % ATHENA_FEATURE_BITS_PER_WORD))) != 0u) ||
            (semantic.package->header.html_profile == ATHENA_HTML_PROFILE_HTML_4_01 &&
                (semantic.package->header.optional_features[
                    ATHENA_FEATURE_HTML_4_01 / ATHENA_FEATURE_BITS_PER_WORD] &
                    (uint16_t)(1u << (ATHENA_FEATURE_HTML_4_01 % ATHENA_FEATURE_BITS_PER_WORD))) != 0u) ||
            ((semantic.package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_0 ||
                semantic.package->header.html_profile == ATHENA_HTML_PROFILE_XHTML_1_1) &&
                (semantic.package->header.optional_features[
                    ATHENA_FEATURE_XHTML / ATHENA_FEATURE_BITS_PER_WORD] &
                    (uint16_t)(1u << (ATHENA_FEATURE_XHTML % ATHENA_FEATURE_BITS_PER_WORD))) != 0u));
        if ((athena_dom_node(&semantic, text.node_index, &node) == 0u) ||
            (control != 0u && !control_input) ||
            (control == 0u && (((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT) ||
                (text.text_id != node.text_id))) ||
            (text.first_glyph != next_glyph) ||
            (text.glyph_count == 0u) ||
            ((uint32_t)text.first_glyph + text.glyph_count > image->glyphs.count) ||
            (text.font_size == 0u) || (text.font_size > 256u) ||
            ((text.flags & (uint16_t)~ATHENA_LAYOUT_TEXT_CONTROL) != 0u) ||
            (text.reserved != 0u) ||
            !athena_detail_layout_number(text.x) || !athena_detail_layout_number(text.y))
        {
            memset(image, 0, sizeof(*image));
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        next_glyph = (uint16_t)(text.first_glyph + text.glyph_count);
    }
    if (next_glyph != image->glyphs.count)
    {
        memset(image, 0, sizeof(*image));
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    for (uint16_t index = 0u; index < image->glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, image->glyphs.data + (size_t)index * sizeof(glyph),
            sizeof(glyph));
        athena_layout_text_t text;
        if ((glyph.text_index >= image->texts.count) ||
            ((glyph.flags & (uint16_t)~(ATHENA_LAYOUT_GLYPH_WHITESPACE |
                 ATHENA_LAYOUT_GLYPH_LINE_BREAK | ATHENA_LAYOUT_GLYPH_FALLBACK)) != 0u) ||
            !athena_detail_layout_number(glyph.x) ||
            !athena_detail_layout_number(glyph.y) ||
            (glyph.codepoint > 0x10FFFFu) ||
            ((glyph.codepoint >= 0xD800u) && (glyph.codepoint <= 0xDFFFu)))
        {
            memset(image, 0, sizeof(*image));
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        memcpy(&text, image->texts.data + (size_t)glyph.text_index * sizeof(text),
            sizeof(text));
        if ((index < text.first_glyph) ||
            (index >= text.first_glyph + text.glyph_count))
        {
            memset(image, 0, sizeof(*image));
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)package;
    (void)expected;
    (void)image;
    (void)zoom_percent;
    (void)base_width;
    (void)base_height;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_layout_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_layout_image_t* image)
    ATHENA_NOEXCEPT
{
    return athena_detail_layout_open(package, expected, image, 0u, 0, 0);
}

uint8_t athena_layout_box(const athena_layout_image_t* image,
    uint16_t box_index, athena_layout_box_t* box) ATHENA_NOEXCEPT
{
#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((box == 0) || !athena_detail_layout_valid(image) ||
        (box_index >= image->boxes.count))
    {
        return 0u;
    }
    memcpy(box, image->boxes.data + (size_t)box_index * sizeof(*box), sizeof(*box));
    return 1u;
#else
    (void)image;
    (void)box_index;
    (void)box;
    return 0u;
#endif
}

uint8_t athena_layout_text(const athena_layout_image_t* image,
    uint16_t text_index, athena_layout_text_t* text) ATHENA_NOEXCEPT
{
#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((text == 0) || !athena_detail_layout_valid(image) ||
        (text_index >= image->texts.count))
    {
        return 0u;
    }
    memcpy(text, image->texts.data + (size_t)text_index * sizeof(*text),
        sizeof(*text));
    return 1u;
#else
    (void)image;
    (void)text_index;
    (void)text;
    return 0u;
#endif
}

athena_status_t athena_layout_glyphs(const athena_layout_image_t* image,
    uint16_t text_index, athena_package_section_view_t* glyphs)
    ATHENA_NOEXCEPT
{
#if ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((glyphs == 0) || !athena_detail_layout_valid(image) ||
        (text_index >= image->texts.count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_layout_text_t text;
    memcpy(&text, image->texts.data + (size_t)text_index * sizeof(text),
        sizeof(text));
    *glyphs = image->glyphs;
    glyphs->data += (size_t)text.first_glyph * sizeof(athena_layout_glyph_t);
    glyphs->count = text.glyph_count;
    glyphs->size = (uint32_t)text.glyph_count * sizeof(athena_layout_glyph_t);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)image;
    (void)text_index;
    (void)glyphs;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

#if ATHENA_ZOOM_ENABLED
static const uint16_t athena_detail_zoom_ladder[19] = {
    25u, 33u, 50u, 67u, 75u, 80u, 90u, 100u, 110u, 125u, 133u, 140u,
    150u, 175u, 200u, 250u, 300u, 400u, 500u
};

static uint16_t athena_detail_zoom_index(uint16_t percent) ATHENA_NOEXCEPT
{
    uint16_t left = 0u;
    uint16_t right = 19u;
    while (left < right)
    {
        const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
        if (athena_detail_zoom_ladder[middle] < percent)
        {
            left = (uint16_t)(middle + 1u);
        }
        else
        {
            right = middle;
        }
    }
    return left;
}

static uint8_t athena_detail_zoom_ratio(uint16_t percent,
    uint16_t* numerator, uint16_t* denominator) ATHENA_NOEXCEPT
{
    if ((percent == 33u) || (percent == 133u))
    {
        *numerator = percent == 33u ? 1u : 4u;
        *denominator = 3u;
        return 1u;
    }
    if (percent == 67u)
    {
        *numerator = 2u;
        *denominator = 3u;
        return 1u;
    }
    if (percent == 140u)
    {
        *numerator = 7u;
        *denominator = 5u;
        return 1u;
    }
    if (athena_detail_zoom_index(percent) < 19u)
    {
        *numerator = percent;
        *denominator = 100u;
        return 1u;
    }
    return 0u;
}
#endif

athena_zoom_config_t athena_zoom_create(void) ATHENA_NOEXCEPT
{
    athena_zoom_config_t zoom;
    memset(&zoom, 0, sizeof(zoom));
    zoom.struct_version = (uint16_t)ATHENA_ZOOM_CONFIG_VERSION;
    zoom.percent = 100u;
#if ATHENA_ZOOM_ENABLED
    zoom.enabled = 1u;
#endif
    return zoom;
}

athena_status_t athena_zoom_set_enabled(athena_zoom_config_t* zoom,
    uint8_t enabled) ATHENA_NOEXCEPT
{
#if ATHENA_ZOOM_ENABLED
    if ((zoom == 0) || (zoom->struct_version != ATHENA_ZOOM_CONFIG_VERSION) ||
        (enabled > 1u) || (zoom->reserved[0] != 0u) || (zoom->reserved[1] != 0u) ||
        (zoom->reserved[2] != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    zoom->enabled = enabled;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)zoom;
    (void)enabled;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_zoom_set_percent(athena_zoom_config_t* zoom,
    uint16_t percent) ATHENA_NOEXCEPT
{
#if ATHENA_ZOOM_ENABLED
    if ((zoom == 0) || (zoom->struct_version != ATHENA_ZOOM_CONFIG_VERSION) ||
        (zoom->enabled > 1u) || (zoom->reserved[0] != 0u) ||
        (zoom->reserved[1] != 0u) || (zoom->reserved[2] != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((percent < ATHENA_ZOOM_MIN_PERCENT) ||
        (percent > ATHENA_ZOOM_MAX_PERCENT))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    zoom->percent = percent;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)zoom;
    (void)percent;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

uint16_t athena_zoom_step(athena_zoom_config_t* zoom, int8_t direction)
    ATHENA_NOEXCEPT
{
#if ATHENA_ZOOM_ENABLED
    if ((zoom == 0) || (zoom->struct_version != ATHENA_ZOOM_CONFIG_VERSION) ||
        (zoom->enabled > 1u) || (zoom->percent < ATHENA_ZOOM_MIN_PERCENT) ||
        (zoom->percent > ATHENA_ZOOM_MAX_PERCENT) || (direction < -1) ||
        (direction > 1))
    {
        return 0u;
    }
    uint16_t index = athena_detail_zoom_index(zoom->percent);
    const uint8_t exact = (index < 19u) &&
        (athena_detail_zoom_ladder[index] == zoom->percent);
    if (direction > 0)
    {
        if (index < 19u)
        {
            index = (uint16_t)(index + (exact ? 1u : 0u));
        }
    }
    else if ((direction < 0) && (index != 0u))
    {
        --index;
    }
    else if (direction == 0)
    {
        return zoom->percent;
    }
    if (index >= 19u)
    {
        return zoom->percent;
    }
    zoom->percent = athena_detail_zoom_ladder[index];
    return zoom->percent;
#else
    (void)zoom;
    (void)direction;
    return 0u;
#endif
}

athena_status_t athena_zoom_reset(athena_zoom_config_t* zoom) ATHENA_NOEXCEPT
{
    return athena_zoom_set_percent(zoom, 100u);
}

athena_status_t athena_zoom_effective_viewport(const athena_zoom_config_t* zoom,
    uint16_t base_width, uint16_t base_height, uint16_t* width, uint16_t* height)
    ATHENA_NOEXCEPT
{
#if ATHENA_ZOOM_ENABLED
    if ((zoom == 0) || (zoom->struct_version != ATHENA_ZOOM_CONFIG_VERSION) ||
        (zoom->enabled > 1u) || (zoom->percent < ATHENA_ZOOM_MIN_PERCENT) ||
        (zoom->percent > ATHENA_ZOOM_MAX_PERCENT) || (base_width == 0u) ||
        (base_height == 0u) || (width == 0) || (height == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (zoom->enabled == 0u)
    {
        *width = base_width;
        *height = base_height;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
    uint16_t numerator = zoom->percent;
    uint16_t denominator = 100u;
    if ((zoom->percent == 33u) || (zoom->percent == 133u))
    {
        numerator = zoom->percent == 33u ? 1u : 4u;
        denominator = 3u;
    }
    else if (zoom->percent == 67u)
    {
        numerator = 2u;
        denominator = 3u;
    }
    else if (zoom->percent == 140u)
    {
        numerator = 7u;
        denominator = 5u;
    }
    const uint32_t css_width = (uint32_t)base_width * denominator / numerator;
    const uint32_t css_height = (uint32_t)base_height * denominator / numerator;
    if ((css_width == 0u) || (css_height == 0u) || (css_width > 65535u) ||
        (css_height > 65535u))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    *width = (uint16_t)css_width;
    *height = (uint16_t)css_height;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)zoom;
    (void)base_width;
    (void)base_height;
    (void)width;
    (void)height;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

/* ======================== END SECTION 31 ================================== */

/* ========================================================================== */
/* SECTION 32 — DISPLAY LIST AND BATCHING IMPLEMENTATION                      */
/*                                                                            */
/* Validation-only runtime path. Commands and batches are already precomputed. */
/* ========================================================================== */

#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
static uint8_t athena_detail_paint_valid(const athena_paint_frame_t* frame)
    ATHENA_NOEXCEPT
{
    return (frame != 0) && (frame->struct_size == sizeof(athena_paint_frame_t)) &&
        (frame->struct_version == ATHENA_PAINT_FRAME_VERSION) &&
        (((frame->flags == 0u) && (frame->reserved == 0u)) ||
         ((frame->flags == ATHENA_PAINT_FRAME_ZOOMED) &&
          (frame->reserved >= ATHENA_ZOOM_MIN_PERCENT) &&
          (frame->reserved <= ATHENA_ZOOM_MAX_PERCENT) &&
          (frame->reserved != 100u))) &&
        athena_detail_layout_valid(&frame->layout);
}

static athena_status_t athena_detail_paint_fail(athena_paint_frame_t* frame,
    athena_status_t status) ATHENA_NOEXCEPT
{
    memset(frame, 0, sizeof(*frame));
    return status;
}

static uint16_t athena_detail_paint_clip_for_box(const athena_paint_frame_t* frame,
    uint16_t box_index) ATHENA_NOEXCEPT
{
    uint32_t left = 0u;
    uint32_t right = frame->clips.count;
    while (left < right)
    {
        const uint32_t middle = left + (right - left) / 2u;
        athena_paint_clip_t clip;
        memcpy(&clip, frame->clips.data + (size_t)middle * sizeof(clip), sizeof(clip));
        if (clip.box_index < box_index)
        {
            left = middle + 1u;
        }
        else
        {
            right = middle;
        }
    }
    if (left < frame->clips.count)
    {
        athena_paint_clip_t clip;
        memcpy(&clip, frame->clips.data + (size_t)left * sizeof(clip), sizeof(clip));
        if (clip.box_index == box_index)
        {
            return (uint16_t)left;
        }
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t athena_detail_paint_nearest_clip(const athena_paint_frame_t* frame,
    uint16_t box_index) ATHENA_NOEXCEPT
{
    for (uint16_t depth = 0u; depth < frame->layout.boxes.count; ++depth)
    {
        const uint16_t clip = athena_detail_paint_clip_for_box(frame, box_index);
        if (clip != ATHENA_INVALID_ID16)
        {
            return clip;
        }
        athena_layout_box_t box;
        if (!athena_layout_box(&frame->layout, box_index, &box) ||
            (box.parent == ATHENA_INVALID_ID16))
        {
            break;
        }
        box_index = box.parent;
    }
    return ATHENA_INVALID_ID16;
}
#endif

static athena_status_t athena_detail_paint_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_paint_frame_t* frame,
    uint16_t zoom_percent) ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if (frame == 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(frame, 0, sizeof(*frame));
    if ((package == 0) || (package->payload == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if ((package->header.required_features[
             ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD] &
         (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_PAINT %
             ATHENA_FEATURE_BITS_PER_WORD))) == 0u)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    uint16_t base_width = 0u;
    uint16_t base_height = 0u;
    const athena_status_t layout_status = athena_detail_layout_open(package, expected,
        &frame->layout, zoom_percent, &base_width, &base_height);
    if (layout_status != ATHENA_STATUS_SUCCESS)
    {
        return athena_detail_paint_fail(frame, layout_status);
    }
#if ATHENA_ZOOM_ENABLED
    for (uint8_t part = 0u; part < 3u; ++part)
    {
        const uint16_t ids[3] = {ATHENA_PACKAGE_SECTION_PAINT,
            ATHENA_PACKAGE_SECTION_PAINT_BATCHES, ATHENA_PACKAGE_SECTION_PAINT_CLIPS};
        const uint16_t strides[3] = {(uint16_t)sizeof(athena_paint_command_t),
            (uint16_t)sizeof(athena_paint_batch_t),
            (uint16_t)sizeof(athena_paint_clip_t)};
        athena_package_section_view_t* views[3] = {&frame->commands, &frame->batches,
            &frame->clips};
        const athena_status_t section_status = athena_detail_zoom_section(package,
            zoom_percent, ids[part], strides[part], views[part], 0, 0);
        if (section_status != ATHENA_STATUS_SUCCESS)
        {
            return athena_detail_paint_fail(frame, section_status);
        }
    }
#else
    (void)zoom_percent;
    if (!athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_PAINT,
            (uint16_t)sizeof(athena_paint_command_t), &frame->commands) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_PAINT_BATCHES,
            (uint16_t)sizeof(athena_paint_batch_t), &frame->batches) ||
        !athena_detail_layout_section(package, ATHENA_PACKAGE_SECTION_PAINT_CLIPS,
            (uint16_t)sizeof(athena_paint_clip_t), &frame->clips))
    {
        return athena_detail_paint_fail(frame,
            (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
#endif
    frame->struct_size = (uint16_t)sizeof(*frame);
    frame->struct_version = (uint16_t)ATHENA_PAINT_FRAME_VERSION;
    if ((zoom_percent != 0u) && (zoom_percent != 100u))
    {
        frame->flags = (uint16_t)ATHENA_PAINT_FRAME_ZOOMED;
        frame->reserved = zoom_percent;
    }
    athena_semantic_image_t semantic;
    const athena_status_t semantic_status = athena_semantic_open(package, &semantic);
    if (semantic_status != ATHENA_STATUS_SUCCESS)
    {
        return athena_detail_paint_fail(frame, semantic_status);
    }
    athena_package_section_view_t sources;
    if (!athena_detail_document_section(package, ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
            (uint16_t)sizeof(athena_source_record_t), &sources))
    {
        return athena_detail_paint_fail(frame,
            (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    uint16_t previous_clip_box = 0u;
    for (uint16_t index = 0u; index < frame->clips.count; ++index)
    {
        athena_paint_clip_t clip;
        memcpy(&clip, frame->clips.data + (size_t)index * sizeof(clip), sizeof(clip));
        athena_layout_box_t box;
        if (!athena_layout_box(&frame->layout, clip.box_index, &box) ||
            ((index != 0u) && (clip.box_index <= previous_clip_box)) ||
            (clip.reserved != 0u) || ((clip.parent != ATHENA_INVALID_ID16) &&
                (clip.parent >= index)))
        {
            return athena_detail_paint_fail(frame,
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
        const uint16_t expected_parent = box.parent == ATHENA_INVALID_ID16 ?
            ATHENA_INVALID_ID16 : athena_detail_paint_nearest_clip(frame, box.parent);
        if (clip.parent != expected_parent)
        {
            return athena_detail_paint_fail(frame,
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
        float x = box.x;
        float y = box.y;
        float right = box.x + box.width;
        float bottom = box.y + box.height;
        uint16_t depth = 0u;
        if (clip.parent != ATHENA_INVALID_ID16)
        {
            athena_paint_clip_t parent;
            memcpy(&parent, frame->clips.data + (size_t)clip.parent * sizeof(parent),
                sizeof(parent));
            const float parent_right = parent.x + parent.width;
            const float parent_bottom = parent.y + parent.height;
            x = x > parent.x ? x : parent.x;
            y = y > parent.y ? y : parent.y;
            right = right < parent_right ? right : parent_right;
            bottom = bottom < parent_bottom ? bottom : parent_bottom;
            depth = (uint16_t)(parent.depth + 1u);
        }
        const float width = right > x ? right - x : 0.0f;
        const float height = bottom > y ? bottom - y : 0.0f;
        if ((clip.x != x) || (clip.y != y) || (clip.width != width) ||
            (clip.height != height) || (clip.depth != depth) ||
            !athena_detail_layout_number(clip.x) ||
            !athena_detail_layout_number(clip.y) ||
            !athena_detail_layout_number(clip.width) ||
            !athena_detail_layout_number(clip.height))
        {
            return athena_detail_paint_fail(frame,
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
        previous_clip_box = clip.box_index;
    }
    uint16_t next_command = 0u;
    for (uint16_t batch_index = 0u; batch_index < frame->batches.count; ++batch_index)
    {
        athena_paint_batch_t batch;
        memcpy(&batch, frame->batches.data + (size_t)batch_index * sizeof(batch),
            sizeof(batch));
        const uint32_t end = (uint32_t)batch.first_command + batch.command_count;
        athena_paint_batch_t previous;
        memset(&previous, 0, sizeof(previous));
        if (batch_index != 0u)
        {
            memcpy(&previous, frame->batches.data + (size_t)(batch_index - 1u) *
                sizeof(previous), sizeof(previous));
        }
        if (((batch_index != 0u) && (previous.pipeline == batch.pipeline) &&
            (previous.atlas_page == batch.atlas_page) &&
            (previous.clip_index == batch.clip_index) &&
            (previous.blend == batch.blend)) ||
            (batch.first_command != next_command) || (batch.command_count == 0u) ||
            (end > frame->commands.count) || (batch.pipeline > ATHENA_PAINT_IMAGE) ||
            (batch.blend != ATHENA_PAINT_BLEND_ALPHA) || (batch.reserved != 0u) ||
            ((batch.clip_index != ATHENA_INVALID_ID16) &&
                (batch.clip_index >= frame->clips.count)))
        {
            return athena_detail_paint_fail(frame,
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
        for (uint16_t command_index = batch.first_command; command_index < end;
             ++command_index)
        {
            athena_paint_command_t command;
            memcpy(&command, frame->commands.data +
                (size_t)command_index * sizeof(command), sizeof(command));
            athena_layout_box_t box;
            if ((command.kind != batch.pipeline) ||
                (command.clip_index != batch.clip_index) || (command.flags != 0u) ||
                (command.reserved != 0u) ||
                !athena_layout_box(&frame->layout, command.box_index, &box) ||
                !athena_detail_layout_number(command.x) ||
                !athena_detail_layout_number(command.y) ||
                !athena_detail_layout_number(command.width) ||
                !athena_detail_layout_number(command.height) ||
                (command.width < 0.0f) || (command.height < 0.0f) ||
                (command.clip_index != athena_detail_paint_nearest_clip(frame,
                    command.box_index)))
            {
                return athena_detail_paint_fail(frame,
                    (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
            }
            if (command.kind == ATHENA_PAINT_RECT)
            {
                if ((command.source_index != ATHENA_INVALID_ID16) ||
                    (batch.atlas_page != ATHENA_INVALID_ID16) ||
                    (command.x != box.x) || (command.y != box.y) ||
                    (command.width != box.width) || (command.height != box.height) ||
                    (command.color != box.background))
                {
                    return athena_detail_paint_fail(frame,
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
                }
            }
            else if (command.kind == ATHENA_PAINT_TEXT)
            {
                athena_layout_text_t text;
                athena_dom_node_t node;
                if (!athena_layout_text(&frame->layout, command.source_index, &text))
                {
                    return athena_detail_paint_fail(frame,
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
                }
                const float width = (float)(text.glyph_count * text.font_size) * 0.5f;
                if (!athena_dom_node(&semantic, text.node_index, &node) ||
                    (node.parent != box.node_index) ||
                    (batch.atlas_page != ATHENA_INVALID_ID16) ||
                    (command.x != text.x) || (command.y != text.y) ||
                    (command.width != width) ||
                    (command.height != (float)text.font_size) ||
                    (command.color != text.color))
                {
                    return athena_detail_paint_fail(frame,
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
                }
            }
            else
            {
                athena_resource_record_t resource;
                athena_source_record_t source;
                if (!athena_resource_find(package, command.source_index, &resource) ||
                    (resource.source_index >= sources.count) ||
                    (batch.atlas_page != command.source_index) ||
                    (command.x != box.x) || (command.y != box.y) ||
                    (command.width != box.width) || (command.height != box.height) ||
                    (command.color != 0xFFFFFFFFu))
                {
                    return athena_detail_paint_fail(frame,
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
                }
                memcpy(&source, sources.data + (size_t)resource.source_index *
                    sizeof(source), sizeof(source));
                if (source.kind != ATHENA_SOURCE_KIND_RESOURCE)
                {
                    return athena_detail_paint_fail(frame,
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
                }
            }
        }
        next_command = (uint16_t)end;
    }
    if (next_command != frame->commands.count)
    {
        return athena_detail_paint_fail(frame,
            (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)package;
    (void)expected;
    (void)frame;
    (void)zoom_percent;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_paint_open(const athena_package_t* package,
    const athena_layout_profile_t* expected, athena_paint_frame_t* frame)
    ATHENA_NOEXCEPT
{
    return athena_detail_paint_open(package, expected, frame, 0u);
}

athena_status_t athena_paint_open_zoom(const athena_package_t* package,
    const athena_layout_profile_t* expected, const athena_zoom_config_t* zoom,
    athena_paint_frame_t* frame) ATHENA_NOEXCEPT
{
#if ATHENA_ZOOM_ENABLED && ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if ((zoom == 0) || (zoom->struct_version != ATHENA_ZOOM_CONFIG_VERSION) ||
        (zoom->enabled > 1u) || (zoom->percent < ATHENA_ZOOM_MIN_PERCENT) ||
        (zoom->percent > ATHENA_ZOOM_MAX_PERCENT) || (zoom->reserved[0] != 0u) ||
        (zoom->reserved[1] != 0u) || (zoom->reserved[2] != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    return athena_detail_paint_open(package, expected, frame,
        zoom->enabled != 0u ? zoom->percent : 100u);
#else
    (void)package;
    (void)expected;
    (void)zoom;
    (void)frame;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

uint8_t athena_paint_command(const athena_paint_frame_t* frame,
    uint16_t command_index, athena_paint_command_t* command) ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if ((command == 0) || !athena_detail_paint_valid(frame) ||
        (command_index >= frame->commands.count))
    {
        return 0u;
    }
    memcpy(command, frame->commands.data + (size_t)command_index * sizeof(*command),
        sizeof(*command));
    return 1u;
#else
    (void)frame;
    (void)command_index;
    (void)command;
    return 0u;
#endif
}

uint8_t athena_paint_batch(const athena_paint_frame_t* frame,
    uint16_t batch_index, athena_paint_batch_t* batch) ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if ((batch == 0) || !athena_detail_paint_valid(frame) ||
        (batch_index >= frame->batches.count))
    {
        return 0u;
    }
    memcpy(batch, frame->batches.data + (size_t)batch_index * sizeof(*batch),
        sizeof(*batch));
    return 1u;
#else
    (void)frame;
    (void)batch_index;
    (void)batch;
    return 0u;
#endif
}

athena_status_t athena_paint_commands(const athena_paint_frame_t* frame,
    uint16_t batch_index, athena_package_section_view_t* commands)
    ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if ((commands == 0) || !athena_detail_paint_valid(frame) ||
        (batch_index >= frame->batches.count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_paint_batch_t batch;
    memcpy(&batch, frame->batches.data + (size_t)batch_index * sizeof(batch),
        sizeof(batch));
    *commands = frame->commands;
    commands->data += (size_t)batch.first_command * sizeof(athena_paint_command_t);
    commands->count = batch.command_count;
    commands->size = (uint32_t)batch.command_count * sizeof(athena_paint_command_t);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)frame;
    (void)batch_index;
    (void)commands;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_paint_glyphs(const athena_paint_frame_t* frame,
    uint16_t command_index, athena_package_section_view_t* glyphs)
    ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if ((glyphs == 0) || !athena_detail_paint_valid(frame) ||
        (command_index >= frame->commands.count))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_paint_command_t command;
    memcpy(&command, frame->commands.data + (size_t)command_index * sizeof(command),
        sizeof(command));
    if (command.kind != ATHENA_PAINT_TEXT)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    return athena_layout_glyphs(&frame->layout, command.source_index, glyphs);
#else
    (void)frame;
    (void)command_index;
    (void)glyphs;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

uint8_t athena_paint_clip(const athena_paint_frame_t* frame,
    uint16_t clip_index, athena_paint_clip_t* clip) ATHENA_NOEXCEPT
{
#if ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
    if ((clip == 0) || !athena_detail_paint_valid(frame) ||
        (clip_index >= frame->clips.count))
    {
        return 0u;
    }
    memcpy(clip, frame->clips.data + (size_t)clip_index * sizeof(*clip), sizeof(*clip));
    return 1u;
#else
    (void)frame;
    (void)clip_index;
    (void)clip;
    return 0u;
#endif
}

/* ======================== END SECTION 32 ================================== */

/* ========================================================================== */
/* SECTION 33 — REFERENCE OFFSCREEN RENDERING IMPLEMENTATION                  */
/*                                                                            */
/* Portable RGBA8 rasterization. Caller owns every byte and native lifetime.   */
/* ========================================================================== */

#if (ATHENA_BACKEND_REFERENCE_ENABLED || ATHENA_BACKEND_D3D11_ENABLED) && \
    ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
/* Custom 5x7 fallback glyphs. Bit 4 is the leftmost pixel in each row. */
static const uint8_t athena_detail_font5x7[53][7] = {
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C},
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E},
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    {0x07,0x02,0x02,0x02,0x12,0x12,0x0C},
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
    {0x11,0x11,0x11,0x15,0x15,0x15,0x0A},
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
    {0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F},
    {0x10,0x10,0x1E,0x11,0x11,0x11,0x1E},
    {0x00,0x00,0x0E,0x10,0x10,0x11,0x0E},
    {0x01,0x01,0x0F,0x11,0x11,0x11,0x0F},
    {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0F},
    {0x06,0x09,0x08,0x1C,0x08,0x08,0x08},
    {0x00,0x0F,0x11,0x11,0x0F,0x01,0x0E},
    {0x10,0x10,0x1E,0x11,0x11,0x11,0x11},
    {0x04,0x00,0x0C,0x04,0x04,0x04,0x0E},
    {0x02,0x00,0x06,0x02,0x02,0x12,0x0C},
    {0x10,0x10,0x12,0x14,0x18,0x14,0x12},
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x0E},
    {0x00,0x00,0x1A,0x15,0x15,0x15,0x15},
    {0x00,0x00,0x1E,0x11,0x11,0x11,0x11},
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E},
    {0x00,0x1E,0x11,0x11,0x1E,0x10,0x10},
    {0x00,0x0F,0x11,0x11,0x0F,0x01,0x01},
    {0x00,0x00,0x16,0x19,0x10,0x10,0x10},
    {0x00,0x00,0x0F,0x10,0x0E,0x01,0x1E},
    {0x08,0x08,0x1C,0x08,0x08,0x09,0x06},
    {0x00,0x00,0x11,0x11,0x11,0x13,0x0D},
    {0x00,0x00,0x11,0x11,0x11,0x0A,0x04},
    {0x00,0x00,0x11,0x11,0x15,0x15,0x0A},
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11},
    {0x00,0x00,0x11,0x11,0x0F,0x01,0x0E},
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}
};

static const uint8_t athena_detail_font_fallback[7] =
    {0x1F,0x11,0x11,0x11,0x11,0x11,0x1F};

static const uint8_t* athena_detail_render_glyph(uint32_t codepoint)
    ATHENA_NOEXCEPT
{
    if (codepoint == 46u) return athena_detail_font5x7[0];
    if ((codepoint >= 65u) && (codepoint <= 90u))
    {
        return athena_detail_font5x7[codepoint - 64u];
    }
    if ((codepoint >= 97u) && (codepoint <= 122u))
    {
        return athena_detail_font5x7[codepoint - 70u];
    }
    return athena_detail_font_fallback;
}
#endif

#if (ATHENA_BACKEND_REFERENCE_ENABLED || ATHENA_BACKEND_D3D11_ENABLED) && \
    ATHENA_PAINT_ENABLED && ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && \
    ATHENA_PACKAGE_LOADER_ENABLED
static void athena_detail_render_zoom(const athena_paint_frame_t* frame,
    uint16_t* numerator, uint16_t* denominator) ATHENA_NOEXCEPT
{
    *numerator = 1u;
    *denominator = 1u;
    if ((frame->flags & ATHENA_PAINT_FRAME_ZOOMED) == 0u) return;
#if ATHENA_ZOOM_ENABLED
    if (!athena_detail_zoom_ratio(frame->reserved, numerator, denominator))
#endif
    {
        *numerator = frame->reserved;
        *denominator = 100u;
    }
}

static float athena_detail_render_snap(float value) ATHENA_NOEXCEPT
{
    if (value >= 65535.0f) return 65535.0f;
    if (value <= -32768.0f) return -32768.0f;
    return value < 0.0f ? (float)(int16_t)(value - 0.5f) :
        (float)(uint16_t)(value + 0.5f);
}

static void athena_detail_render_zoom_rect(const athena_paint_frame_t* frame,
    float* x, float* y, float* width, float* height) ATHENA_NOEXCEPT
{
    if ((frame->flags & ATHENA_PAINT_FRAME_ZOOMED) == 0u) return;
    uint16_t numerator;
    uint16_t denominator;
    athena_detail_render_zoom(frame, &numerator, &denominator);
    const float scale = (float)numerator / (float)denominator;
    const float right = athena_detail_render_snap((*x + *width) * scale);
    const float bottom = athena_detail_render_snap((*y + *height) * scale);
    *x = athena_detail_render_snap(*x * scale);
    *y = athena_detail_render_snap(*y * scale);
    *width = right - *x;
    *height = bottom - *y;
}

static uint8_t athena_detail_render_target_matches(const athena_paint_frame_t* frame,
    const athena_render_target_t* target, uint8_t runtime_flags) ATHENA_NOEXCEPT
{
    uint16_t width = frame->layout.profile.viewport_width;
    uint16_t height = frame->layout.profile.viewport_height;
    if ((frame->flags & ATHENA_PAINT_FRAME_ZOOMED) != 0u)
    {
#if ATHENA_ZOOM_ENABLED
        athena_package_section_view_t profile;
        if (athena_detail_zoom_section(frame->layout.package, frame->reserved,
                ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE,
                (uint16_t)sizeof(athena_layout_profile_t), &profile,
                &width, &height) != ATHENA_STATUS_SUCCESS)
        {
            return 0u;
        }
#else
        return 0u;
#endif
    }
    const uint16_t zoomed = (uint16_t)(target->flags & ATHENA_RENDER_TARGET_ZOOMED);
    return (target->width == width) && (target->height == height) &&
        (((frame->flags & ATHENA_PAINT_FRAME_ZOOMED) == 0u) ? (zoomed == 0u) :
         ((zoomed != 0u) && ((runtime_flags & ATHENA_RENDER_RUNTIME_ZOOM) != 0u)));
}

static athena_status_t athena_detail_image_color(const athena_package_t* package,
    uint16_t resource_index, uint8_t runtime_flags, uint32_t* color,
    const uint8_t** rgba) ATHENA_NOEXCEPT
{
    athena_resource_record_t resource;
    athena_resource_data_view_t data;
    if (!athena_resource_find(package, resource_index, &resource) ||
        (athena_resource_data(package, &resource, &data) != ATHENA_STATUS_SUCCESS))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    if (data.size == 4u)
    {
        *rgba = data.data;
        *color = ((uint32_t)data.data[0] << 24u) | ((uint32_t)data.data[1] << 16u) |
            ((uint32_t)data.data[2] << 8u) | data.data[3];
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
#if ATHENA_BMP_ENABLED
    if ((runtime_flags & ATHENA_RENDER_RUNTIME_BMP) == 0u)
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }
    {
        if (data.size != 58u)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        const uint8_t* bytes = data.data;
        const uint8_t valid = (bytes[0] == (uint8_t)'B') &&
            (bytes[1] == (uint8_t)'M') && (bytes[2] == 58u) &&
            (bytes[3] == 0u) && (bytes[4] == 0u) && (bytes[5] == 0u) &&
            (bytes[6] == 0u) && (bytes[7] == 0u) && (bytes[8] == 0u) &&
            (bytes[9] == 0u) && (bytes[10] == 54u) && (bytes[11] == 0u) &&
            (bytes[12] == 0u) && (bytes[13] == 0u) && (bytes[14] == 40u) &&
            (bytes[15] == 0u) && (bytes[16] == 0u) && (bytes[17] == 0u) &&
            (bytes[18] == 1u) && (bytes[19] == 0u) && (bytes[20] == 0u) &&
            (bytes[21] == 0u) && (bytes[22] == 1u) && (bytes[23] == 0u) &&
            (bytes[24] == 0u) && (bytes[25] == 0u) && (bytes[26] == 1u) &&
            (bytes[27] == 0u) && (bytes[28] == 24u) && (bytes[29] == 0u);
        if (!valid)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        for (uint16_t index = 30u; index < 34u; ++index)
        {
            if (bytes[index] != 0u)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (((bytes[34] != 0u) && (bytes[34] != 4u)) || (bytes[35] != 0u) ||
            (bytes[36] != 0u) || (bytes[37] != 0u))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        for (uint16_t index = 38u; index < 54u; ++index)
        {
            if (bytes[index] != 0u)
            {
                return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (bytes[57] != 0u)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        *rgba = 0;
        *color = ((uint32_t)bytes[56] << 24u) | ((uint32_t)bytes[55] << 16u) |
            ((uint32_t)bytes[54] << 8u) | 255u;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
#else
    (void)runtime_flags;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

#if ATHENA_BACKEND_REFERENCE_ENABLED
struct athena_detail_reference_state
{
    athena_render_config_t config;
    athena_render_target_t* active_target;
};

static uint8_t athena_detail_reference_valid(const athena_render_context_t* context)
    ATHENA_NOEXCEPT
{
    return (context != 0) && (context->struct_size == sizeof(athena_render_context_t)) &&
        (context->struct_version == ATHENA_RENDER_CONFIG_VERSION) &&
        (context->backend == ATHENA_RENDER_BACKEND_REFERENCE) &&
        (context->flags == 0u) && (context->reserved == 0u) && (context->state != 0);
}

static uint16_t athena_detail_raster_floor(float value, uint16_t limit)
    ATHENA_NOEXCEPT
{
    if (value <= 0.0f) return 0u;
    if (value >= (float)limit) return limit;
    return (uint16_t)value;
}

static uint16_t athena_detail_raster_ceil(float value, uint16_t limit)
    ATHENA_NOEXCEPT
{
    const uint16_t floor_value = athena_detail_raster_floor(value, limit);
    return ((floor_value < limit) && ((float)floor_value < value)) ?
        (uint16_t)(floor_value + 1u) : floor_value;
}

static uint8_t athena_detail_render_channel(uint8_t source, uint8_t destination,
    uint8_t alpha) ATHENA_NOEXCEPT
{
    return (uint8_t)(((uint16_t)source * alpha +
        (uint16_t)destination * (uint16_t)(255u - alpha) + 127u) / 255u);
}

static uint8_t athena_detail_render_tint_channel(uint8_t source, uint8_t tint)
    ATHENA_NOEXCEPT
{
    return (uint8_t)(((uint16_t)source * tint + 127u) / 255u);
}

static uint32_t athena_detail_render_tint(uint32_t source, uint32_t tint)
    ATHENA_NOEXCEPT
{
    return ((uint32_t)athena_detail_render_tint_channel(
        (uint8_t)(source >> 24u), (uint8_t)(tint >> 24u)) << 24u) |
        ((uint32_t)athena_detail_render_tint_channel(
        (uint8_t)(source >> 16u), (uint8_t)(tint >> 16u)) << 16u) |
        ((uint32_t)athena_detail_render_tint_channel(
        (uint8_t)(source >> 8u), (uint8_t)(tint >> 8u)) << 8u) |
        athena_detail_render_tint_channel((uint8_t)source, (uint8_t)tint);
}

static void athena_detail_render_pixel(athena_render_target_t* target,
    uint16_t x, uint16_t y, uint32_t color) ATHENA_NOEXCEPT
{
    if ((x >= target->width) || (y >= target->height))
    {
        return;
    }
    uint8_t* pixel = target->pixels + (size_t)y * target->stride_bytes + (size_t)x * 4u;
    const uint8_t alpha = (uint8_t)color;
    if (alpha == 0u)
    {
        return;
    }
    if (alpha == 255u)
    {
        pixel[0] = (uint8_t)(color >> 24u);
        pixel[1] = (uint8_t)(color >> 16u);
        pixel[2] = (uint8_t)(color >> 8u);
        pixel[3] = 255u;
        return;
    }
    pixel[0] = athena_detail_render_channel((uint8_t)(color >> 24u), pixel[0], alpha);
    pixel[1] = athena_detail_render_channel((uint8_t)(color >> 16u), pixel[1], alpha);
    pixel[2] = athena_detail_render_channel((uint8_t)(color >> 8u), pixel[2], alpha);
    pixel[3] = athena_detail_render_channel(255u, pixel[3], alpha);
}

static void athena_detail_render_fill(athena_render_target_t* target,
    float x, float y, float width, float height, uint32_t color,
    const athena_paint_clip_t* clip) ATHENA_NOEXCEPT
{
    float left = x;
    float top = y;
    float right = x + width;
    float bottom = y + height;
    if (clip != 0)
    {
        left = left > clip->x ? left : clip->x;
        top = top > clip->y ? top : clip->y;
        right = right < clip->x + clip->width ? right : clip->x + clip->width;
        bottom = bottom < clip->y + clip->height ? bottom : clip->y + clip->height;
    }
    const uint16_t x0 = athena_detail_raster_floor(left, target->width);
    const uint16_t y0 = athena_detail_raster_floor(top, target->height);
    const uint16_t x1 = athena_detail_raster_ceil(right, target->width);
    const uint16_t y1 = athena_detail_raster_ceil(bottom, target->height);
    for (uint16_t py = y0; py < y1; ++py)
    {
        for (uint16_t px = x0; px < x1; ++px)
        {
            athena_detail_render_pixel(target, px, py, color);
        }
    }
}

static athena_status_t athena_detail_render_text(athena_render_context_t* context,
    const athena_paint_frame_t* frame, uint16_t command_index,
    const athena_paint_command_t* command, const athena_paint_clip_t* clip,
    athena_render_target_t* target, uint8_t* has_geometry) ATHENA_NOEXCEPT
{
    (void)context;
    athena_package_section_view_t glyphs;
    const athena_status_t status = athena_paint_glyphs(frame, command_index, &glyphs);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    for (uint16_t index = 0u; index < glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (glyph.codepoint == 32u)
        {
            continue;
        }
        *has_geometry = 1u;
        const uint8_t* rows = athena_detail_render_glyph(glyph.codepoint);
        for (uint16_t row = 0u; row < 7u; ++row)
        {
            for (uint16_t column = 0u; column < 5u; ++column)
            {
                if ((rows[row] & (uint8_t)(1u << (4u - column))) != 0u)
                {
                    float x = glyph.x + (float)(column * 2u);
                    float y = glyph.y + (float)(row * 2u);
                    float width = 2.0f;
                    float height = 2.0f;
                    athena_detail_render_zoom_rect(frame, &x, &y, &width, &height);
                    athena_detail_render_fill(target, x, y, width, height,
                        command->color, clip);
                }
            }
        }
    }
    return ATHENA_STATUS_SUCCESS;
}
#endif
#endif

#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
#include <d3d11.h>
#include <dxgiformat.h>

/* ATHENA GENERATED D3D11 SHADERS BEGIN */
/* Original HLSL (shared vertex/pixel program):
struct AthenaVertex
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
    uint color : COLOR0;
};

struct AthenaFragment
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    nointerpolation uint color : COLOR0;
};

cbuffer AthenaViewport : register(b0)
{
    float2 viewport_size : packoffset(c0.x);
    float2 viewport_inv : packoffset(c0.z);
};

cbuffer AthenaMode : register(b1)
{
    uint mode : packoffset(c0.x);
    uint3 mode_padding : packoffset(c0.y);
};

Texture2D source_texture : register(t0);
SamplerState source_sampler : register(s0);

AthenaFragment athena_vs(AthenaVertex input)
{
    AthenaFragment output;
    output.position = float4(
        input.position.x * viewport_inv.x - 1.0f,
        1.0f - input.position.y * viewport_inv.y,
        0.0f,
        1.0f);
    output.uv = input.uv;
    output.color = input.color;
    return output;
}

float4 athena_ps(AthenaFragment input) : SV_Target
{
    const float4 source = source_texture.Sample(source_sampler, input.uv);
    const uint packed_color = input.color;
    const float4 tint = float4(
        ((packed_color >> 24u) & 255u) / 255.0f,
        ((packed_color >> 16u) & 255u) / 255.0f,
        ((packed_color >> 8u) & 255u) / 255.0f,
        (packed_color & 255u) / 255.0f);
    if (mode == 2u)
    {
        return float4(1.0f, 1.0f, 1.0f, source.r) * tint;
    }
    return source * tint;
}

Compiler: fxc 10.0.26100.0 x64, /nologo /O3 /WX.
VS: /T vs_4_0 /E athena_vs. PS: /T ps_4_0 /E athena_ps.
Source: tools/shaders/athena_render.hlsl
Source SHA-256: 8ec78df12fd84825e925297fc0c27aeb853d86d9ea54335f3f8d49c0b5c3ded8
VS SHA-256: 88b0e48c918b51a7f87cc7c9a7eaa4d2b21ae7468cdad507983f9a39c5afe320.
PS SHA-256: a0cf1dbc0995a528b6eff1d3bc0ef180d9626e25932fae143273b15c11d9a509.
Generator: tools/embed_d3d_shaders.py. */
static const uint8_t athena_detail_d3d_vs[916] = {
    0x44, 0x58, 0x42, 0x43, 0x0F, 0x22, 0x3B, 0xDA, 0x59, 0x6B, 0xB5, 0x61,
    0xFC, 0xC8, 0xA2, 0xC2, 0x0F, 0x7C, 0x75, 0x56, 0x01, 0x00, 0x00, 0x00,
    0x94, 0x03, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00,
    0x28, 0x01, 0x00, 0x00, 0x98, 0x01, 0x00, 0x00, 0x0C, 0x02, 0x00, 0x00,
    0x18, 0x03, 0x00, 0x00, 0x52, 0x44, 0x45, 0x46, 0xEC, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x4C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x1C, 0x00, 0x00, 0x00, 0x00, 0x04, 0xFE, 0xFF, 0x00, 0x81, 0x04, 0x00,
    0xC1, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x41, 0x74, 0x68, 0x65, 0x6E, 0x61, 0x56, 0x69, 0x65, 0x77, 0x70, 0x6F,
    0x72, 0x74, 0x00, 0xAB, 0x3C, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x64, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x94, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA4, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xB4, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0xA4, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x76, 0x69, 0x65, 0x77, 0x70, 0x6F, 0x72, 0x74,
    0x5F, 0x73, 0x69, 0x7A, 0x65, 0x00, 0xAB, 0xAB, 0x01, 0x00, 0x03, 0x00,
    0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x76, 0x69, 0x65, 0x77, 0x70, 0x6F, 0x72, 0x74, 0x5F, 0x69, 0x6E, 0x76,
    0x00, 0x4D, 0x69, 0x63, 0x72, 0x6F, 0x73, 0x6F, 0x66, 0x74, 0x20, 0x28,
    0x52, 0x29, 0x20, 0x48, 0x4C, 0x53, 0x4C, 0x20, 0x53, 0x68, 0x61, 0x64,
    0x65, 0x72, 0x20, 0x43, 0x6F, 0x6D, 0x70, 0x69, 0x6C, 0x65, 0x72, 0x20,
    0x31, 0x30, 0x2E, 0x31, 0x00, 0xAB, 0xAB, 0xAB, 0x49, 0x53, 0x47, 0x4E,
    0x68, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
    0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0x00,
    0x59, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0x00,
    0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00,
    0x50, 0x4F, 0x53, 0x49, 0x54, 0x49, 0x4F, 0x4E, 0x00, 0x54, 0x45, 0x58,
    0x43, 0x4F, 0x4F, 0x52, 0x44, 0x00, 0x43, 0x4F, 0x4C, 0x4F, 0x52, 0x00,
    0x4F, 0x53, 0x47, 0x4E, 0x6C, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0F, 0x00, 0x00, 0x00, 0x5C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x03, 0x0C, 0x00, 0x00, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x01, 0x0E, 0x00, 0x00, 0x53, 0x56, 0x5F, 0x50, 0x4F, 0x53, 0x49, 0x54,
    0x49, 0x4F, 0x4E, 0x00, 0x54, 0x45, 0x58, 0x43, 0x4F, 0x4F, 0x52, 0x44,
    0x00, 0x43, 0x4F, 0x4C, 0x4F, 0x52, 0x00, 0xAB, 0x53, 0x48, 0x44, 0x52,
    0x04, 0x01, 0x00, 0x00, 0x40, 0x00, 0x01, 0x00, 0x41, 0x00, 0x00, 0x00,
    0x59, 0x00, 0x00, 0x04, 0x46, 0x8E, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x5F, 0x00, 0x00, 0x03, 0x32, 0x10, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x5F, 0x00, 0x00, 0x03, 0x32, 0x10, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x5F, 0x00, 0x00, 0x03, 0x12, 0x10, 0x10, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x67, 0x00, 0x00, 0x04, 0xF2, 0x20, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x03,
    0x32, 0x20, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x03,
    0x12, 0x20, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x0A,
    0x12, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0A, 0x10, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x2A, 0x80, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x40, 0x00, 0x00, 0x00, 0x00, 0x80, 0xBF,
    0x32, 0x00, 0x00, 0x0B, 0x22, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x1A, 0x10, 0x10, 0x80, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x3A, 0x80, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x40, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x36, 0x00, 0x00, 0x08,
    0xC2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x40, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x3F, 0x36, 0x00, 0x00, 0x05, 0x32, 0x20, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x46, 0x10, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x36, 0x00, 0x00, 0x05, 0x12, 0x20, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x0A, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x3E, 0x00, 0x00, 0x01,
    0x53, 0x54, 0x41, 0x54, 0x74, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};
static const uint8_t athena_detail_d3d_ps[1268] = {
    0x44, 0x58, 0x42, 0x43, 0xDF, 0x98, 0x60, 0xA0, 0x25, 0xD5, 0xAE, 0x19,
    0x4B, 0xAF, 0x93, 0xB0, 0xF4, 0x1C, 0x9F, 0xC8, 0x01, 0x00, 0x00, 0x00,
    0xF4, 0x04, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00,
    0x8C, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x34, 0x02, 0x00, 0x00,
    0x78, 0x04, 0x00, 0x00, 0x52, 0x44, 0x45, 0x46, 0x50, 0x01, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0xA8, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x1C, 0x00, 0x00, 0x00, 0x00, 0x04, 0xFF, 0xFF, 0x00, 0x81, 0x04, 0x00,
    0x28, 0x01, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x8B, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
    0x04, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x0D, 0x00, 0x00, 0x00, 0x9A, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x73, 0x6F, 0x75, 0x72, 0x63, 0x65, 0x5F, 0x73,
    0x61, 0x6D, 0x70, 0x6C, 0x65, 0x72, 0x00, 0x73, 0x6F, 0x75, 0x72, 0x63,
    0x65, 0x5F, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x00, 0x41, 0x74,
    0x68, 0x65, 0x6E, 0x61, 0x4D, 0x6F, 0x64, 0x65, 0x00, 0xAB, 0xAB, 0xAB,
    0x9A, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x08, 0x01, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x18, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x6D, 0x6F, 0x64, 0x65, 0x00, 0xAB, 0xAB, 0xAB, 0x00, 0x00, 0x13, 0x00,
    0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x6D, 0x6F, 0x64, 0x65, 0x5F, 0x70, 0x61, 0x64, 0x64, 0x69, 0x6E, 0x67,
    0x00, 0xAB, 0xAB, 0xAB, 0x01, 0x00, 0x13, 0x00, 0x01, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4D, 0x69, 0x63, 0x72,
    0x6F, 0x73, 0x6F, 0x66, 0x74, 0x20, 0x28, 0x52, 0x29, 0x20, 0x48, 0x4C,
    0x53, 0x4C, 0x20, 0x53, 0x68, 0x61, 0x64, 0x65, 0x72, 0x20, 0x43, 0x6F,
    0x6D, 0x70, 0x69, 0x6C, 0x65, 0x72, 0x20, 0x31, 0x30, 0x2E, 0x31, 0x00,
    0x49, 0x53, 0x47, 0x4E, 0x6C, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0F, 0x00, 0x00, 0x00, 0x5C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x03, 0x03, 0x00, 0x00, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x01, 0x01, 0x00, 0x00, 0x53, 0x56, 0x5F, 0x50, 0x4F, 0x53, 0x49, 0x54,
    0x49, 0x4F, 0x4E, 0x00, 0x54, 0x45, 0x58, 0x43, 0x4F, 0x4F, 0x52, 0x44,
    0x00, 0x43, 0x4F, 0x4C, 0x4F, 0x52, 0x00, 0xAB, 0x4F, 0x53, 0x47, 0x4E,
    0x2C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
    0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00,
    0x53, 0x56, 0x5F, 0x54, 0x61, 0x72, 0x67, 0x65, 0x74, 0x00, 0xAB, 0xAB,
    0x53, 0x48, 0x44, 0x52, 0x3C, 0x02, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
    0x8F, 0x00, 0x00, 0x00, 0x59, 0x00, 0x00, 0x04, 0x46, 0x8E, 0x20, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x5A, 0x00, 0x00, 0x03,
    0x00, 0x60, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x58, 0x18, 0x00, 0x04,
    0x00, 0x70, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x55, 0x00, 0x00,
    0x62, 0x10, 0x00, 0x03, 0x32, 0x10, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x62, 0x08, 0x00, 0x03, 0x12, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x65, 0x00, 0x00, 0x03, 0xF2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x68, 0x00, 0x00, 0x02, 0x03, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x09,
    0xF2, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x10, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x46, 0x7E, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x00, 0x00, 0x07,
    0x12, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0A, 0x10, 0x10, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x01, 0x40, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
    0x55, 0x00, 0x00, 0x07, 0x22, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x0A, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x40, 0x00, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x55, 0x00, 0x00, 0x07, 0x42, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x0A, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x01, 0x40, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x56, 0x00, 0x00, 0x05,
    0x12, 0x00, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x0A, 0x32, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x96, 0x05, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x02, 0x40, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x56, 0x00, 0x00, 0x05,
    0x62, 0x00, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x06, 0x01, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x07, 0x12, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x0A, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x01, 0x40, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x56, 0x00, 0x00, 0x05,
    0x12, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x07, 0x82, 0x00, 0x10, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x40, 0x00, 0x00, 0x81, 0x80, 0x80, 0x3B, 0x20, 0x00, 0x00, 0x08,
    0x12, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x40, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x0A, 0x80, 0x20, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x04, 0x03, 0x0A, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x05, 0x12, 0x00, 0x10, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x01, 0x40, 0x00, 0x00, 0x81, 0x80, 0x80, 0x3B,
    0x36, 0x00, 0x00, 0x05, 0x82, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x0A, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x07,
    0xF2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x0E, 0x10, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x06, 0x0C, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x3E, 0x00, 0x00, 0x01, 0x15, 0x00, 0x00, 0x01, 0x38, 0x00, 0x00, 0x07,
    0x72, 0x00, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x46, 0x02, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x46, 0x02, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x36, 0x00, 0x00, 0x05, 0x12, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x40, 0x00, 0x00, 0x81, 0x80, 0x80, 0x3B, 0x38, 0x00, 0x00, 0x07,
    0xF2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x0C, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x46, 0x0E, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x3E, 0x00, 0x00, 0x01, 0x53, 0x54, 0x41, 0x54, 0x74, 0x00, 0x00, 0x00,
    0x15, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x05, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
/* ATHENA GENERATED D3D11 SHADERS END */
#endif

#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
struct athena_detail_d3d_vertex
{
    float x;
    float y;
    float u;
    float v;
    uint32_t color;
    uint32_t reserved;
};
ATHENA_STATIC_ASSERT(sizeof(athena_detail_d3d_vertex) == 24u,
    "D3D11 vertex stride must remain 24 bytes");

struct athena_detail_d3d_state
{
    athena_render_config_t config;
    athena_render_target_t* active_target;
    ID3D11Device* device;
    ID3D11DeviceContext* device_context;
    ID3D11InputLayout* input_layout;
    ID3D11VertexShader* vertex_shader;
    ID3D11PixelShader* pixel_shader;
    ID3D11Buffer* vertex_buffer;
    ID3D11Buffer* viewport_buffer;
    ID3D11Buffer* mode_buffer;
    ID3D11RasterizerState* rasterizer;
    ID3D11BlendState* blend;
    ID3D11SamplerState* sampler;
    ID3D11Texture2D* white_texture;
    ID3D11ShaderResourceView* white_view;
    ID3D11Texture2D* glyph_texture;
    ID3D11ShaderResourceView* glyph_view;
    ID3D11Texture2D* image_textures[16];
    ID3D11ShaderResourceView* image_views[16];
    uint16_t image_resources[16];
    uint16_t image_count;
    uint8_t initialized;
    uint8_t reserved;
    HMODULE d3d_module;
    void* scratch;
    uint32_t scratch_bytes;
    uint32_t storage_bytes;
};

static void athena_detail_d3d_free(athena_detail_d3d_state* state)
    ATHENA_NOEXCEPT
{
    for (uint16_t index = 0u; index < 16u; ++index)
    {
        if (state->image_views[index] != 0) state->image_views[index]->Release();
        if (state->image_textures[index] != 0) state->image_textures[index]->Release();
        state->image_views[index] = 0;
        state->image_textures[index] = 0;
        state->image_resources[index] = 0u;
    }
    state->image_count = 0u;
    if (state->glyph_view != 0) state->glyph_view->Release();
    if (state->glyph_texture != 0) state->glyph_texture->Release();
    if (state->white_view != 0) state->white_view->Release();
    if (state->white_texture != 0) state->white_texture->Release();
    if (state->sampler != 0) state->sampler->Release();
    if (state->blend != 0) state->blend->Release();
    if (state->rasterizer != 0) state->rasterizer->Release();
    if (state->mode_buffer != 0) state->mode_buffer->Release();
    if (state->viewport_buffer != 0) state->viewport_buffer->Release();
    if (state->vertex_buffer != 0) state->vertex_buffer->Release();
    if (state->pixel_shader != 0) state->pixel_shader->Release();
    if (state->vertex_shader != 0) state->vertex_shader->Release();
    if (state->input_layout != 0) state->input_layout->Release();
    if (state->device_context != 0) state->device_context->Release();
    if (state->device != 0) state->device->Release();
    if (state->d3d_module != 0) FreeLibrary(state->d3d_module);
    state->glyph_view = 0;
    state->glyph_texture = 0;
    state->white_view = 0;
    state->white_texture = 0;
    state->sampler = 0;
    state->blend = 0;
    state->rasterizer = 0;
    state->mode_buffer = 0;
    state->viewport_buffer = 0;
    state->vertex_buffer = 0;
    state->pixel_shader = 0;
    state->vertex_shader = 0;
    state->input_layout = 0;
    state->device_context = 0;
    state->device = 0;
    state->d3d_module = 0;
    state->active_target = 0;
    state->initialized = 0u;
}

static athena_status_t athena_detail_d3d_layout(const athena_render_config_t* config,
    uint32_t* bytes) ATHENA_NOEXCEPT
{
    const uint32_t state_bytes = ((uint32_t)sizeof(athena_detail_d3d_state) + 63u) &
        ~63u;
    const uint32_t vertex_bytes = (uint32_t)config->max_vertices * 24u;
    if ((config->max_vertices == 0u) || (config->scratch_bytes < vertex_bytes) ||
        (config->scratch_bytes > 0xFFFFFFFFu - state_bytes))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    *bytes = state_bytes + config->scratch_bytes;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_d3d_device(athena_detail_d3d_state* state)
    ATHENA_NOEXCEPT
{
    if (state->config.native_device != 0)
    {
        state->device = (ID3D11Device*)state->config.native_device;
        state->device->AddRef();
    }
    else
    {
        state->d3d_module = LoadLibraryA("d3d11.dll");
        if (state->d3d_module == 0)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        PFN_D3D11_CREATE_DEVICE create_device =
            (PFN_D3D11_CREATE_DEVICE)GetProcAddress(state->d3d_module,
                "D3D11CreateDevice");
        if (create_device == 0)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        const D3D_FEATURE_LEVEL levels[2] =
            {D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
        const D3D_DRIVER_TYPE driver =
            (state->config.runtime_flags & ATHENA_RENDER_RUNTIME_FORCE_WARP) != 0u ?
            D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE;
        HRESULT hr = create_device(0, driver, 0, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            levels, 2u, D3D11_SDK_VERSION, &state->device, 0,
            &state->device_context);
        if (FAILED(hr) &&
            ((state->config.runtime_flags & ATHENA_RENDER_RUNTIME_ALLOW_WARP) != 0u) &&
            (driver != D3D_DRIVER_TYPE_WARP))
        {
            hr = create_device(0, D3D_DRIVER_TYPE_WARP, 0,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 2u, D3D11_SDK_VERSION,
                &state->device, 0, &state->device_context);
        }
        if (FAILED(hr))
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
    }
    if (state->config.native_device_context != 0)
    {
        state->device_context =
            (ID3D11DeviceContext*)state->config.native_device_context;
        state->device_context->AddRef();
    }
    else
    {
        state->device->GetImmediateContext(&state->device_context);
    }
    return (state->device_context != 0) ? (athena_status_t)ATHENA_STATUS_SUCCESS :
        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
}

static HRESULT athena_detail_d3d_buffer(ID3D11Device* device, uint32_t bytes,
    uint32_t bind, ID3D11Buffer** output) ATHENA_NOEXCEPT
{
    D3D11_BUFFER_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.ByteWidth = bytes;
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = bind;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    return device->CreateBuffer(&desc, 0, output);
}

static HRESULT athena_detail_d3d_texture(ID3D11Device* device, uint16_t width,
    uint16_t height, DXGI_FORMAT format, uint32_t bind, const uint8_t* bytes,
    uint32_t pitch, ID3D11Texture2D** texture, ID3D11ShaderResourceView** view)
    ATHENA_NOEXCEPT
{
    D3D11_TEXTURE2D_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1u;
    desc.ArraySize = 1u;
    desc.Format = format;
    desc.SampleDesc.Count = 1u;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = bind;
    D3D11_SUBRESOURCE_DATA initial;
    memset(&initial, 0, sizeof(initial));
    initial.pSysMem = bytes;
    initial.SysMemPitch = pitch;
    HRESULT hr = device->CreateTexture2D(&desc, bytes != 0 ? &initial : 0, texture);
    if (SUCCEEDED(hr) && (view != 0))
    {
        hr = device->CreateShaderResourceView(*texture, 0, view);
    }
    return hr;
}

static athena_status_t athena_detail_d3d_image(athena_detail_d3d_state* state,
    const athena_paint_frame_t* frame, uint16_t resource_index,
    ID3D11ShaderResourceView** view) ATHENA_NOEXCEPT
{
    for (uint16_t index = 0u; index < state->image_count; ++index)
    {
        if (state->image_resources[index] == resource_index)
        {
            *view = state->image_views[index];
            return (athena_status_t)ATHENA_STATUS_SUCCESS;
        }
    }
    if (state->image_count == 16u)
    {
        return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
    }
    uint32_t color;
    const uint8_t* rgba;
    const athena_status_t status = athena_detail_image_color(frame->layout.package,
        resource_index, state->config.runtime_flags, &color, &rgba);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    uint8_t decoded[4];
    if (rgba == 0)
    {
        decoded[0] = (uint8_t)(color >> 24u);
        decoded[1] = (uint8_t)(color >> 16u);
        decoded[2] = (uint8_t)(color >> 8u);
        decoded[3] = (uint8_t)color;
        rgba = decoded;
    }
    const uint16_t index = state->image_count;
    const HRESULT hr = athena_detail_d3d_texture(state->device, 1u, 1u,
        DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_BIND_SHADER_RESOURCE, rgba, 4u,
        &state->image_textures[index], &state->image_views[index]);
    if (FAILED(hr))
    {
        if (state->image_views[index] != 0) state->image_views[index]->Release();
        if (state->image_textures[index] != 0) state->image_textures[index]->Release();
        state->image_views[index] = 0;
        state->image_textures[index] = 0;
        return (athena_status_t)ATHENA_STATUS_IO_ERROR;
    }
    state->image_resources[index] = resource_index;
    ++state->image_count;
    *view = state->image_views[index];
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_d3d_init(athena_render_context_t* context,
    void* storage, uint32_t storage_bytes, const athena_render_config_t* config)
    ATHENA_NOEXCEPT
{
    athena_detail_d3d_state* state = (athena_detail_d3d_state*)storage;
    const uint32_t state_bytes = ((uint32_t)sizeof(*state) + 63u) & ~63u;
    state->config = *config;
    state->scratch = (uint8_t*)storage + state_bytes;
    state->scratch_bytes = config->scratch_bytes;
    state->storage_bytes = storage_bytes;
    athena_status_t status = athena_detail_d3d_device(state);
    HRESULT hr = S_OK;
    if (status == ATHENA_STATUS_SUCCESS)
    {
        hr = athena_detail_d3d_buffer(state->device, config->scratch_bytes,
            D3D11_BIND_VERTEX_BUFFER, &state->vertex_buffer);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        hr = athena_detail_d3d_buffer(state->device, 16u,
            D3D11_BIND_CONSTANT_BUFFER, &state->viewport_buffer);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        hr = athena_detail_d3d_buffer(state->device, 16u,
            D3D11_BIND_CONSTANT_BUFFER, &state->mode_buffer);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        hr = state->device->CreateVertexShader(athena_detail_d3d_vs,
            sizeof(athena_detail_d3d_vs), 0, &state->vertex_shader);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        hr = state->device->CreatePixelShader(athena_detail_d3d_ps,
            sizeof(athena_detail_d3d_ps), 0, &state->pixel_shader);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        D3D11_INPUT_ELEMENT_DESC elements[3] = {
            {"POSITION", 0u, DXGI_FORMAT_R32G32_FLOAT, 0u, 0u,
                D3D11_INPUT_PER_VERTEX_DATA, 0u},
            {"TEXCOORD", 0u, DXGI_FORMAT_R32G32_FLOAT, 0u, 8u,
                D3D11_INPUT_PER_VERTEX_DATA, 0u},
            {"COLOR", 0u, DXGI_FORMAT_R32_UINT, 0u, 16u,
                D3D11_INPUT_PER_VERTEX_DATA, 0u}
        };
        hr = state->device->CreateInputLayout(elements, 3u, athena_detail_d3d_vs,
            sizeof(athena_detail_d3d_vs), &state->input_layout);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        D3D11_RASTERIZER_DESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.FillMode = D3D11_FILL_SOLID;
        desc.CullMode = D3D11_CULL_NONE;
        desc.ScissorEnable = TRUE;
        desc.DepthClipEnable = FALSE;
        hr = state->device->CreateRasterizerState(&desc, &state->rasterizer);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        D3D11_BLEND_DESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.RenderTarget[0].BlendEnable = TRUE;
        desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        hr = state->device->CreateBlendState(&desc, &state->blend);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        D3D11_SAMPLER_DESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        hr = state->device->CreateSamplerState(&desc, &state->sampler);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        const uint8_t white[4] = {255u, 255u, 255u, 255u};
        hr = athena_detail_d3d_texture(state->device, 1u, 1u,
            DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_BIND_SHADER_RESOURCE, white, 4u,
            &state->white_texture, &state->white_view);
    }
    if (SUCCEEDED(hr) && (status == ATHENA_STATUS_SUCCESS))
    {
        uint8_t atlas[256u * 128u];
        memset(atlas, 0, sizeof(atlas));
        for (uint16_t codepoint = 0u; codepoint < 128u; ++codepoint)
        {
            if (codepoint == 32u) continue;
            const uint8_t* rows = codepoint == 127u ? athena_detail_font_fallback :
                athena_detail_render_glyph(codepoint);
            for (uint16_t row = 0u; row < 7u; ++row)
            {
                for (uint16_t column = 0u; column < 5u; ++column)
                {
                    if ((rows[row] & (uint8_t)(1u << (4u - column))) == 0u) continue;
                    for (uint16_t dy = 0u; dy < 2u; ++dy)
                    {
                        for (uint16_t dx = 0u; dx < 2u; ++dx)
                        {
                            const uint16_t x = (uint16_t)(codepoint % 16u) * 16u +
                                (uint16_t)(column * 2u) + dx;
                            const uint16_t y = (uint16_t)(codepoint / 16u) * 16u +
                                (uint16_t)(row * 2u) + dy;
                            atlas[(size_t)y * 256u + x] = 255u;
                        }
                    }
                }
            }
        }
        hr = athena_detail_d3d_texture(state->device, 256u, 128u,
            DXGI_FORMAT_R8_UNORM, D3D11_BIND_SHADER_RESOURCE, atlas, 256u,
            &state->glyph_texture, &state->glyph_view);
    }
    if ((status != ATHENA_STATUS_SUCCESS) || FAILED(hr))
    {
        athena_detail_d3d_free(state);
        memset(context, 0, sizeof(*context));
        return status != ATHENA_STATUS_SUCCESS ? status :
            (athena_status_t)ATHENA_STATUS_IO_ERROR;
    }
    state->initialized = 1u;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static uint8_t athena_detail_d3d_valid(const athena_render_context_t* context)
    ATHENA_NOEXCEPT
{
    return (context != 0) && (context->struct_size == sizeof(athena_render_context_t)) &&
        (context->struct_version == ATHENA_RENDER_CONFIG_VERSION) &&
        (context->backend == ATHENA_RENDER_BACKEND_D3D11) &&
        (context->flags == 0u) && (context->reserved == 0u) && (context->state != 0) &&
        (((athena_detail_d3d_state*)context->state)->initialized != 0u);
}

static void athena_detail_d3d_target_free(athena_render_target_t* target)
    ATHENA_NOEXCEPT
{
    if ((target->flags & ATHENA_RENDER_TARGET_INTERNAL_NATIVE) != 0u)
    {
        if (target->native_shader_resource_view != 0)
        {
            ((ID3D11ShaderResourceView*)target->native_shader_resource_view)->Release();
        }
        if (target->native_render_target_view != 0)
        {
            ((ID3D11RenderTargetView*)target->native_render_target_view)->Release();
        }
        if (target->native_texture != 0)
        {
            ((ID3D11Texture2D*)target->native_texture)->Release();
        }
    }
    target->native_texture = 0;
    target->native_render_target_view = 0;
    target->native_shader_resource_view = 0;
    target->flags = (uint16_t)(target->flags & (uint16_t)~ATHENA_RENDER_TARGET_INTERNAL_NATIVE);
}

static uint16_t athena_detail_d3d_floor(float value, uint16_t limit)
    ATHENA_NOEXCEPT
{
    if (value <= 0.0f) return 0u;
    if (value >= (float)limit) return limit;
    return (uint16_t)value;
}

static uint16_t athena_detail_d3d_ceil(float value, uint16_t limit)
    ATHENA_NOEXCEPT
{
    const uint16_t floor_value = athena_detail_d3d_floor(value, limit);
    return ((floor_value < limit) && ((float)floor_value < value)) ?
        (uint16_t)(floor_value + 1u) : floor_value;
}

static athena_status_t athena_detail_d3d_quad(athena_detail_d3d_state* state,
    uint16_t* count, float x, float y, float width, float height,
    float u0, float v0, float u1, float v1, uint32_t color) ATHENA_NOEXCEPT
{
    if ((uint32_t)*count + 6u > state->config.max_vertices)
    {
        return (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
    }
    athena_detail_d3d_vertex* vertices =
        (athena_detail_d3d_vertex*)state->scratch;
    const float x1 = x + width;
    const float y1 = y + height;
    const float positions[6][2] = {
        {x, y}, {x1, y}, {x, y1}, {x, y1}, {x1, y}, {x1, y1}
    };
    const float uv[6][2] = {
        {u0, v0}, {u1, v0}, {u0, v1}, {u0, v1}, {u1, v0}, {u1, v1}
    };
    for (uint16_t index = 0u; index < 6u; ++index)
    {
        athena_detail_d3d_vertex& vertex = vertices[*count + index];
        vertex.x = positions[index][0];
        vertex.y = positions[index][1];
        vertex.u = uv[index][0];
        vertex.v = uv[index][1];
        vertex.color = color;
        vertex.reserved = 0u;
    }
    *count = (uint16_t)(*count + 6u);
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_d3d_draw(athena_render_context_t* context,
    const athena_paint_frame_t* frame, athena_render_target_t* target,
    athena_render_stats_t* stats) ATHENA_NOEXCEPT
{
    if (!athena_detail_d3d_valid(context) || !athena_detail_paint_valid(frame) ||
        (target == 0) || (target->struct_size != sizeof(athena_render_target_t)) ||
        (target->struct_version != ATHENA_RENDER_TARGET_VERSION) ||
        !athena_detail_render_target_matches(frame, target,
            ((athena_detail_d3d_state*)context->state)->config.runtime_flags) ||
        ((target->flags & (uint16_t)~(ATHENA_RENDER_TARGET_NATIVE_BORROWED |
             ATHENA_RENDER_TARGET_INTERNAL_NATIVE | ATHENA_RENDER_TARGET_ZOOMED)) != 0u) ||
        ((target->pixels == 0) && (target->pixels_size != 0u)) ||
        ((target->native_texture != 0) && (target->native_render_target_view == 0)) ||
        ((target->native_shader_resource_view != 0) && (target->native_texture == 0)))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (target->pixels != 0)
    {
        if ((target->stride_bytes < (uint32_t)target->width * 4u) ||
            ((uint32_t)target->height > 0xFFFFFFFFu / target->stride_bytes) ||
            (target->pixels_size < target->stride_bytes * target->height))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
    }
    athena_detail_d3d_state* state = (athena_detail_d3d_state*)context->state;
    if ((state->active_target != 0) && (state->active_target != target))
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    if (((target->flags & ATHENA_RENDER_TARGET_INTERNAL_NATIVE) == 0u) &&
        ((target->native_texture != 0) || (target->native_render_target_view != 0) ||
         (target->native_shader_resource_view != 0)))
    {
        if ((state->config.runtime_flags & ATHENA_RENDER_RUNTIME_DIRECT_TARGET) == 0u)
        {
            return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        if ((target->flags & ATHENA_RENDER_TARGET_NATIVE_BORROWED) == 0u)
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
    }
    for (uint16_t index = 0u; index < frame->commands.count; ++index)
    {
        athena_paint_command_t command;
        if (!athena_paint_command(frame, index, &command))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        if (command.kind == ATHENA_PAINT_IMAGE)
        {
            ID3D11ShaderResourceView* view = 0;
            const athena_status_t status = athena_detail_d3d_image(state, frame,
                command.source_index, &view);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
        }
    }
    if (target->native_render_target_view == 0)
    {
        const HRESULT hr = athena_detail_d3d_texture(state->device, target->width,
            target->height, DXGI_FORMAT_R8G8B8A8_UNORM,
            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0u,
            (ID3D11Texture2D**)&target->native_texture,
            (ID3D11ShaderResourceView**)&target->native_shader_resource_view);
        target->flags = (uint16_t)(target->flags | ATHENA_RENDER_TARGET_INTERNAL_NATIVE);
        if (FAILED(hr))
        {
            athena_detail_d3d_target_free(target);
            return (athena_status_t)ATHENA_STATUS_IO_ERROR;
        }
        const HRESULT view_hr = state->device->CreateRenderTargetView(
            (ID3D11Texture2D*)target->native_texture, 0,
            (ID3D11RenderTargetView**)&target->native_render_target_view);
        if (FAILED(view_hr))
        {
            athena_detail_d3d_target_free(target);
            return (athena_status_t)ATHENA_STATUS_IO_ERROR;
        }
        target->flags = (uint16_t)(target->flags | ATHENA_RENDER_TARGET_INTERNAL_NATIVE);
    }
    const float clear[4] = {
        (float)(uint8_t)(state->config.clear_color >> 24u) / 255.0f,
        (float)(uint8_t)(state->config.clear_color >> 16u) / 255.0f,
        (float)(uint8_t)(state->config.clear_color >> 8u) / 255.0f,
        (float)(uint8_t)state->config.clear_color / 255.0f
    };
    ID3D11RenderTargetView* view =
        (ID3D11RenderTargetView*)target->native_render_target_view;
    state->device_context->OMSetRenderTargets(1u, &view, 0);
    state->device_context->ClearRenderTargetView(view, clear);
    const float viewport_data[4] = {(float)target->width, (float)target->height,
        2.0f / (float)target->width, 2.0f / (float)target->height};
    D3D11_MAPPED_SUBRESOURCE viewport_mapped;
    HRESULT viewport_hr = state->device_context->Map(state->viewport_buffer, 0u,
        D3D11_MAP_WRITE_DISCARD, 0u, &viewport_mapped);
    if (FAILED(viewport_hr))
    {
        athena_detail_d3d_target_free(target);
        return (athena_status_t)ATHENA_STATUS_IO_ERROR;
    }
    memcpy(viewport_mapped.pData, viewport_data, sizeof(viewport_data));
    state->device_context->Unmap(state->viewport_buffer, 0u);
    state->device_context->IASetInputLayout(state->input_layout);
    state->device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const uint32_t stride = 24u;
    const uint32_t offset = 0u;
    state->device_context->IASetVertexBuffers(0u, 1u, &state->vertex_buffer,
        &stride, &offset);
    state->device_context->VSSetShader(state->vertex_shader, 0, 0u);
    state->device_context->PSSetShader(state->pixel_shader, 0, 0u);
    state->device_context->VSSetConstantBuffers(0u, 1u, &state->viewport_buffer);
    state->device_context->PSSetConstantBuffers(0u, 1u, &state->viewport_buffer);
    state->device_context->PSSetConstantBuffers(1u, 1u, &state->mode_buffer);
    state->device_context->PSSetSamplers(0u, 1u, &state->sampler);
    const float blend_factor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    state->device_context->OMSetBlendState(state->blend, blend_factor, 0xFFFFFFFFu);
    state->device_context->RSSetState(state->rasterizer);
    const D3D11_VIEWPORT viewport = {0.0f, 0.0f, (float)target->width,
        (float)target->height, 0.0f, 1.0f};
    state->device_context->RSSetViewports(1u, &viewport);
    uint16_t draw_calls = 0u;
    for (uint16_t batch_index = 0u; batch_index < frame->batches.count; ++batch_index)
    {
        athena_paint_batch_t batch;
        athena_package_section_view_t commands;
        if (!athena_paint_batch(frame, batch_index, &batch) ||
            (athena_paint_commands(frame, batch_index, &commands) !=
                ATHENA_STATUS_SUCCESS))
        {
            athena_detail_d3d_target_free(target);
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        uint16_t count = 0u;
        ID3D11ShaderResourceView* resource_view = state->white_view;
        for (uint16_t index = 0u; index < commands.count; ++index)
        {
            athena_paint_command_t command;
            memcpy(&command, commands.data + (size_t)index * sizeof(command),
                sizeof(command));
            athena_detail_render_zoom_rect(frame, &command.x, &command.y,
                &command.width, &command.height);
            athena_status_t status = ATHENA_STATUS_SUCCESS;
            if (command.kind == ATHENA_PAINT_IMAGE)
            {
                status = athena_detail_d3d_image(state, frame, command.source_index,
                    &resource_view);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = athena_detail_d3d_quad(state, &count, command.x,
                        command.y, command.width, command.height,
                        0.0f, 0.0f, 1.0f, 1.0f, command.color);
                }
            }
            else if (command.kind == ATHENA_PAINT_RECT)
            {
                resource_view = state->white_view;
                status = athena_detail_d3d_quad(state, &count, command.x,
                    command.y, command.width, command.height,
                    0.0f, 0.0f, 1.0f, 1.0f, command.color);
            }
            else
            {
                resource_view = state->glyph_view;
                athena_package_section_view_t glyphs;
                status = athena_paint_glyphs(frame,
                    (uint16_t)(batch.first_command + index), &glyphs);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    for (uint16_t glyph_index = 0u; glyph_index < glyphs.count;
                         ++glyph_index)
                    {
                        athena_layout_glyph_t glyph;
                        memcpy(&glyph, glyphs.data + (size_t)glyph_index *
                            sizeof(glyph), sizeof(glyph));
                        if (glyph.codepoint == 32u) continue;
                        const uint16_t codepoint = glyph.codepoint < 128u ?
                            (uint16_t)glyph.codepoint : 127u;
                        const float u0 = (float)(codepoint % 16u) / 16.0f;
                        const float v0 = (float)(codepoint / 16u) / 8.0f;
                        float x = glyph.x;
                        float y = glyph.y;
                        float width = 16.0f;
                        float height = 16.0f;
                        athena_detail_render_zoom_rect(frame, &x, &y, &width, &height);
                        status = athena_detail_d3d_quad(state, &count, x, y, width,
                            height, u0, v0, u0 + 0.0625f, v0 + 1.0f / 8.0f,
                            command.color);
                        if (status != ATHENA_STATUS_SUCCESS) break;
                    }
                }
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                athena_detail_d3d_target_free(target);
                return status;
            }
        }
        if (count == 0u)
        {
            continue;
        }
        D3D11_MAPPED_SUBRESOURCE mapped;
        const HRESULT hr = state->device_context->Map(state->vertex_buffer, 0u,
            D3D11_MAP_WRITE_DISCARD, 0u, &mapped);
        if (FAILED(hr))
        {
            athena_detail_d3d_target_free(target);
            return (athena_status_t)ATHENA_STATUS_IO_ERROR;
        }
        memcpy(mapped.pData, state->scratch, (size_t)count * 24u);
        state->device_context->Unmap(state->vertex_buffer, 0u);
        state->device_context->IASetVertexBuffers(0u, 1u, &state->vertex_buffer,
            &stride, &offset);
        const uint32_t mode_data[4] = {
            batch.pipeline == ATHENA_PAINT_IMAGE ? 1u :
            (batch.pipeline == ATHENA_PAINT_TEXT ? 2u : 0u), 0u, 0u, 0u
        };
        D3D11_MAPPED_SUBRESOURCE mode_mapped;
        const HRESULT mode_hr = state->device_context->Map(state->mode_buffer, 0u,
            D3D11_MAP_WRITE_DISCARD, 0u, &mode_mapped);
        if (FAILED(mode_hr))
        {
            athena_detail_d3d_target_free(target);
            return (athena_status_t)ATHENA_STATUS_IO_ERROR;
        }
        memcpy(mode_mapped.pData, mode_data, sizeof(mode_data));
        state->device_context->Unmap(state->mode_buffer, 0u);
        state->device_context->PSSetShaderResources(0u, 1u, &resource_view);
        D3D11_RECT scissor = {0, 0, target->width, target->height};
        if (batch.clip_index != ATHENA_INVALID_ID16)
        {
            athena_paint_clip_t clip;
            if (!athena_paint_clip(frame, batch.clip_index, &clip))
            {
                athena_detail_d3d_target_free(target);
                return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
            }
            athena_detail_render_zoom_rect(frame, &clip.x, &clip.y,
                &clip.width, &clip.height);
            scissor.left = athena_detail_d3d_floor(clip.x, target->width);
            scissor.top = athena_detail_d3d_floor(clip.y, target->height);
            scissor.right = athena_detail_d3d_ceil(clip.x + clip.width, target->width);
            scissor.bottom = athena_detail_d3d_ceil(clip.y + clip.height, target->height);
        }
        if ((scissor.right <= scissor.left) || (scissor.bottom <= scissor.top))
        {
            continue;
        }
        state->device_context->RSSetScissorRects(1u, &scissor);
        state->device_context->Draw(count, 0u);
        ++draw_calls;
    }
    state->active_target = target;
    if (stats != 0)
    {
        memset(stats, 0, sizeof(*stats));
        stats->batch_count = frame->batches.count;
        stats->command_count = frame->commands.count;
        stats->draw_call_count = draw_calls;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

static athena_status_t athena_detail_d3d_readback(athena_render_context_t* context,
    athena_render_target_t* target) ATHENA_NOEXCEPT
{
    if (!athena_detail_d3d_valid(context) || (target == 0) ||
        (((athena_detail_d3d_state*)context->state)->active_target != target))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    if ((target->pixels == 0) || (target->native_texture == 0) ||
        (target->stride_bytes < (uint32_t)target->width * 4u) ||
        ((uint32_t)target->height > 0xFFFFFFFFu / target->stride_bytes) ||
        (target->pixels_size < target->stride_bytes * target->height))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_detail_d3d_state* state = (athena_detail_d3d_state*)context->state;
    ID3D11Texture2D* source = (ID3D11Texture2D*)target->native_texture;
    D3D11_TEXTURE2D_DESC desc;
    source->GetDesc(&desc);
    if ((desc.Width != target->width) || (desc.Height != target->height) ||
        (desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM))
    {
        return (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0u;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = 0;
    HRESULT hr = state->device->CreateTexture2D(&desc, 0, &staging);
    if (FAILED(hr))
    {
        return (athena_status_t)ATHENA_STATUS_IO_ERROR;
    }
    state->device_context->CopyResource(staging, source);
    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = state->device_context->Map(staging, 0u, D3D11_MAP_READ, 0u, &mapped);
    if (SUCCEEDED(hr))
    {
        for (uint16_t y = 0u; y < target->height; ++y)
        {
            memcpy(target->pixels + (size_t)y * target->stride_bytes,
                (const uint8_t*)mapped.pData + (size_t)y * mapped.RowPitch,
                (size_t)target->width * 4u);
        }
        state->device_context->Unmap(staging, 0u);
    }
    staging->Release();
    return SUCCEEDED(hr) ? (athena_status_t)ATHENA_STATUS_SUCCESS :
        (athena_status_t)ATHENA_STATUS_IO_ERROR;
}
#endif

athena_render_config_t athena_render_config_create(void) ATHENA_NOEXCEPT
{
    athena_render_config_t config;
    memset(&config, 0, sizeof(config));
    config.struct_size = (uint16_t)sizeof(config);
    config.struct_version = (uint16_t)ATHENA_RENDER_CONFIG_VERSION;
    config.backend = ATHENA_RENDER_BACKEND_REFERENCE;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_ALLOW_WARP;
#if ATHENA_ZOOM_ENABLED
    config.runtime_flags = (uint8_t)(config.runtime_flags | ATHENA_RENDER_RUNTIME_ZOOM);
#endif
#if ATHENA_BMP_ENABLED
    config.runtime_flags = (uint8_t)(config.runtime_flags | ATHENA_RENDER_RUNTIME_BMP);
#endif
    config.max_vertices = 16384u;
    config.scratch_bytes = (uint32_t)config.max_vertices * 24u;
    return config;
}

athena_status_t athena_render_context_layout(const athena_render_config_t* config,
    uint32_t* bytes, uint16_t* alignment) ATHENA_NOEXCEPT
{
    if ((config == 0) || (bytes == 0) || (alignment == 0) ||
        (config->struct_size != sizeof(athena_render_config_t)) ||
        (config->struct_version != ATHENA_RENDER_CONFIG_VERSION) ||
        ((config->runtime_flags & (uint8_t)~(ATHENA_RENDER_RUNTIME_ALLOW_WARP |
             ATHENA_RENDER_RUNTIME_DIRECT_TARGET | ATHENA_RENDER_RUNTIME_FORCE_WARP |
             ATHENA_RENDER_RUNTIME_ZOOM | ATHENA_RENDER_RUNTIME_BMP)) != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    *bytes = 0u;
    *alignment = 64u;
    if (config->backend == ATHENA_RENDER_BACKEND_REFERENCE)
    {
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
        *bytes = 64u;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
    }
    if (config->backend == ATHENA_RENDER_BACKEND_D3D11)
    {
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
        return athena_detail_d3d_layout(config, bytes);
#else
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
    }
    return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
}

athena_status_t athena_render_init(athena_render_context_t* context,
    void* storage, uint32_t storage_size, const athena_render_config_t* config)
    ATHENA_NOEXCEPT
{
    if ((context == 0) || (storage == 0) || (config == 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    uint32_t bytes = 0u;
    uint16_t alignment = 0u;
    const athena_status_t layout_status = athena_render_context_layout(config,
        &bytes, &alignment);
    if (layout_status != ATHENA_STATUS_SUCCESS)
    {
        return layout_status;
    }
    if ((storage_size < bytes) || (((uintptr_t)storage & (uintptr_t)(alignment - 1u)) != 0u))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
#if !ATHENA_ZOOM_ENABLED
    if ((config->runtime_flags & ATHENA_RENDER_RUNTIME_ZOOM) != 0u)
    {
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
    }
#endif
#if !ATHENA_BMP_ENABLED
    if ((config->runtime_flags & ATHENA_RENDER_RUNTIME_BMP) != 0u)
    {
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
    }
#endif
    memset(context, 0, sizeof(*context));
    context->struct_size = (uint16_t)sizeof(*context);
    context->struct_version = (uint16_t)ATHENA_RENDER_CONFIG_VERSION;
    context->backend = config->backend;
    context->state = storage;
    memset(storage, 0, bytes);
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    if (config->backend == ATHENA_RENDER_BACKEND_D3D11)
    {
        return athena_detail_d3d_init(context, storage, bytes, config);
    }
#endif
    if (config->backend == ATHENA_RENDER_BACKEND_REFERENCE)
    {
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
        athena_detail_reference_state* state =
            (athena_detail_reference_state*)storage;
        state->config = *config;
        state->active_target = 0;
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
        return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
    }
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_render_target_init(athena_render_target_t* target,
    uint16_t width, uint16_t height, uint8_t* pixels, uint32_t pixels_size,
    uint32_t stride_bytes) ATHENA_NOEXCEPT
{
    if ((target == 0) || (width == 0u) || (height == 0u) ||
        ((pixels == 0) && (pixels_size != 0u)))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (stride_bytes == 0u)
    {
        stride_bytes = (uint32_t)width * 4u;
    }
    if ((stride_bytes < (uint32_t)width * 4u) ||
        ((uint32_t)height > 0xFFFFFFFFu / stride_bytes) ||
        ((pixels != 0) && (pixels_size < stride_bytes * height)))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    memset(target, 0, sizeof(*target));
    target->struct_size = (uint16_t)sizeof(*target);
    target->struct_version = (uint16_t)ATHENA_RENDER_TARGET_VERSION;
    target->width = width;
    target->height = height;
    target->stride_bytes = stride_bytes;
    target->pixels = pixels;
    target->pixels_size = pixels_size;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_render_draw(athena_render_context_t* context,
    const athena_paint_frame_t* frame, athena_render_target_t* target,
    athena_render_stats_t* stats) ATHENA_NOEXCEPT
{
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    if ((context != 0) && (context->backend == ATHENA_RENDER_BACKEND_D3D11))
    {
        return athena_detail_d3d_draw(context, frame, target, stats);
    }
#endif
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (!athena_detail_reference_valid(context) || !athena_detail_paint_valid(frame) ||
        (target == 0) || (target->struct_size != sizeof(athena_render_target_t)) ||
        (target->struct_version != ATHENA_RENDER_TARGET_VERSION) ||
        !athena_detail_render_target_matches(frame, target,
            ((athena_detail_reference_state*)context->state)->config.runtime_flags) ||
        ((target->flags & (uint16_t)~ATHENA_RENDER_TARGET_ZOOMED) != 0u) ||
        (target->pixels == 0) ||
        (target->stride_bytes < (uint32_t)target->width * 4u) ||
        ((uint32_t)target->height > 0xFFFFFFFFu / target->stride_bytes) ||
        (target->pixels_size < target->stride_bytes * target->height) ||
        (target->native_texture != 0) || (target->native_render_target_view != 0) ||
        (target->native_shader_resource_view != 0))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    athena_detail_reference_state* state =
        (athena_detail_reference_state*)context->state;
    if ((state->active_target != 0) && (state->active_target != target))
    {
        return (athena_status_t)ATHENA_STATUS_BUSY;
    }
    for (uint16_t index = 0u; index < frame->commands.count; ++index)
    {
        athena_paint_command_t command;
        if (!athena_paint_command(frame, index, &command))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        if (command.kind == ATHENA_PAINT_IMAGE)
        {
            uint32_t color;
            const uint8_t* rgba;
            const athena_status_t status = athena_detail_image_color(
                frame->layout.package, command.source_index,
                state->config.runtime_flags, &color, &rgba);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
        }
    }
    for (uint16_t y = 0u; y < target->height; ++y)
    {
        for (uint16_t x = 0u; x < target->width; ++x)
        {
            uint8_t* pixel = target->pixels + (size_t)y * target->stride_bytes +
                (size_t)x * 4u;
            pixel[0] = (uint8_t)(state->config.clear_color >> 24u);
            pixel[1] = (uint8_t)(state->config.clear_color >> 16u);
            pixel[2] = (uint8_t)(state->config.clear_color >> 8u);
            pixel[3] = (uint8_t)state->config.clear_color;
        }
    }
    uint16_t draw_calls = 0u;
    for (uint16_t batch_index = 0u; batch_index < frame->batches.count; ++batch_index)
    {
        athena_paint_batch_t batch;
        athena_package_section_view_t commands;
        athena_paint_clip_t clip;
        const athena_paint_clip_t* clip_pointer = 0;
        uint8_t has_geometry = 0u;
        if (!athena_paint_batch(frame, batch_index, &batch) ||
            (athena_paint_commands(frame, batch_index, &commands) !=
                ATHENA_STATUS_SUCCESS))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        if (batch.clip_index != ATHENA_INVALID_ID16)
        {
            if (!athena_paint_clip(frame, batch.clip_index, &clip))
            {
                return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if ((athena_detail_raster_floor(clip.x, target->width) >=
                    athena_detail_raster_ceil(clip.x + clip.width, target->width)) ||
                (athena_detail_raster_floor(clip.y, target->height) >=
                    athena_detail_raster_ceil(clip.y + clip.height, target->height)))
            {
                continue;
            }
            athena_detail_render_zoom_rect(frame, &clip.x, &clip.y,
                &clip.width, &clip.height);
            clip_pointer = &clip;
        }
        for (uint16_t index = 0u; index < commands.count; ++index)
        {
            athena_paint_command_t command;
            memcpy(&command, commands.data + (size_t)index * sizeof(command),
                sizeof(command));
            athena_detail_render_zoom_rect(frame, &command.x, &command.y,
                &command.width, &command.height);
            if (command.kind == ATHENA_PAINT_RECT)
            {
                has_geometry = 1u;
                athena_detail_render_fill(target, command.x, command.y,
                    command.width, command.height, command.color, clip_pointer);
            }
            else if (command.kind == ATHENA_PAINT_IMAGE)
            {
                uint32_t color;
                const uint8_t* rgba;
                const athena_status_t status = athena_detail_image_color(
                    frame->layout.package, command.source_index,
                    state->config.runtime_flags, &color, &rgba);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                has_geometry = 1u;
                athena_detail_render_fill(target, command.x, command.y,
                    command.width, command.height,
                    athena_detail_render_tint(color, command.color), clip_pointer);
            }
            else
            {
                const athena_status_t text_status = athena_detail_render_text(context,
                    frame, (uint16_t)(batch.first_command + index), &command,
                    clip_pointer, target, &has_geometry);
                if (text_status != ATHENA_STATUS_SUCCESS)
                {
                    return text_status;
                }
            }
        }
        if (has_geometry != 0u)
        {
            ++draw_calls;
        }
    }
    state->active_target = target;
    if (stats != 0)
    {
        memset(stats, 0, sizeof(*stats));
        stats->batch_count = frame->batches.count;
        stats->command_count = frame->commands.count;
        stats->draw_call_count = draw_calls;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)context;
    (void)frame;
    (void)target;
    (void)stats;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_render_readback(athena_render_context_t* context,
    athena_render_target_t* target) ATHENA_NOEXCEPT
{
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    if ((context != 0) && (context->backend == ATHENA_RENDER_BACKEND_D3D11))
    {
        return athena_detail_d3d_readback(context, target);
    }
#endif
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (!athena_detail_reference_valid(context) || (target == 0) ||
        (((athena_detail_reference_state*)context->state)->active_target != target))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)context;
    (void)target;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_render_target_release(athena_render_context_t* context,
    athena_render_target_t* target) ATHENA_NOEXCEPT
{
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    if ((context != 0) && (context->backend == ATHENA_RENDER_BACKEND_D3D11))
    {
        if (!athena_detail_d3d_valid(context) || (target == 0) ||
            (((athena_detail_d3d_state*)context->state)->active_target != target))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
        }
        ((athena_detail_d3d_state*)context->state)->active_target = 0;
        athena_detail_d3d_target_free(target);
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
#endif
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (!athena_detail_reference_valid(context) || (target == 0) ||
        (((athena_detail_reference_state*)context->state)->active_target != target))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    ((athena_detail_reference_state*)context->state)->active_target = 0;
    target->native_texture = 0;
    target->native_render_target_view = 0;
    target->native_shader_resource_view = 0;
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)context;
    (void)target;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

athena_status_t athena_render_release(athena_render_context_t* context)
    ATHENA_NOEXCEPT
{
#if ATHENA_BACKEND_D3D11_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    defined(_WIN32)
    if ((context != 0) && (context->backend == ATHENA_RENDER_BACKEND_D3D11))
    {
        if (!athena_detail_d3d_valid(context))
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
        }
        athena_detail_d3d_state* state = (athena_detail_d3d_state*)context->state;
        if (state->active_target != 0)
        {
            return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
        }
        const uint32_t bytes = state->storage_bytes;
        athena_detail_d3d_free(state);
        memset(context->state, 0, bytes);
        memset(context, 0, sizeof(*context));
        return (athena_status_t)ATHENA_STATUS_SUCCESS;
    }
#endif
#if ATHENA_BACKEND_REFERENCE_ENABLED && ATHENA_PAINT_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED
    if (!athena_detail_reference_valid(context))
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_ARGUMENT;
    }
    if (((athena_detail_reference_state*)context->state)->active_target != 0)
    {
        return (athena_status_t)ATHENA_STATUS_INVALID_STATE;
    }
    memset(context->state, 0, 64u);
    memset(context, 0, sizeof(*context));
    return (athena_status_t)ATHENA_STATUS_SUCCESS;
#else
    (void)context;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
#endif
}

/* ========================================================================== */
/* SECTION 34 — FROM-MEMORY SOURCE COMPILATION                                */
/*                                                                            */
/* This bounded builder shares the package ABI and basic layout/paint profile */
/* with the offline tools. It copies sources, interns bytes, constructs linear */
/* records, and writes through the existing deterministic C99 bake writer.    */
/* ========================================================================== */
#if ATHENA_SOURCE_COMPILE_ENABLED && ATHENA_BAKER_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_PAINT_ENABLED && defined(__cplusplus)
namespace athena
{
namespace detail
{
    struct source_file
    {
        athena::vector<char> path;
        athena::vector<uint8_t> bytes;
        uint32_t content_id;
        uint32_t baked_offset;
        uint32_t path_offset;
        uint32_t external_size;
        uint16_t original_index;
        uint16_t kind;
        uint16_t resource_mode;
        uint16_t document_id;
        uint16_t usage;
        uint16_t canonical_index;

        source_file() ATHENA_NOEXCEPT {}
        source_file(source_file&& other) ATHENA_NOEXCEPT
            : path(std::move(other.path)), bytes(std::move(other.bytes)),
              content_id(other.content_id), baked_offset(other.baked_offset),
              path_offset(other.path_offset), external_size(other.external_size),
              original_index(other.original_index), kind(other.kind),
              resource_mode(other.resource_mode), document_id(other.document_id),
              usage(other.usage), canonical_index(other.canonical_index) {}
        source_file& operator=(source_file&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                path = std::move(other.path);
                bytes = std::move(other.bytes);
                content_id = other.content_id;
                baked_offset = other.baked_offset;
                path_offset = other.path_offset;
                external_size = other.external_size;
                original_index = other.original_index;
                kind = other.kind;
                resource_mode = other.resource_mode;
                document_id = other.document_id;
                usage = other.usage;
                canonical_index = other.canonical_index;
            }
            return *this;
        }
    private:
        source_file(const source_file&) = delete;
        source_file& operator=(const source_file&) = delete;
    };

    struct source_document
    {
        athena::vector<char> name;
        athena_document_record_t record;
        uint16_t original_id;
        uint16_t html_source_index;

        source_document() ATHENA_NOEXCEPT {}
        source_document(source_document&& other) ATHENA_NOEXCEPT
            : name(std::move(other.name)), record(other.record),
              original_id(other.original_id), html_source_index(other.html_source_index) {}
        source_document& operator=(source_document&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                name = std::move(other.name);
                record = other.record;
                original_id = other.original_id;
                html_source_index = other.html_source_index;
            }
            return *this;
        }
    private:
        source_document(const source_document&) = delete;
        source_document& operator=(const source_document&) = delete;
    };

    struct source_reference
    {
        athena::vector<char> target;
        uint16_t source_document_id;
        uint16_t reserved;

        source_reference() ATHENA_NOEXCEPT {}
        source_reference(source_reference&& other) ATHENA_NOEXCEPT
            : target(std::move(other.target)), source_document_id(other.source_document_id),
              reserved(other.reserved) {}
        source_reference& operator=(source_reference&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                target = std::move(other.target);
                source_document_id = other.source_document_id;
                reserved = other.reserved;
            }
            return *this;
        }
    private:
        source_reference(const source_reference&) = delete;
        source_reference& operator=(const source_reference&) = delete;
    };

    struct source_dependency
    {
        athena::vector<char> source;
        athena::vector<char> target;
        uint16_t relation;
        uint16_t reserved;

        source_dependency() ATHENA_NOEXCEPT {}
        source_dependency(source_dependency&& other) ATHENA_NOEXCEPT
            : source(std::move(other.source)), target(std::move(other.target)),
              relation(other.relation), reserved(other.reserved) {}
        source_dependency& operator=(source_dependency&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                source = std::move(other.source);
                target = std::move(other.target);
                relation = other.relation;
                reserved = other.reserved;
            }
            return *this;
        }
    private:
        source_dependency(const source_dependency&) = delete;
        source_dependency& operator=(const source_dependency&) = delete;
    };

    struct source_string
    {
        athena::vector<uint8_t> data;
        uint32_t size;
        uint32_t offset;
        uint16_t id;
        uint16_t reserved;

        source_string() ATHENA_NOEXCEPT {}
        source_string(source_string&& other) ATHENA_NOEXCEPT
            : data(std::move(other.data)), size(other.size), offset(other.offset),
              id(other.id), reserved(other.reserved) {}
        source_string& operator=(source_string&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                data = std::move(other.data);
                size = other.size;
                offset = other.offset;
                id = other.id;
                reserved = other.reserved;
            }
            return *this;
        }
    private:
        source_string(const source_string&) = delete;
        source_string& operator=(const source_string&) = delete;
    };

    struct source_section
    {
        athena_bake_section_input_t input;
        athena::vector<uint8_t> bytes;

        source_section() ATHENA_NOEXCEPT {}
        source_section(source_section&& other) ATHENA_NOEXCEPT
            : input(other.input), bytes(std::move(other.bytes)) {}
        source_section& operator=(source_section&& other) ATHENA_NOEXCEPT
        {
            if (this != &other)
            {
                input = other.input;
                bytes = std::move(other.bytes);
            }
            return *this;
        }
    private:
        source_section(const source_section&) = delete;
        source_section& operator=(const source_section&) = delete;
    };

    struct source_style
    {
        uint16_t display;
        uint16_t font_size;
        uint16_t overflow_hidden;
        uint16_t background_image;
        uint32_t color;
        uint32_t background;
        float width;
        float height;
        float padding[4];
        float margin[4];
        uint8_t width_kind;
        uint8_t height_kind;
    };

    struct source_frame
    {
        source_style style;
        uint16_t box_index;
        float left;
        float right;
        float cursor_x;
        float cursor_y;
        float line_height;
        float previous_margin_bottom;
        uint8_t pending_space;
    };

    class source_compiler
    {
    public:
        explicit source_compiler(athena::monotonic_buffer_resource& resource,
            const athena_source_compile_config_t& config) ATHENA_NOEXCEPT
            : memory_(resource), config_(config), sources_(resource), documents_(resource),
              mappings_(resource), references_(resource), dependencies_(resource),
              strings_(resource), string_table_(resource), string_pool_(resource),
              remap_(resource), nodes_(resource), attributes_(resource), rules_(resource),
              parts_(resource), declarations_(resource), lookup_(resource),
              id_lookup_(resource), classes_(resource), sections_(resource),
              chunks_(resource), stream_bytes_(resource), boxes_(resource),
              texts_(resource), glyphs_(resource),
              box_map_(resource), clip_for_box_(resource), commands_(resource),
              batches_(resource), clips_(resource),
              current_document_(ATHENA_INVALID_ID16), default_document_(ATHENA_INVALID_ID16),
              depth_(0u), stream_size_(16u), ready_(false)
        {
            (void)memory_.enable_growth((config.flags & ATHENA_SOURCE_COMPILE_REALLOCATION) != 0u ? 1u : 0u);
            memset(&profile_, 0, sizeof(profile_));
            memset(document_remap_, 0, sizeof(document_remap_));
            ready_ = sources_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                documents_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                mappings_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                references_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                dependencies_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                strings_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                string_table_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                string_pool_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                remap_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                nodes_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                attributes_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                rules_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                parts_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                declarations_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                lookup_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                id_lookup_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                classes_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                sections_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                chunks_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                stream_bytes_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                boxes_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                texts_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                glyphs_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                box_map_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clip_for_box_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                commands_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                batches_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clips_.enable_bounded_growth(1u) == ATHENA_STATUS_SUCCESS &&
                sources_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                documents_.reserve(4u) == ATHENA_STATUS_SUCCESS &&
                mappings_.reserve(32u) == ATHENA_STATUS_SUCCESS &&
                strings_.reserve(128u) == ATHENA_STATUS_SUCCESS &&
                string_pool_.reserve_chunks(4u) == ATHENA_STATUS_SUCCESS &&
                nodes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                attributes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                rules_.reserve(32u) == ATHENA_STATUS_SUCCESS &&
                sections_.reserve(32u) == ATHENA_STATUS_SUCCESS &&
                boxes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                box_map_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                clip_for_box_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                commands_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                batches_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                clips_.reserve(16u) == ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT { return ready_; }
        uint16_t source_count() const ATHENA_NOEXCEPT { return sources_.size(); }
        uint16_t document_count() const ATHENA_NOEXCEPT { return documents_.size(); }
        uint16_t section_count() const ATHENA_NOEXCEPT { return sections_.size(); }
        uint32_t source_bytes() const ATHENA_NOEXCEPT
        {
            uint32_t total = 0u;
            for (uint16_t index = 0u; index < sources_.size(); ++index)
                total += sources_[index].bytes.size();
            return total;
        }

        athena_status_t add_document(athena_text_view_t name, uint16_t* id)
            ATHENA_NOEXCEPT
        {
            if (id == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
            *id = ATHENA_INVALID_ID16;
            if (documents_.size() == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
            if (documents_.size() >= config_.document_count) return ATHENA_STATUS_INVALID_ARGUMENT;
            source_document document;
            memset(&document.record, 0, sizeof(document.record));
            document.name = athena::vector<char>(memory_);
            athena_status_t status = normalized_path(name, document.name);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < documents_.size(); ++index)
                if (same_text(documents_[index].name, view(document.name)))
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            document.original_id = documents_.size();
            document.record.name_size = (uint16_t)(document.name.size() - 1u);
            document.record.document_id = document.original_id;
            document.record.html_source_index = ATHENA_INVALID_ID16;
            document.html_source_index = ATHENA_INVALID_ID16;
            status = documents_.push_back(std::move(document));
            if (status == ATHENA_STATUS_SUCCESS)
            {
                current_document_ = documents_.size() - 1u;
                if (document.original_id == config_.default_document_id)
                    default_document_ = current_document_;
                *id = current_document_;
            }
            return status;
        }

        athena_status_t set_default(athena_text_view_t name) ATHENA_NOEXCEPT
        {
            athena::vector<char> normalized(memory_);
            const athena_status_t status = normalized_path(name, normalized);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < documents_.size(); ++index)
            {
                if (same_text(documents_[index].name, view(normalized)))
                {
                    default_document_ = index;
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }

        athena_status_t add_reference(athena_text_view_t target) ATHENA_NOEXCEPT
        {
            if (current_document_ == ATHENA_INVALID_ID16)
            {
                uint16_t ignored = 0u;
                const athena_status_t status = implicit_document(&ignored);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            source_reference reference;
            reference.target = athena::vector<char>(memory_);
            athena_status_t status = normalized_path(target, reference.target);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < references_.size(); ++index)
            {
                if (references_[index].source_document_id == current_document_ &&
                    same_text(references_[index].target, view(reference.target)))
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            reference.source_document_id = current_document_;
            reference.reserved = 0u;
            return references_.push_back(std::move(reference));
        }

        athena_status_t add_dependency(athena_text_view_t source,
            athena_text_view_t target, uint16_t relation) ATHENA_NOEXCEPT
        {
            if (relation == 0u || (relation & (uint16_t)~(ATHENA_RESOURCE_DEPENDENCY_USES |
                ATHENA_RESOURCE_DEPENDENCY_PREFETCH)) != 0u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            source_dependency dependency;
            dependency.source = athena::vector<char>(memory_);
            dependency.target = athena::vector<char>(memory_);
            athena_status_t status = normalized_path(source, dependency.source);
            if (status == ATHENA_STATUS_SUCCESS)
                status = normalized_path(target, dependency.target);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < dependencies_.size(); ++index)
            {
                if (same_text(dependencies_[index].source, view(dependency.source)) &&
                    same_text(dependencies_[index].target, view(dependency.target)) &&
                    dependencies_[index].relation == relation)
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            dependency.relation = relation;
            dependency.reserved = 0u;
            return dependencies_.push_back(std::move(dependency));
        }

        athena_status_t attach_source(uint16_t index, uint16_t kind, uint16_t* source_index)
            ATHENA_NOEXCEPT
        {
            for (uint16_t mapping = 0u; mapping < mappings_.size(); ++mapping)
            {
                if (mappings_[mapping].document_id != current_document_) continue;
                if (mappings_[mapping].source_index == index ||
                    (kind == ATHENA_SOURCE_KIND_HTML && mappings_[mapping].kind == kind))
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (kind == ATHENA_SOURCE_KIND_HTML)
                documents_[current_document_].record.html_source_index = index;
            else if (kind == ATHENA_SOURCE_KIND_RESOURCE)
                ++documents_[current_document_].record.resource_count;
            else
                ++documents_[current_document_].record.style_count;
            ++documents_[current_document_].record.source_count;
            athena_document_source_t mapping;
            mapping.document_id = current_document_;
            mapping.slot = 0u;
            mapping.source_index = index;
            mapping.kind = kind;
            const athena_status_t status = mappings_.push_back(mapping);
            if (status == ATHENA_STATUS_SUCCESS) *source_index = index;
            return status;
        }

        athena_status_t add_source(const athena_source_input_t& input,
            uint16_t* source_index) ATHENA_NOEXCEPT
        {
            if (source_index == 0 || input.logical_path.size == 0u ||
                input.logical_path.size > 65535u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            *source_index = ATHENA_INVALID_ID16;
            if (current_document_ == ATHENA_INVALID_ID16)
            {
                uint16_t ignored = 0u;
                const athena_status_t status = implicit_document(&ignored);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if ((input.kind != ATHENA_SOURCE_KIND_HTML) &&
                (input.kind != ATHENA_SOURCE_KIND_CSS) &&
                (input.kind != ATHENA_SOURCE_KIND_RESOURCE))
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if ((input.resource_mode != ATHENA_RESOURCE_MODE_METADATA) &&
                (input.resource_mode != ATHENA_RESOURCE_MODE_EMBEDDED) &&
                (input.resource_mode != ATHENA_RESOURCE_MODE_EXTERNAL_BAKED) &&
                (input.resource_mode != ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            if ((input.resource_mode != ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME &&
                    input.bytes.size != 0u && input.bytes.data == 0) ||
                (input.kind != ATHENA_SOURCE_KIND_RESOURCE &&
                    input.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            source_file file;
            file.path = athena::vector<char>(memory_);
            athena_status_t status = normalized_path(input.logical_path, file.path);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            file.bytes = athena::vector<uint8_t>(memory_);
            status = copy_source_bytes(input, file.bytes);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < sources_.size(); ++index)
            {
                if (!same_text(sources_[index].path, view(file.path))) continue;
                if (sources_[index].kind != input.kind ||
                    sources_[index].resource_mode != input.resource_mode ||
                    sources_[index].external_size != input.external_size)
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                if (!same_bytes(sources_[index].bytes.data(), sources_[index].bytes.size(),
                    file.bytes.data(), file.bytes.size())) return ATHENA_STATUS_INVALID_ARGUMENT;
                return attach_source(index, input.kind, source_index);
            }
            if (sources_.size() == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
            file.content_id = athena_bake_content_id(file.bytes.data(), file.bytes.size());
            file.baked_offset = 0u;
            file.path_offset = 0u;
            file.external_size = input.external_size;
            file.original_index = sources_.size();
            file.canonical_index = file.original_index;
            file.kind = input.kind;
            file.resource_mode = input.resource_mode;
            file.document_id = current_document_;
            file.usage = 1u;
            status = sources_.push_back(std::move(file));
            if (status != ATHENA_STATUS_SUCCESS) return status;
            return attach_source((uint16_t)(sources_.size() - 1u), input.kind, source_index);
        }

        athena_status_t build(athena_source_output_t* output) ATHENA_NOEXCEPT
        {
            if (output == 0 || output->package == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
            if (sources_.size() == 0u || documents_.size() == 0u ||
                documents_.size() != config_.document_count ||
                default_document_ == ATHENA_INVALID_ID16 ||
                (config_.flags & ATHENA_SOURCE_COMPILE_SEMANTIC) == 0u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            if ((config_.flags & ATHENA_SOURCE_COMPILE_PAINT) != 0u &&
                (config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) == 0u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            if ((config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) != 0u &&
                (config_.flags & ATHENA_SOURCE_COMPILE_SEMANTIC) == 0u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            if ((config_.flags & ATHENA_SOURCE_COMPILE_STREAM) != 0u &&
                (config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) != 0u)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (config_.viewport_width == 0u || config_.viewport_height == 0u ||
                config_.font_size == 0u || config_.font_size > 256u)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            athena_status_t status = canonical_metadata();
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (config_.html_profile != ATHENA_HTML_PROFILE_HTML_5_3)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
            {
                const athena_document_source_t& mapping = mappings_[index];
                if (mapping.kind == ATHENA_SOURCE_KIND_HTML)
                {
                    status = parse_html(sources_[mapping.source_index], mapping.document_id,
                        mapping.source_index);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            status = parse_css();
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = finish_strings();
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if ((config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) != 0u)
            {
                status = build_layout();
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if ((config_.flags & ATHENA_SOURCE_COMPILE_PAINT) != 0u)
            {
                status = build_paint();
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            status = attach_semantic();
            if (status != ATHENA_STATUS_SUCCESS) return status;
            return finish_output(output);
        }

    private:
        static uint8_t fold(uint8_t value) ATHENA_NOEXCEPT
        {
            return value >= (uint8_t)'A' && value <= (uint8_t)'Z' ?
                (uint8_t)(value + 32u) : value;
        }

        static bool space(uint8_t value) ATHENA_NOEXCEPT
        {
            return value == (uint8_t)' ' || value == (uint8_t)'\t' ||
                value == (uint8_t)'\r' || value == (uint8_t)'\n' || value == (uint8_t)'\f';
        }

        static bool name_start(uint8_t value) ATHENA_NOEXCEPT
        {
            return (value >= (uint8_t)'a' && value <= (uint8_t)'z') ||
                (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
                value == (uint8_t)'_' || value == (uint8_t)'-' || value >= 0x80u;
        }

        static bool name_byte(uint8_t value) ATHENA_NOEXCEPT
        {
            return name_start(value) || (value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
                value == (uint8_t)':';
        }

        static bool same_bytes(const uint8_t* left, uint32_t left_size,
            const uint8_t* right, uint32_t right_size, bool fold_right = false)
            ATHENA_NOEXCEPT
        {
            if (left_size != right_size || (left == 0 && left_size != 0u) ||
                (right == 0 && right_size != 0u)) return false;
            for (uint32_t index = 0u; index < left_size; ++index)
                if (left[index] != (fold_right ? fold(right[index]) : right[index]))
                    return false;
            return true;
        }

        static bool same_text(const athena::vector<char>& text,
            athena_text_view_t other) ATHENA_NOEXCEPT
        {
            const uint16_t size = text.size() != 0u && text[text.size() - 1u] == '\0' ?
                (uint16_t)(text.size() - 1u) : text.size();
            return same_bytes((const uint8_t*)text.data(), size,
                (const uint8_t*)other.data, other.size);
        }

        static athena_text_view_t view(const athena::vector<char>& text) ATHENA_NOEXCEPT
        {
            const uint16_t size = text.size() != 0u && text[text.size() - 1u] == '\0' ?
                (uint16_t)(text.size() - 1u) : text.size();
            return athena_text_view_make(text.data(), size);
        }

        athena_status_t normalized_path(athena_text_view_t input,
            athena::vector<char>& output) ATHENA_NOEXCEPT
        {
            const athena_status_t storage_status = output.enable_bounded_growth(1u);
            if (storage_status != ATHENA_STATUS_SUCCESS) return storage_status;
            if (input.data == 0 || input.size == 0u || input.size > 65535u ||
                input.data[0] == '/' || input.data[0] == '\\' ||
                (input.size >= 2u && input.data[1] == ':'))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            uint32_t source = 0u;
            while (source < input.size)
            {
                while (source < input.size && (input.data[source] == '/' ||
                    input.data[source] == '\\')) ++source;
                const uint32_t begin = source;
                while (source < input.size && input.data[source] != '/' &&
                    input.data[source] != '\\')
                {
                    if ((uint8_t)input.data[source] < 0x20u)
                        return ATHENA_STATUS_INVALID_ARGUMENT;
                    ++source;
                }
                const uint32_t length = source - begin;
                if (length == 0u || (length == 1u && input.data[begin] == '.')) continue;
                if (length == 2u && input.data[begin] == '.' && input.data[begin + 1u] == '.')
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                if (output.size() != 0u)
                {
                    const athena_status_t status = output.push_back('/');
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                for (uint32_t index = 0u; index < length; ++index)
                {
                    const athena_status_t status = output.push_back(input.data[begin + index]);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            if (output.size() == 0u || !athena_text_view_is_valid_utf8(view(output)))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            return output.push_back('\0');
        }

        athena_status_t copy_source_bytes(const athena_source_input_t& input,
            athena::vector<uint8_t>& output) ATHENA_NOEXCEPT
        {
            const athena_status_t storage_status = output.enable_bounded_growth(1u);
            if (storage_status != ATHENA_STATUS_SUCCESS) return storage_status;
            if (input.kind == ATHENA_SOURCE_KIND_RESOURCE)
            {
                for (uint32_t index = 0u; index < input.bytes.size; ++index)
                {
                    const athena_status_t status = output.push_back(
                        (uint8_t)input.bytes.data[index]);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                return ATHENA_STATUS_SUCCESS;
            }
            uint32_t cursor = 0u;
            while (cursor < input.bytes.size)
            {
                uint8_t value = (uint8_t)input.bytes.data[cursor++];
                if (value == (uint8_t)'\r')
                {
                    if (cursor < input.bytes.size && input.bytes.data[cursor] == '\n') ++cursor;
                    value = (uint8_t)'\n';
                }
                const athena_status_t status = output.push_back(value);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return athena_text_view_is_valid_utf8(athena_text_view_make(
                (const char*)output.data(), output.size())) ?
                (athena_status_t)ATHENA_STATUS_SUCCESS :
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }

        athena_status_t implicit_document(uint16_t* id) ATHENA_NOEXCEPT
        {
            const char name[] = "document";
            return add_document(athena_text_view_make(name, sizeof(name) - 1u), id);
        }

        athena_status_t add_bytes(athena::vector<uint8_t>& output,
            const uint8_t* data, uint32_t size) ATHENA_NOEXCEPT
        {
            const athena_status_t storage_status = output.enable_bounded_growth(1u);
            if (storage_status != ATHENA_STATUS_SUCCESS) return storage_status;
            if (data == 0 && size != 0u) return ATHENA_STATUS_INVALID_ARGUMENT;
            for (uint32_t index = 0u; index < size; ++index)
            {
                const athena_status_t status = output.push_back(data[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        template<typename T>
        athena_status_t add_record(athena::vector<T>& values, const T& value)
            ATHENA_NOEXCEPT
        {
            const athena_status_t storage_status = values.enable_bounded_growth(1u);
            return storage_status == ATHENA_STATUS_SUCCESS ? values.push_back(value) : storage_status;
        }

        athena_status_t intern(const uint8_t* data, uint32_t size, bool fold_case,
            uint16_t* id) ATHENA_NOEXCEPT
        {
            if (data == 0 && size != 0u) return ATHENA_STATUS_INVALID_ARGUMENT;
            if (size > 65535u || strings_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
            for (uint16_t index = 0u; index < strings_.size(); ++index)
            {
                const source_string& item = strings_[index];
                if (item.size != size) continue;
                bool equal = true;
                for (uint32_t byte = 0u; byte < size; ++byte)
                {
                    const uint8_t right = fold_case ? fold(data[byte]) : data[byte];
                    if (item.data[(uint16_t)byte] != right)
                    {
                        equal = false;
                        break;
                    }
                }
                if (equal)
                {
                    *id = item.id;
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            source_string item;
            item.data = athena::vector<uint8_t>(memory_);
            const athena_status_t storage_status = item.data.enable_bounded_growth(1u);
            if (storage_status != ATHENA_STATUS_SUCCESS) return storage_status;
            for (uint32_t byte = 0u; byte < size; ++byte)
            {
                const athena_status_t status = item.data.push_back((uint8_t)(fold_case ? fold(data[byte]) : data[byte]));
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            item.size = size;
            item.offset = string_pool_.size();
            item.id = strings_.size();
            item.reserved = 0u;
            athena_status_t status = ATHENA_STATUS_SUCCESS;
            for (uint32_t byte = 0u; byte < size; ++byte)
            {
                status = string_pool_.push_back(item.data[(uint16_t)byte]);
                if (status != ATHENA_STATUS_SUCCESS) break;
            }
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = strings_.push_back(std::move(item));
                if (status == ATHENA_STATUS_SUCCESS) *id = item.id;
            }
            if (status != ATHENA_STATUS_SUCCESS)
                (void)string_pool_.resize(item.offset);
            return status;
        }

        athena_status_t intern(athena_text_view_t text, bool fold_case, uint16_t* id)
            ATHENA_NOEXCEPT
        {
            return intern((const uint8_t*)text.data, text.size, fold_case, id);
        }

        athena_status_t push_node(uint16_t kind, uint16_t document_id,
            uint16_t source_index, uint16_t* node_index) ATHENA_NOEXCEPT
        {
            if (nodes_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
            athena_dom_node_t node;
            memset(&node, 0, sizeof(node));
            node.name_id = ATHENA_INVALID_ID16;
            node.text_id = ATHENA_INVALID_ID16;
            node.parent = ATHENA_INVALID_ID16;
            node.first_child = ATHENA_INVALID_ID16;
            node.next_sibling = ATHENA_INVALID_ID16;
            node.previous_sibling = ATHENA_INVALID_ID16;
            node.subtree_end = nodes_.size() + 1u;
            node.first_attribute = attributes_.size();
            node.document_id = document_id;
            node.source_index = source_index;
            node.flags = kind;
            *node_index = nodes_.size();
            return nodes_.push_back(node);
        }

        athena_status_t push_child(uint16_t parent, uint16_t kind,
            uint16_t document_id, uint16_t source_index, uint16_t* last_child,
            uint16_t* node_index) ATHENA_NOEXCEPT
        {
            const athena_status_t status = push_node(kind, document_id, source_index, node_index);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            athena_dom_node_t& node = nodes_[*node_index];
            node.parent = parent;
            node.previous_sibling = *last_child;
            if (*last_child == ATHENA_INVALID_ID16) nodes_[parent].first_child = *node_index;
            else nodes_[*last_child].next_sibling = *node_index;
            *last_child = *node_index;
            return ATHENA_STATUS_SUCCESS;
        }

        static bool void_tag(const uint8_t* data, uint32_t size) ATHENA_NOEXCEPT
        {
            static const char* const tags[] = {"area", "base", "br", "col", "embed",
                "hr", "img", "input", "link", "meta", "param", "source", "track", "wbr"};
            for (uint16_t index = 0u; index < sizeof(tags) / sizeof(tags[0]); ++index)
                if (same_bytes(data, size, (const uint8_t*)tags[index],
                    (uint32_t)strlen(tags[index]), true)) return true;
            return false;
        }

        athena_status_t parse_html(const source_file& source, uint16_t document_id,
            uint16_t source_index) ATHENA_NOEXCEPT
        {
            if (source.kind != ATHENA_SOURCE_KIND_HTML) return ATHENA_STATUS_INVALID_ARGUMENT;
            uint16_t root = 0u;
            athena_status_t status = push_node(ATHENA_DOM_NODE_DOCUMENT,
                document_id, source_index, &root);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint16_t open[64];
            uint16_t last[64];
            uint16_t depth = 1u;
            bool top_element = false;
            open[0] = root;
            last[0] = ATHENA_INVALID_ID16;
            const uint8_t* data = source.bytes.data();
            uint32_t cursor = 0u;
            while (cursor < source.bytes.size())
            {
                if (data[cursor] != (uint8_t)'<')
                {
                    const uint32_t begin = cursor;
                    while (cursor < source.bytes.size() && data[cursor] != (uint8_t)'<') ++cursor;
                    if (depth == 1u && !top_element)
                    {
                        for (uint32_t index = begin; index < cursor; ++index)
                            if (!space(data[index])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    uint16_t text = 0u;
                    status = push_child(open[depth - 1u], ATHENA_DOM_NODE_TEXT,
                        document_id, source_index, &last[depth - 1u], &text);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    status = intern(data + begin, cursor - begin, false, &nodes_[text].text_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                if (cursor + 4u <= source.bytes.size() &&
                    memcmp(data + cursor, "<!--", 4u) == 0)
                {
                    cursor += 4u;
                    bool closed = false;
                    while (cursor + 2u <= source.bytes.size())
                    {
                        if (data[cursor] == (uint8_t)'-' && data[cursor + 1u] == (uint8_t)'-')
                        {
                            uint32_t end = cursor + 2u;
                            while (end < source.bytes.size() && space(data[end])) ++end;
                            if (end < source.bytes.size() && data[end] == (uint8_t)'>')
                            {
                                cursor = end + 1u;
                                closed = true;
                                break;
                            }
                        }
                        ++cursor;
                    }
                    if (!closed) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                if (cursor + 2u < source.bytes.size() && data[cursor + 1u] == (uint8_t)'!')
                {
                    const uint32_t begin = cursor + 2u;
                    if (begin + 7u > source.bytes.size() ||
                        !same_bytes(data + begin, 7u, (const uint8_t*)"doctype", 7u, true))
                        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                    cursor = begin + 7u;
                    while (cursor < source.bytes.size() && data[cursor] != (uint8_t)'>') ++cursor;
                    if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    ++cursor;
                    continue;
                }
                if (cursor + 2u >= source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (data[cursor + 1u] == (uint8_t)'/')
                {
                    cursor += 2u;
                    const uint32_t begin = cursor;
                    while (cursor < source.bytes.size() && name_byte(data[cursor])) ++cursor;
                    if (cursor == begin || depth <= 1u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    uint16_t name_id = 0u;
                    status = intern(data + begin, cursor - begin, true, &name_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    while (cursor < source.bytes.size() && space(data[cursor])) ++cursor;
                    if (cursor == source.bytes.size() || data[cursor] != (uint8_t)'>' ||
                        nodes_[open[depth - 1u]].name_id != name_id)
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    ++cursor;
                    nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                    --depth;
                    continue;
                }
                ++cursor;
                const uint32_t name_begin = cursor;
                while (cursor < source.bytes.size() && name_byte(data[cursor])) ++cursor;
                if (cursor == name_begin || !name_start(data[name_begin]))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (depth == 1u && top_element) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint32_t name_size = cursor - name_begin;
                uint16_t node_index = 0u;
                status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                    document_id, source_index, &last[depth - 1u], &node_index);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = intern(data + name_begin, name_size, true, &nodes_[node_index].name_id);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                const uint16_t first_attribute = attributes_.size();
                bool self_closing = void_tag(data + name_begin, name_size);
                bool closed = false;
                while (cursor < source.bytes.size())
                {
                    while (cursor < source.bytes.size() && space(data[cursor])) ++cursor;
                    if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (data[cursor] == (uint8_t)'>')
                    {
                        ++cursor;
                        closed = true;
                        break;
                    }
                    if (data[cursor] == (uint8_t)'/' && cursor + 1u < source.bytes.size() &&
                        data[cursor + 1u] == (uint8_t)'>')
                    {
                        cursor += 2u;
                        self_closing = true;
                        closed = true;
                        break;
                    }
                    const uint32_t attribute_begin = cursor;
                    while (cursor < source.bytes.size() && name_byte(data[cursor])) ++cursor;
                    if (cursor == attribute_begin || !name_start(data[attribute_begin]))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    athena_dom_attribute_t attribute;
                    memset(&attribute, 0, sizeof(attribute));
                    attribute.node_index = node_index;
                    status = intern(data + attribute_begin, cursor - attribute_begin,
                        true, &attribute.name_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    while (cursor < source.bytes.size() && space(data[cursor])) ++cursor;
                    uint32_t value_begin = cursor;
                    uint32_t value_size = 0u;
                    if (cursor < source.bytes.size() && data[cursor] == (uint8_t)'=')
                    {
                        ++cursor;
                        while (cursor < source.bytes.size() && space(data[cursor])) ++cursor;
                        if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        if (data[cursor] == (uint8_t)'\"' || data[cursor] == (uint8_t)'\'')
                        {
                            const uint8_t quote = data[cursor++];
                            value_begin = cursor;
                            while (cursor < source.bytes.size() && data[cursor] != quote)
                            {
                                if (data[cursor] == (uint8_t)'<')
                                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                                ++cursor;
                            }
                            if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                            value_size = cursor - value_begin;
                            ++cursor;
                        }
                        else
                        {
                            value_begin = cursor;
                            while (cursor < source.bytes.size() && !space(data[cursor]) &&
                                data[cursor] != (uint8_t)'>' && data[cursor] != (uint8_t)'/')
                            {
                                if (data[cursor] == (uint8_t)'=' || data[cursor] == (uint8_t)'<' ||
                                    data[cursor] == (uint8_t)'\"' || data[cursor] == (uint8_t)'\'')
                                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                                ++cursor;
                            }
                            value_size = cursor - value_begin;
                        }
                    }
                    status = intern(data + value_begin, value_size, false, &attribute.value_id);
                    if (status == ATHENA_STATUS_SUCCESS) status = attributes_.push_back(attribute);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (!closed) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                status = sort_attributes(first_attribute,
                    (uint16_t)(attributes_.size() - first_attribute));
                if (status != ATHENA_STATUS_SUCCESS) return status;
                nodes_[node_index].attribute_count =
                    (uint16_t)(attributes_.size() - first_attribute);
                if (self_closing)
                {
                    nodes_[node_index].flags = (uint16_t)(nodes_[node_index].flags |
                        ATHENA_DOM_NODE_SELF_CLOSING);
                    nodes_[node_index].subtree_end = nodes_.size();
                }
                else
                {
                    if (depth == 64u) return ATHENA_STATUS_OUT_OF_MEMORY;
                    open[depth] = node_index;
                    last[depth] = ATHENA_INVALID_ID16;
                    ++depth;
                }
                if (depth == 2u || (self_closing && depth == 1u)) top_element = true;
            }
            if (depth != 1u || !top_element) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            nodes_[root].subtree_end = nodes_.size();
            return ATHENA_STATUS_SUCCESS;
        }

        int compare_string_ids(uint16_t left_id, uint16_t right_id) const ATHENA_NOEXCEPT
        {
            const source_string& left = strings_[left_id];
            const source_string& right = strings_[right_id];
            const uint32_t count = left.size < right.size ? left.size : right.size;
            for (uint32_t index = 0u; index < count; ++index)
            {
                const uint8_t a = left.data[(uint16_t)index];
                const uint8_t b = right.data[(uint16_t)index];
                if (a != b) return a < b ? -1 : 1;
            }
            return left.size < right.size ? -1 : (left.size > right.size ? 1 : 0);
        }

        athena_status_t sort_attributes(uint16_t first, uint16_t count)
            ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < count; ++index)
            {
                const athena_dom_attribute_t value = attributes_[first + index];
                uint16_t position = index;
                while (position != 0u && compare_string_ids(
                    attributes_[first + position - 1u].name_id, value.name_id) > 0)
                {
                    attributes_[first + position] = attributes_[first + position - 1u];
                    --position;
                }
                attributes_[first + position] = value;
            }
            for (uint16_t index = 1u; index < count; ++index)
                if (attributes_[first + index - 1u].name_id == attributes_[first + index].name_id)
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            return ATHENA_STATUS_SUCCESS;
        }

        static void css_space(const uint8_t* data, uint32_t size, uint32_t& cursor)
            ATHENA_NOEXCEPT
        {
            for (;;)
            {
                while (cursor < size && space(data[cursor])) ++cursor;
                if (cursor + 1u >= size || data[cursor] != (uint8_t)'/' ||
                    data[cursor + 1u] != (uint8_t)'*') return;
                cursor += 2u;
                while (cursor + 1u < size && (data[cursor] != (uint8_t)'*' ||
                    data[cursor + 1u] != (uint8_t)'/')) ++cursor;
                cursor = cursor + 2u < size ? cursor + 2u : size;
            }
        }

        athena_status_t parse_css() ATHENA_NOEXCEPT
        {
            for (uint16_t source_index = 0u; source_index < sources_.size(); ++source_index)
            {
                const source_file& source = sources_[source_index];
                if (source.kind != ATHENA_SOURCE_KIND_CSS) continue;
                const uint8_t* data = source.bytes.data();
                uint32_t cursor = 0u;
                while (cursor < source.bytes.size())
                {
                    css_space(data, source.bytes.size(), cursor);
                    if (cursor == source.bytes.size()) break;
                    const uint32_t selector_begin = cursor;
                    while (cursor < source.bytes.size() && data[cursor] != (uint8_t)'{')
                    {
                        if (data[cursor] == (uint8_t)'}') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        ++cursor;
                    }
                    if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    uint32_t selector_end = cursor++;
                    while (selector_end > selector_begin && space(data[selector_end - 1u])) --selector_end;
                    if (selector_end == selector_begin) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    athena_css_rule_t rule;
                    memset(&rule, 0, sizeof(rule));
                    rule.source_index = source.canonical_index;
                    rule.first_part = parts_.size();
                    rule.first_declaration = declarations_.size();
                    athena_status_t selector_status = status_intern(data + selector_begin,
                        selector_end - selector_begin, false, &rule.selector_text_id);
                    if (selector_status != ATHENA_STATUS_SUCCESS) return selector_status;
                    const athena_status_t rule_status = rules_.push_back(rule);
                    if (rule_status != ATHENA_STATUS_SUCCESS) return rule_status;
                    const uint16_t rule_index = rules_.size() - 1u;
                    athena_css_selector_part_t part;
                    memset(&part, 0, sizeof(part));
                    part.rule_index = rule_index;
                    part.part_index = 0u;
                    part.tag_name_id = ATHENA_INVALID_ID16;
                    part.id_name_id = ATHENA_INVALID_ID16;
                    part.flags = ATHENA_CSS_SELECTOR_PART_LAST;
                    const uint8_t* selector = data + selector_begin;
                    const uint32_t selector_size = selector_end - selector_begin;
                    if (selector_size != 0u && selector[0] == (uint8_t)'#')
                        selector_status = status_intern(selector + 1, selector_size - 1u,
                            false, &part.id_name_id);
                    else
                        selector_status = status_intern(selector, selector_size, true,
                            &part.tag_name_id);
                    if (selector_status != ATHENA_STATUS_SUCCESS) return selector_status;
                    const athena_status_t part_status = parts_.push_back(part);
                    if (part_status != ATHENA_STATUS_SUCCESS) return part_status;
                    while (cursor < source.bytes.size())
                    {
                        css_space(data, source.bytes.size(), cursor);
                        if (cursor == source.bytes.size()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        if (data[cursor] == (uint8_t)'}')
                        {
                            ++cursor;
                            break;
                        }
                        const uint32_t property_begin = cursor;
                        while (cursor < source.bytes.size() && data[cursor] != (uint8_t)':' &&
                            data[cursor] != (uint8_t)'}') ++cursor;
                        if (cursor == source.bytes.size() || data[cursor] != (uint8_t)':')
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        uint32_t property_end = cursor++;
                        while (property_end > property_begin && space(data[property_end - 1u]))
                            --property_end;
                        css_space(data, source.bytes.size(), cursor);
                        const uint32_t value_begin = cursor;
                        while (cursor < source.bytes.size() && data[cursor] != (uint8_t)';' &&
                            data[cursor] != (uint8_t)'}') ++cursor;
                        uint32_t value_end = cursor;
                        while (value_end > value_begin && space(data[value_end - 1u])) --value_end;
                        athena_css_declaration_t declaration;
                        memset(&declaration, 0, sizeof(declaration));
                        declaration.rule_index = rule_index;
                        athena_status_t declaration_status = status_intern(data + property_begin,
                            property_end - property_begin, true, &declaration.property_name_id);
                        if (declaration_status != ATHENA_STATUS_SUCCESS) return declaration_status;
                        declaration_status = status_intern(data + value_begin,
                            value_end - value_begin, false, &declaration.value_id);
                        if (declaration_status != ATHENA_STATUS_SUCCESS) return declaration_status;
                        declaration_status = declarations_.push_back(declaration);
                        if (declaration_status != ATHENA_STATUS_SUCCESS) return declaration_status;
                        if (cursor < source.bytes.size() && data[cursor] == (uint8_t)';') ++cursor;
                        else if (cursor < source.bytes.size() && data[cursor] == (uint8_t)'}')
                        {
                            ++cursor;
                            break;
                        }
                        else return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    rules_[rule_index].part_count = (uint16_t)(parts_.size() - rule.first_part);
                    rules_[rule_index].declaration_count =
                        (uint16_t)(declarations_.size() - rule.first_declaration);
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t status_intern(const uint8_t* data, uint32_t size, bool fold,
            uint16_t* id) ATHENA_NOEXCEPT
        {
            const athena_status_t status = intern(data, size, fold, id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t canonical_metadata() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < sources_.size(); ++index)
            {
                source_file value = std::move(sources_[index]);
                uint16_t position = index;
                while (position != 0u && compare_paths(sources_[position - 1u].path, value.path) > 0)
                {
                    sources_[position] = std::move(sources_[position - 1u]);
                    --position;
                }
                sources_[position] = std::move(value);
            }
            uint16_t source_remap[256];
            for (uint16_t index = 0u; index < sources_.size(); ++index)
            {
                source_remap[sources_[index].original_index] = index;
                sources_[index].canonical_index = index;
            }
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
                mappings_[index].source_index = source_remap[mappings_[index].source_index];
            for (uint16_t index = 0u; index < documents_.size(); ++index)
            {
                if (documents_[index].record.html_source_index != ATHENA_INVALID_ID16)
                    documents_[index].record.html_source_index =
                        source_remap[documents_[index].record.html_source_index];
                else
                    return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            for (uint16_t index = 1u; index < documents_.size(); ++index)
            {
                source_document value = std::move(documents_[index]);
                uint16_t position = index;
                while (position != 0u && compare_paths(documents_[position - 1u].name, value.name) > 0)
                {
                    documents_[position] = std::move(documents_[position - 1u]);
                    --position;
                }
                documents_[position] = std::move(value);
            }
            uint16_t document_remap[256];
            memset(document_remap, 0, sizeof(document_remap));
            if (default_document_ >= documents_.size()) return ATHENA_STATUS_INVALID_ARGUMENT;
            for (uint16_t index = 0u; index < documents_.size(); ++index)
            {
                document_remap_[documents_[index].original_id] = index;
                document_remap[documents_[index].original_id] = index;
                documents_[index].record.document_id = index;
                documents_[index].record.flags = default_document_ == documents_[index].original_id ?
                    (uint16_t)ATHENA_DOCUMENT_FLAG_DEFAULT : 0u;
            }
            default_document_ = document_remap[default_document_];
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
            {
                mappings_[index].document_id = document_remap[mappings_[index].document_id];
                sources_[mappings_[index].source_index].document_id = mappings_[index].document_id;
            }
            for (uint16_t index = 1u; index < mappings_.size(); ++index)
            {
                athena_document_source_t value = mappings_[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_document_source_t& previous = mappings_[position - 1u];
                    const uint16_t previous_rank = previous.kind == ATHENA_SOURCE_KIND_HTML ? 0u :
                        (previous.kind == ATHENA_SOURCE_KIND_CSS ? 1u : 2u);
                    const uint16_t value_rank = value.kind == ATHENA_SOURCE_KIND_HTML ? 0u :
                        (value.kind == ATHENA_SOURCE_KIND_CSS ? 1u : 2u);
                    if (previous.document_id < value.document_id ||
                        (previous.document_id == value.document_id &&
                            (previous_rank < value_rank ||
                                (previous_rank == value_rank && previous.source_index <= value.source_index))))
                        break;
                    mappings_[position] = previous;
                    --position;
                }
                mappings_[position] = value;
            }
            uint16_t current_document = ATHENA_INVALID_ID16;
            uint16_t slot = 0u;
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
            {
                if (mappings_[index].document_id != current_document)
                {
                    current_document = mappings_[index].document_id;
                    slot = 0u;
                    documents_[current_document].record.first_source_index = index;
                }
                mappings_[index].slot = slot++;
            }
            for (uint16_t index = 0u; index < sources_.size(); ++index)
                sources_[index].usage = 0u;
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
                ++sources_[mappings_[index].source_index].usage;
            return ATHENA_STATUS_SUCCESS;
        }

        static int compare_paths(const athena::vector<char>& left,
            const athena::vector<char>& right) ATHENA_NOEXCEPT
        {
            const uint16_t count = left.size() < right.size() ? left.size() : right.size();
            for (uint16_t index = 0u; index < count; ++index)
            {
                const uint8_t a = (uint8_t)left[index];
                const uint8_t b = (uint8_t)right[index];
                if (a != b) return a < b ? -1 : 1;
            }
            return left.size() < right.size() ? -1 : (left.size() > right.size() ? 1 : 0);
        }

        athena_status_t finish_strings() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < strings_.size(); ++index)
            {
                source_string value = std::move(strings_[index]);
                uint16_t position = index;
                while (position != 0u)
                {
                    const source_string& previous = strings_[position - 1u];
                    const uint32_t count = previous.size < value.size ? previous.size : value.size;
                    int order = 0;
                    for (uint32_t byte = 0u; byte < count; ++byte)
                    {
                        if (previous.data[(uint16_t)byte] != value.data[(uint16_t)byte])
                        {
                            order = previous.data[(uint16_t)byte] < value.data[(uint16_t)byte] ? -1 : 1;
                            break;
                        }
                    }
                    if (order == 0) order = previous.size < value.size ? -1 :
                        (previous.size > value.size ? 1 : 0);
                    if (order <= 0) break;
                    strings_[position] = std::move(strings_[position - 1u]);
                    --position;
                }
                strings_[position] = std::move(value);
            }
            const athena_status_t remap_status = remap_.resize(strings_.size());
            if (remap_status != ATHENA_STATUS_SUCCESS) return remap_status;
            for (uint16_t index = 0u; index < strings_.size(); ++index)
            {
                remap_[strings_[index].id] = index;
                athena_interned_string_t record;
                record.offset = strings_[index].offset;
                record.size = (uint16_t)strings_[index].size;
                record.reserved = 0u;
                const athena_status_t status = string_table_.push_back(record);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                if (nodes_[index].name_id != ATHENA_INVALID_ID16)
                    nodes_[index].name_id = remap_[nodes_[index].name_id];
                if (nodes_[index].text_id != ATHENA_INVALID_ID16)
                    nodes_[index].text_id = remap_[nodes_[index].text_id];
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
            {
                attributes_[index].name_id = remap_[attributes_[index].name_id];
                attributes_[index].value_id = remap_[attributes_[index].value_id];
            }
            for (uint16_t index = 0u; index < rules_.size(); ++index)
                rules_[index].selector_text_id = remap_[rules_[index].selector_text_id];
            for (uint16_t index = 0u; index < parts_.size(); ++index)
            {
                if (parts_[index].tag_name_id != ATHENA_INVALID_ID16)
                    parts_[index].tag_name_id = remap_[parts_[index].tag_name_id];
                if (parts_[index].id_name_id != ATHENA_INVALID_ID16)
                    parts_[index].id_name_id = remap_[parts_[index].id_name_id];
            }
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                declarations_[index].property_name_id = remap_[declarations_[index].property_name_id];
                declarations_[index].value_id = remap_[declarations_[index].value_id];
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                athena_text_view_t name = string_view(attribute.name_id);
                if (!same_bytes((const uint8_t*)name.data, name.size,
                    (const uint8_t*)"id", 2u)) continue;
                athena_dom_id_lookup_t lookup;
                lookup.string_id = attribute.value_id;
                lookup.node_index = attribute.node_index;
                uint16_t position = id_lookup_.size();
                athena_status_t status = id_lookup_.push_back(lookup);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                while (position != 0u)
                {
                    const athena_dom_id_lookup_t& previous = id_lookup_[position - 1u];
                    if (previous.string_id < lookup.string_id ||
                        (previous.string_id == lookup.string_id &&
                            previous.node_index < lookup.node_index)) break;
                    id_lookup_[position] = previous;
                    --position;
                }
                id_lookup_[position] = lookup;
            }
            for (uint16_t index = 0u; index < parts_.size(); ++index)
            {
                const athena_css_selector_part_t& part = parts_[index];
                athena_css_lookup_t lookup;
                lookup.string_id = part.id_name_id != ATHENA_INVALID_ID16 ?
                    part.id_name_id : part.tag_name_id;
                lookup.rule_index = part.rule_index;
                lookup.part_index = part.part_index;
                lookup.kind = part.id_name_id != ATHENA_INVALID_ID16 ?
                    (uint16_t)ATHENA_CSS_LOOKUP_ID : (uint16_t)ATHENA_CSS_LOOKUP_TAG;
                if (lookup.string_id == ATHENA_INVALID_ID16) continue;
                const athena_status_t status = lookup_.push_back(lookup);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            for (uint16_t index = 1u; index < lookup_.size(); ++index)
            {
                const athena_css_lookup_t value = lookup_[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_css_lookup_t& previous = lookup_[position - 1u];
                    if (previous.string_id < value.string_id ||
                        (previous.string_id == value.string_id && previous.kind < value.kind) ||
                        (previous.string_id == value.string_id && previous.kind == value.kind &&
                            previous.rule_index < value.rule_index) ||
                        (previous.string_id == value.string_id && previous.kind == value.kind &&
                            previous.rule_index == value.rule_index &&
                            previous.part_index <= value.part_index)) break;
                    lookup_[position] = previous;
                    --position;
                }
                lookup_[position] = value;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_text_view_t string_view(uint16_t id) const ATHENA_NOEXCEPT
        {
            if (id >= strings_.size()) return athena_text_view_make(0, 0u);
            const source_string& string = strings_[id];
            return athena_text_view_make((const char*)string.data.data(), string.size);
        }

        athena_status_t add_section(uint16_t id, uint16_t flags, uint16_t stride,
            uint32_t size, uint16_t count, uint16_t chunks, uint16_t alignment,
            const void* data) ATHENA_NOEXCEPT
        {
            source_section section;
            section.bytes = athena::vector<uint8_t>(memory_);
            memset(&section.input, 0, sizeof(section.input));
            section.input.section.id = id;
            section.input.section.flags = flags;
            section.input.section.version = (uint16_t)ATHENA_PACKAGE_SECTION_VERSION;
            section.input.section.stride = stride;
            section.input.section.size = size;
            section.input.section.count = count;
            section.input.section.chunk_count = chunks;
            section.input.section.alignment = alignment;
            if (size != 0u && data != 0)
            {
                const athena_status_t status = add_bytes(section.bytes,
                    (const uint8_t*)data, size);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            else if (size != 0u && (flags & ATHENA_PACKAGE_SECTION_EXTERNAL) == 0u)
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            return sections_.push_back(std::move(section));
        }

        athena_status_t add_byte_section(uint16_t id, const uint8_t* data, uint32_t size,
            uint16_t flags = 0u) ATHENA_NOEXCEPT
        {
            if (size <= 65535u)
                return add_section(id, flags, size == 0u ? 1u : (uint16_t)size, size,
                    size == 0u ? 0u : 1u, size == 0u ? 0u : 1u, 1u, data);
            const uint16_t count = (uint16_t)(size / 65535u + (size % 65535u != 0u ? 1u : 0u));
            const uint16_t stride = (uint16_t)(size / count + (size % count != 0u ? 1u : 0u));
            const uint32_t stored_size = (uint32_t)stride * count;
            if (stored_size > 65535u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            athena::vector<uint8_t> bytes(memory_);
            athena_status_t status = bytes.enable_bounded_growth(1u);
            if (status == ATHENA_STATUS_SUCCESS) status = add_bytes(bytes, data, size);
            if (status == ATHENA_STATUS_SUCCESS) status = bytes.resize((uint16_t)stored_size);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            return add_section(id, (uint16_t)(flags | ATHENA_PACKAGE_SECTION_CHUNKED), stride,
                stored_size, count, count, 1u, bytes.data());
        }

        template<typename T>
        athena_status_t add_records(uint16_t id, const athena::vector<T>& values,
            uint16_t alignment = (uint16_t)ATHENA_ALIGNOF(T)) ATHENA_NOEXCEPT
        {
            return add_section(id, 0u, (uint16_t)sizeof(T),
                (uint32_t)sizeof(T) * values.size(), values.size(),
                values.size() != 0u ? 1u : 0u, alignment, values.data());
        }

        athena_status_t append_stream(uint8_t value) ATHENA_NOEXCEPT
        {
            const athena_status_t status = stream_bytes_.push_back(value);
            if (status == ATHENA_STATUS_SUCCESS) ++stream_size_;
            return status;
        }

        athena_status_t add_stream_section(uint16_t id, uint16_t stride,
            uint16_t record_count, uint16_t alignment, const void* data,
            uint32_t byte_size, bool byte_range,
            const athena::chunked_vector<uint8_t>* byte_chunks = 0) ATHENA_NOEXCEPT
        {
            if (stride == 0u || config_.chunk_bytes == 0u || alignment == 0u ||
                (byte_size != 0u && data == 0 && byte_chunks == 0) ||
                (byte_chunks != 0 && (!byte_range || byte_chunks->size() != byte_size)) ||
                (!byte_range &&
                    config_.chunk_bytes < stride))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            const uint16_t section_chunks = byte_size == 0u ? 0u : byte_range ?
                (uint16_t)(byte_size / config_.chunk_bytes +
                    (byte_size % config_.chunk_bytes != 0u ? 1u : 0u)) :
                (uint16_t)(record_count / (config_.chunk_bytes / stride) +
                    (record_count % (config_.chunk_bytes / stride) != 0u ? 1u : 0u));
            const uint16_t stored_stride = byte_range && byte_size != 0u ?
                (uint16_t)(byte_size / section_chunks +
                    (byte_size % section_chunks != 0u ? 1u : 0u)) : stride;
            const uint16_t flags = (uint16_t)(ATHENA_PACKAGE_SECTION_EXTERNAL |
                (section_chunks != 0u ? (uint16_t)ATHENA_PACKAGE_SECTION_CHUNKED : 0u));
            const uint16_t count = byte_range ? section_chunks : record_count;
            const uint32_t stored_size = byte_range ?
                (uint32_t)stored_stride * section_chunks : byte_size;
            athena_status_t status = add_section(id, flags, stored_stride, stored_size,
                count, section_chunks, alignment, 0);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            while (stream_size_ % alignment != 0u)
            {
                status = append_stream(0u);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            sections_[sections_.size() - 1u].input.section.offset = stream_size_;
            if (!byte_range && byte_size != (uint32_t)stride * record_count)
                return ATHENA_STATUS_INVALID_ARGUMENT;
            uint32_t cursor = 0u;
            uint16_t first_record = 0u;
            while (cursor < byte_size)
            {
                const uint32_t remaining = byte_size - cursor;
                const uint32_t current = byte_range ?
                    (remaining < stored_stride ? remaining : stored_stride) :
                    (remaining < config_.chunk_bytes ? remaining :
                        (config_.chunk_bytes / stride) * stride);
                const uint32_t stored_current = byte_range ? stored_stride : current;
                athena_semantic_chunk_t chunk;
                chunk.offset = stream_size_;
                chunk.size = stored_current;
                chunk.section_id = id;
                chunk.first_record = byte_range ? 0u : first_record;
                chunk.record_count = byte_range ? 0u : (uint16_t)(current / stride);
                chunk.flags = byte_range ?
                    (uint16_t)ATHENA_SEMANTIC_CHUNK_BYTE_RANGE : 0u;
                status = chunks_.push_back(chunk);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                const uint8_t* source = data != 0 ? (const uint8_t*)data + cursor : 0;
                for (uint32_t index = 0u; index < current; ++index)
                {
                    uint8_t value = 0u;
                    if (byte_chunks != 0)
                    {
                        athena::chunked_index position;
                        position.chunk = (uint16_t)((cursor + index) / 256u);
                        position.element = (uint16_t)((cursor + index) % 256u);
                        const uint8_t* byte = byte_chunks->get(position);
                        if (byte == 0) return ATHENA_STATUS_INVALID_STATE;
                        value = *byte;
                    }
                    else
                    {
                        value = source[index];
                    }
                    status = append_stream(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                for (uint32_t index = current; index < stored_current; ++index)
                {
                    status = append_stream(0u);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                cursor += current;
                first_record = (uint16_t)(first_record + current / stride);
            }
            return ATHENA_STATUS_SUCCESS;
        }

        template<typename T>
        athena_status_t add_stream_records(uint16_t id,
            const athena::vector<T>& values) ATHENA_NOEXCEPT
        {
            return add_stream_section(id, (uint16_t)sizeof(T), values.size(),
                (uint16_t)ATHENA_ALIGNOF(T), values.data(),
                (uint32_t)sizeof(T) * values.size(), false);
        }

        athena_status_t attach_stream() ATHENA_NOEXCEPT
        {
            stream_size_ = 16u;
            stream_bytes_.clear();
            chunks_.clear();
            athena_status_t status = add_stream_records(ATHENA_PACKAGE_SECTION_DOM, nodes_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_CSS, rules_);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_stream_section(ATHENA_PACKAGE_SECTION_STRINGS, 1u, 0u, 1u,
                    0, string_pool_.size(), true, &string_pool_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_STRING_TABLE, string_table_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES, attributes_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS, parts_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS, declarations_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_CSS_LOOKUP, lookup_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP, id_lookup_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_stream_records(
                ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES, classes_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CHUNK_DIRECTORY, chunks_);
            return status;
        }

        athena_status_t add_flattened_string_pool() ATHENA_NOEXCEPT
        {
            athena::vector<uint8_t> bytes(memory_);
            athena_status_t status = bytes.enable_bounded_growth(1u);
            if (status == ATHENA_STATUS_SUCCESS)
                status = bytes.reserve((uint16_t)string_pool_.size());
            for (uint32_t offset = 0u; status == ATHENA_STATUS_SUCCESS &&
                offset < string_pool_.size(); ++offset)
            {
                athena::chunked_index position;
                position.chunk = (uint16_t)(offset / 256u);
                position.element = (uint16_t)(offset % 256u);
                const uint8_t* byte = string_pool_.get(position);
                if (byte == 0) return ATHENA_STATUS_INVALID_STATE;
                status = bytes.push_back(*byte);
            }
            return status == ATHENA_STATUS_SUCCESS ?
                add_byte_section(ATHENA_PACKAGE_SECTION_STRINGS, bytes.data(), bytes.size()) : status;
        }

        athena_status_t attach_semantic() ATHENA_NOEXCEPT
        {
            if ((config_.flags & ATHENA_SOURCE_COMPILE_STREAM) != 0u)
                return attach_stream();
            if (string_pool_.size() > 65535u) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            athena_status_t status = add_records(ATHENA_PACKAGE_SECTION_DOM, nodes_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CSS, rules_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_STRING_TABLE, string_table_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES, attributes_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP, id_lookup_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS, parts_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS, declarations_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CSS_LOOKUP, lookup_);
            if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES, classes_);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_flattened_string_pool();
            if (status == ATHENA_STATUS_SUCCESS &&
                (config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) != 0u)
            {
                status = add_records(ATHENA_PACKAGE_SECTION_LAYOUT, boxes_);
                if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                    ATHENA_PACKAGE_SECTION_LAYOUT_TEXT, texts_);
                if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                    ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS, glyphs_);
                if (status == ATHENA_STATUS_SUCCESS)
                    status = add_section(ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE, 0u,
                        (uint16_t)sizeof(profile_), (uint16_t)sizeof(profile_), 1u, 1u, 4u,
                        &profile_);
            }
            if (status == ATHENA_STATUS_SUCCESS &&
                (config_.flags & ATHENA_SOURCE_COMPILE_PAINT) != 0u)
            {
                status = add_records(ATHENA_PACKAGE_SECTION_PAINT, commands_);
                if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                    ATHENA_PACKAGE_SECTION_PAINT_BATCHES, batches_, 4u);
                if (status == ATHENA_STATUS_SUCCESS) status = add_records(
                    ATHENA_PACKAGE_SECTION_PAINT_CLIPS, clips_);
            }
            return status;
        }

        athena_status_t write_resource_output(athena_source_output_t* output)
            ATHENA_NOEXCEPT
        {
            uint16_t count = 0u;
            uint32_t payload = 0u;
            for (uint16_t index = 0u; index < sources_.size(); ++index)
            {
                if (sources_[index].resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
                {
                    ++count;
                    payload += sources_[index].bytes.size();
                }
            }
            if (count == 0u)
            {
                output->resource_size = 0u;
                return ATHENA_STATUS_SUCCESS;
            }
            if (output->resources == 0 || output->resource_capacity < 16u + payload)
                return ATHENA_STATUS_OUT_OF_MEMORY;
            athena_resource_file_header_t header;
            memset(&header, 0, sizeof(header));
            header.magic[0] = (uint8_t)'A';
            header.magic[1] = (uint8_t)'T';
            header.magic[2] = (uint8_t)'H';
            header.magic[3] = (uint8_t)'R';
            header.format_version = 1u;
            header.resource_count = count;
            header.payload_size = payload;
            memcpy(output->resources, &header, sizeof(header));
            for (uint16_t index = 0u; index < sources_.size(); ++index)
            {
                const source_file& file = sources_[index];
                if (file.resource_mode != ATHENA_RESOURCE_MODE_EXTERNAL_BAKED) continue;
                memcpy((uint8_t*)output->resources + file.baked_offset,
                    file.bytes.data(), file.bytes.size());
            }
            output->resource_size = 16u + payload;
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t write_stream_output(athena_source_output_t* output)
            ATHENA_NOEXCEPT
        {
            if ((config_.flags & ATHENA_SOURCE_COMPILE_STREAM) == 0u)
            {
                output->chunk_size = 0u;
                return ATHENA_STATUS_SUCCESS;
            }
            if (output->chunks == 0 || output->chunk_capacity < stream_size_)
                return ATHENA_STATUS_OUT_OF_MEMORY;
            const athena_chunk_file_header_t header = {
                {(uint8_t)'A', (uint8_t)'T', (uint8_t)'C', (uint8_t)'H'},
                (uint16_t)ATHENA_CHUNK_FILE_VERSION, chunks_.size(),
                stream_size_ - 16u, 0u};
            memcpy(output->chunks, &header, sizeof(header));
            uint32_t cursor = 16u;
            for (uint16_t index = 0u; index < stream_bytes_.chunk_count(); ++index)
            {
                const uint16_t size = stream_bytes_.chunk_size(index);
                if (size != 0u) memcpy((uint8_t*)output->chunks + cursor,
                    stream_bytes_.chunk_data(index), size);
                cursor += size;
            }
            if (cursor != stream_size_) return ATHENA_STATUS_INVALID_STATE;
            output->chunk_size = stream_size_;
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t finish_output(athena_source_output_t* output) ATHENA_NOEXCEPT
        {
            athena_bake_config_t config = athena_bake_config_create();
            config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
            config.html_profile = config_.html_profile;
            config.css_profile = config_.css_profile;
            config.document_count = documents_.size();
            config.default_document_id = default_document_ == ATHENA_INVALID_ID16 ? 0u :
                documents_[default_document_].record.document_id;
            config.payload_alignment = config_.payload_alignment;
            if ((config_.flags & ATHENA_SOURCE_COMPILE_SEMANTIC) != 0u)
            {
                config.required_features[ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)(1u << (ATHENA_FEATURE_SEMANTIC % ATHENA_FEATURE_BITS_PER_WORD));
            }
            if ((config_.flags & ATHENA_SOURCE_COMPILE_LAYOUT) != 0u)
            {
                config.required_features[ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)(1u << (ATHENA_FEATURE_LAYOUT % ATHENA_FEATURE_BITS_PER_WORD));
                config.environment_profile = (uint16_t)ATHENA_LAYOUT_PROFILE_BASIC;
            }
            if ((config_.flags & ATHENA_SOURCE_COMPILE_PAINT) != 0u)
            {
                config.required_features[ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)(1u << (ATHENA_FEATURE_PAINT % ATHENA_FEATURE_BITS_PER_WORD));
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_RENDER_READY_AFTER_RESOURCES);
            }
            if ((config_.flags & ATHENA_SOURCE_COMPILE_STREAM) != 0u)
            {
                config.required_features[ATHENA_FEATURE_SEMANTIC_STREAM /
                    ATHENA_FEATURE_BITS_PER_WORD] |= (uint16_t)(1u <<
                        (ATHENA_FEATURE_SEMANTIC_STREAM % ATHENA_FEATURE_BITS_PER_WORD));
                config.required_features[ATHENA_FEATURE_CPU_STREAMING /
                    ATHENA_FEATURE_BITS_PER_WORD] |= (uint16_t)(1u <<
                        (ATHENA_FEATURE_CPU_STREAMING % ATHENA_FEATURE_BITS_PER_WORD));
                config.package_flags = (uint16_t)((config.package_flags &
                    (uint16_t)~ATHENA_PACKAGE_SELF_CONTAINED) |
                    ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
            }
            athena_status_t status = attach_metadata(config);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 1u; index < sections_.size(); ++index)
            {
                source_section value = std::move(sections_[index]);
                uint16_t position = index;
                while (position != 0u && sections_[position - 1u].input.section.id >
                    value.input.section.id)
                {
                    sections_[position] = std::move(sections_[position - 1u]);
                    --position;
                }
                sections_[position] = std::move(value);
            }
            athena_bake_section_input_t inputs[32];
            if (sections_.size() > 32u) return ATHENA_STATUS_OUT_OF_MEMORY;
            for (uint16_t index = 0u; index < sections_.size(); ++index)
            {
                inputs[index] = sections_[index].input;
                inputs[index].data = sections_[index].bytes.data();
            }
            athena_bake_plan_t plan;
            status = athena_bake_measure(&config, inputs, sections_.size(), &plan);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (plan.output_size > output->package_capacity) return ATHENA_STATUS_OUT_OF_MEMORY;
            status = athena_bake_write(&plan, inputs, output->package, plan.output_size);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            output->package_size = plan.output_size;
            output->payload_alignment = plan.header.payload_alignment;
            const athena_status_t resource_status = write_resource_output(output);
            return resource_status == ATHENA_STATUS_SUCCESS ?
                write_stream_output(output) : resource_status;
        }

        source_style default_style(const athena_dom_node_t& node,
            uint16_t font_size) const ATHENA_NOEXCEPT
        {
            source_style style;
            memset(&style, 0, sizeof(style));
            style.display = ATHENA_LAYOUT_DISPLAY_INLINE;
            style.color = 0xFF000000u;
            style.background_image = ATHENA_INVALID_ID16;
            style.font_size = font_size;
            const athena_text_view_t name = string_view(node.name_id);
            if (same_bytes((const uint8_t*)name.data, name.size,
                (const uint8_t*)"head", 4u) || same_bytes((const uint8_t*)name.data,
                    name.size, (const uint8_t*)"meta", 4u) ||
                same_bytes((const uint8_t*)name.data, name.size,
                    (const uint8_t*)"link", 4u))
                style.display = 0u;
            else if (same_bytes((const uint8_t*)name.data, name.size,
                    (const uint8_t*)"html", 4u) || same_bytes((const uint8_t*)name.data,
                    name.size, (const uint8_t*)"body", 4u) ||
                same_bytes((const uint8_t*)name.data, name.size,
                    (const uint8_t*)"div", 3u) || same_bytes((const uint8_t*)name.data,
                    name.size, (const uint8_t*)"main", 4u) ||
                same_bytes((const uint8_t*)name.data, name.size,
                    (const uint8_t*)"p", 1u))
                style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            if (same_bytes((const uint8_t*)name.data, name.size,
                (const uint8_t*)"body", 4u))
                for (uint16_t side = 0u; side < 4u; ++side) style.margin[side] = 8.0f;
            if (same_bytes((const uint8_t*)name.data, name.size,
                (const uint8_t*)"p", 1u))
            {
                style.margin[0] = (float)font_size;
                style.margin[2] = (float)font_size;
            }
            return style;
        }

        static bool literal(athena_text_view_t value, const char* text) ATHENA_NOEXCEPT
        {
            return same_bytes((const uint8_t*)value.data, value.size,
                (const uint8_t*)text, (uint32_t)strlen(text));
        }

        static bool dimension(athena_text_view_t text, float& value, uint8_t& kind)
            ATHENA_NOEXCEPT
        {
            if (literal(text, "auto"))
            {
                kind = 0u;
                value = 0.0f;
                return true;
            }
            uint32_t cursor = 0u;
            bool negative = false;
            if (cursor < text.size && text.data[cursor] == '-') negative = true;
            if (negative) ++cursor;
            float number = 0.0f;
            float scale = 1.0f;
            bool dot = false;
            bool digit = false;
            while (cursor < text.size && text.data[cursor] >= '0' &&
                text.data[cursor] <= '9')
            {
                digit = true;
                number = number * 10.0f + (float)(text.data[cursor++] - '0');
            }
            if (cursor < text.size && text.data[cursor] == '.')
            {
                dot = true;
                ++cursor;
                while (cursor < text.size && text.data[cursor] >= '0' &&
                    text.data[cursor] <= '9')
                {
                    digit = true;
                    scale *= 0.1f;
                    number += (float)(text.data[cursor++] - '0') * scale;
                }
            }
            if (!digit) return false;
            if (cursor + 1u < text.size && text.data[cursor] == 'p' &&
                text.data[cursor + 1u] == 'x' && cursor + 2u == text.size)
            {
                kind = 1u;
            }
            else if (cursor < text.size && text.data[cursor] == '%' &&
                cursor + 1u == text.size)
            {
                kind = 2u;
            }
            else return false;
            value = negative ? -number : number;
            (void)dot;
            return true;
        }

        static bool color_value(athena_text_view_t text, uint32_t& color)
            ATHENA_NOEXCEPT
        {
            if (text.size != 4u && text.size != 5u && text.size != 7u && text.size != 9u)
                return false;
            if (text.data[0] != '#') return false;
            uint32_t value = 0u;
            const uint16_t digits = (uint16_t)(text.size - 1u);
            for (uint16_t index = 0u; index < digits; ++index)
            {
                const char c = text.data[index + 1u];
                uint32_t digit = 0u;
                if (c >= '0' && c <= '9') digit = (uint32_t)(c - '0');
                else if (c >= 'a' && c <= 'f') digit = (uint32_t)(c - 'a' + 10);
                else if (c >= 'A' && c <= 'F') digit = (uint32_t)(c - 'A' + 10);
                else return false;
                value = (value << 4u) | digit;
            }
            if (digits == 3u || digits == 4u)
            {
                uint32_t expanded = 0u;
                for (uint16_t index = 0u; index < digits; ++index)
                {
                    const uint32_t nibble = (value >> ((digits - index - 1u) * 4u)) & 0xFu;
                    expanded = (expanded << 8u) | (nibble * 17u);
                }
                value = digits == 3u ? (expanded << 8u) | 0xFFu : expanded;
            }
            else if (digits == 6u) value = (value << 8u) | 0xFFu;
            color = value;
            return true;
        }

        bool id_matches(const athena_dom_node_t& node, uint16_t id) const
            ATHENA_NOEXCEPT
        {
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                if (literal(string_view(attribute.name_id), "id") &&
                    attribute.value_id == id) return true;
            }
            return false;
        }

        void apply_declaration(const athena_css_declaration_t& declaration,
            source_style& style) ATHENA_NOEXCEPT
        {
            const athena_text_view_t property = string_view(declaration.property_name_id);
            const athena_text_view_t value = string_view(declaration.value_id);
            if (literal(property, "display"))
            {
                if (literal(value, "block")) style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
                else if (literal(value, "inline")) style.display = ATHENA_LAYOUT_DISPLAY_INLINE;
                else if (literal(value, "none")) style.display = 0u;
            }
            else if (literal(property, "width"))
            {
                if (!dimension(value, style.width, style.width_kind)) return;
            }
            else if (literal(property, "height"))
            {
                if (!dimension(value, style.height, style.height_kind)) return;
            }
            else if (literal(property, "margin") || literal(property, "padding"))
            {
                float* target = literal(property, "margin") ? style.margin : style.padding;
                uint8_t ignored_kind = 0u;
                if (!dimension(value, target[0], ignored_kind)) return;
                target[1] = target[2] = target[3] = target[0];
            }
            else if (literal(property, "background") || literal(property, "background-color"))
            {
                (void)color_value(value, style.background);
            }
            else if (literal(property, "color")) (void)color_value(value, style.color);
            else if (literal(property, "overflow") && literal(value, "hidden"))
                style.overflow_hidden = 1u;
            else if (literal(property, "font-size"))
            {
                float size = 0.0f;
                uint8_t kind = 0u;
                if (dimension(value, size, kind) && kind == 1u && size > 0.0f && size <= 256.0f)
                    style.font_size = (uint16_t)size;
            }
            else if (literal(property, "background-image")) style.background_image = declaration.value_id;
        }

        bool css_matches_document(const athena_dom_node_t& node, uint16_t rule_index) const
            ATHENA_NOEXCEPT
        {
            const uint16_t source_index = rules_[rule_index].source_index;
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
            {
                if (mappings_[index].document_id == node.document_id &&
                    mappings_[index].source_index == source_index &&
                    mappings_[index].kind == ATHENA_SOURCE_KIND_CSS) return true;
            }
            return false;
        }

        void apply_rules(uint16_t node_index, source_style& style) ATHENA_NOEXCEPT
        {
            const athena_dom_node_t& node = nodes_[node_index];
            uint16_t current_ids = 0u;
            uint16_t current_order = 0u;
            bool have = false;
            for (uint16_t index = 0u; index < parts_.size(); ++index)
            {
                const athena_css_selector_part_t& part = parts_[index];
                if (!css_matches_document(node, part.rule_index)) continue;
                const bool matches = part.id_name_id != ATHENA_INVALID_ID16 ?
                    id_matches(node, part.id_name_id) :
                    (part.tag_name_id != ATHENA_INVALID_ID16 && part.tag_name_id == node.name_id);
                if (!matches) continue;
                const uint16_t ids = part.id_name_id != ATHENA_INVALID_ID16 ? 1u : 0u;
                if (have && (ids < current_ids ||
                    (ids == current_ids && part.rule_index < current_order))) continue;
                for (uint16_t declaration = 0u; declaration < declarations_.size(); ++declaration)
                    if (declarations_[declaration].rule_index == part.rule_index)
                        apply_declaration(declarations_[declaration], style);
                current_ids = ids;
                current_order = part.rule_index;
                have = true;
            }
        }

        float width_of(const source_style& style, float parent_width) const
            ATHENA_NOEXCEPT
        {
            if (style.width_kind == 1u) return style.width > 0.0f ? style.width : 0.0f;
            if (style.width_kind == 2u)
            {
                const float width = parent_width * style.width * 0.01f;
                return width > 0.0f ? width : 0.0f;
            }
            return parent_width > 0.0f ? parent_width : 0.0f;
        }

        athena_status_t start_box(const athena_dom_node_t& node,
            const source_style& style, uint16_t node_index) ATHENA_NOEXCEPT
        {
            if (style.display == 0u || depth_ >= 64u || boxes_.size() == 65535u)
                return ATHENA_STATUS_OUT_OF_MEMORY;
            source_frame& parent = frames_[depth_ - 1u];
            const bool block = style.display == ATHENA_LAYOUT_DISPLAY_BLOCK;
            if (block && parent.cursor_x > parent.left)
            {
                parent.cursor_y += parent.line_height;
                parent.cursor_x = parent.left;
                parent.pending_space = 0u;
            }
            parent.pending_space = 0u;
            athena_layout_box_t box;
            memset(&box, 0, sizeof(box));
            float margin_top = style.margin[0];
            if (block && margin_top > parent.previous_margin_bottom)
                margin_top -= parent.previous_margin_bottom;
            else if (block) margin_top = 0.0f;
            box.x = (block ? parent.left : parent.cursor_x) + style.margin[3];
            box.y = parent.cursor_y + margin_top;
            box.width = width_of(style, parent.right - parent.left);
            box.height = style.height_kind == 1u ? style.height : 0.0f;
            memcpy(box.padding, style.padding, sizeof(box.padding));
            memcpy(box.margin, style.margin, sizeof(box.margin));
            box.background = style.background;
            box.color = style.color;
            box.node_index = node_index;
            box.parent = node.parent == ATHENA_INVALID_ID16 ? ATHENA_INVALID_ID16 :
                box_map_[node.parent];
            box.first_text = 0u;
            box.flags = style.display;
            box.font_size = style.font_size;
            source_frame next;
            next.style = style;
            next.box_index = boxes_.size();
            next.left = box.x + box.padding[3];
            next.right = box.x + box.width - box.padding[1];
            next.cursor_x = next.left;
            next.cursor_y = box.y + box.padding[0];
            next.line_height = (float)box.font_size;
            next.previous_margin_bottom = 0.0f;
            next.pending_space = 0u;
            box_map_[node_index] = next.box_index;
            const athena_status_t status = boxes_.push_back(box);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            clip_for_box_[next.box_index] = box.parent == ATHENA_INVALID_ID16 ?
                ATHENA_INVALID_ID16 : clip_for_box_[box.parent];
            if (style.overflow_hidden != 0u)
            {
                athena_paint_clip_t clip;
                memset(&clip, 0, sizeof(clip));
                clip.x = box.x;
                clip.y = box.y;
                clip.width = box.width;
                clip.height = box.height;
                clip.box_index = next.box_index;
                clip.parent = clip_for_box_[next.box_index];
                if (clip.parent != ATHENA_INVALID_ID16)
                    clip.depth = (uint16_t)(clips_[clip.parent].depth + 1u);
                clip_for_box_[next.box_index] = clips_.size();
                const athena_status_t clip_status = clips_.push_back(clip);
                if (clip_status != ATHENA_STATUS_SUCCESS) return clip_status;
            }
            frames_[depth_++] = next;
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t close_box() ATHENA_NOEXCEPT
        {
            if (depth_ <= 1u) return ATHENA_STATUS_INVALID_STATE;
            const source_frame& current = frames_[depth_ - 1u];
            athena_layout_box_t& box = boxes_[current.box_index];
            if (current.style.height_kind == 0u)
            {
                const float trailing_line = current.cursor_x > current.left ?
                    current.line_height : 0.0f;
                const float trailing_margin = depth_ > 2u ?
                    current.previous_margin_bottom : 0.0f;
                const float content_height = current.cursor_y - box.y + trailing_line -
                    trailing_margin + box.padding[2];
                const float minimum = current.style.display == ATHENA_LAYOUT_DISPLAY_BLOCK ?
                    box.padding[0] + box.padding[2] : (float)box.font_size +
                    box.padding[0] + box.padding[2];
                box.height = content_height > minimum ? content_height : minimum;
            }
            if (current.style.display == ATHENA_LAYOUT_DISPLAY_INLINE &&
                current.style.width_kind == 0u)
            {
                box.width = current.cursor_x - box.x + box.padding[1];
                if (box.width < 0.0f) box.width = 0.0f;
            }
            box.text_count = 0u;
            box.subtree_end = boxes_.size();
            --depth_;
            source_frame& parent = frames_[depth_ - 1u];
            parent.previous_margin_bottom =
                current.style.display == ATHENA_LAYOUT_DISPLAY_BLOCK ?
                    current.style.margin[2] : 0.0f;
            if (current.style.display == ATHENA_LAYOUT_DISPLAY_BLOCK)
            {
                parent.cursor_x = parent.left;
                parent.cursor_y = box.y + box.height + box.margin[2];
                parent.line_height = (float)box.font_size;
            }
            else
            {
                parent.cursor_x = box.x + box.width + box.margin[1];
                if ((float)box.font_size > parent.line_height)
                    parent.line_height = (float)box.font_size;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t build_layout() ATHENA_NOEXCEPT
        {
            profile_.struct_version = (uint16_t)ATHENA_LAYOUT_IMAGE_VERSION;
            profile_.profile = (uint16_t)ATHENA_LAYOUT_PROFILE_BASIC;
            profile_.viewport_width = config_.viewport_width;
            profile_.viewport_height = config_.viewport_height;
            profile_.font_size = config_.font_size;
            profile_.flags = 0u;
            profile_.reserved = 0u;
            athena_status_t status = box_map_.resize(nodes_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = clip_for_box_.resize(nodes_.size());
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                box_map_[index] = ATHENA_INVALID_ID16;
                clip_for_box_[index] = ATHENA_INVALID_ID16;
            }
            depth_ = 1u;
            frames_[0].box_index = ATHENA_INVALID_ID16;
            frames_[0].left = 0.0f;
            frames_[0].right = (float)config_.viewport_width;
            frames_[0].cursor_x = 0.0f;
            frames_[0].cursor_y = 0.0f;
            frames_[0].line_height = (float)config_.font_size;
            frames_[0].previous_margin_bottom = 0.0f;
            frames_[0].pending_space = 0u;
            memset(&frames_[0].style, 0, sizeof(frames_[0].style));
            frames_[0].style.font_size = config_.font_size;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                while (depth_ > 1u && index >= nodes_[boxes_[frames_[depth_ - 1u].box_index].node_index].subtree_end)
                {
                    status = close_box();
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                const athena_dom_node_t& node = nodes_[index];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
                    continue;
                const uint16_t inherited_font = depth_ > 1u ?
                    frames_[depth_ - 1u].style.font_size : config_.font_size;
                source_style style = default_style(node, inherited_font);
                if (depth_ > 1u) style.color = frames_[depth_ - 1u].style.color;
                apply_rules(index, style);
                if (style.display == 0u)
                {
                    index = (uint16_t)(node.subtree_end - 1u);
                    continue;
                }
                status = start_box(node, style, index);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            while (depth_ > 1u)
            {
                status = close_box();
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return boxes_.size() != 0u ? (athena_status_t)ATHENA_STATUS_SUCCESS :
                (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }

        athena_status_t append_command(uint16_t box_index, uint16_t source_index,
            uint32_t color, float x, float y, float width, float height, uint8_t kind)
            ATHENA_NOEXCEPT
        {
            if (commands_.size() == 65535u || box_index >= clip_for_box_.size())
                return ATHENA_STATUS_OUT_OF_MEMORY;
            athena_paint_command_t command;
            memset(&command, 0, sizeof(command));
            command.x = x;
            command.y = y;
            command.width = width;
            command.height = height;
            command.color = color;
            command.source_index = source_index;
            command.box_index = box_index;
            command.clip_index = clip_for_box_[box_index];
            command.kind = kind;
            return commands_.push_back(command);
        }

        athena_status_t build_paint() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < boxes_.size(); ++index)
            {
                const athena_layout_box_t& box = boxes_[index];
                if ((box.background & 0xFFu) != 0u && box.width > 0.0f && box.height > 0.0f)
                {
                    const athena_status_t status = append_command(index,
                        ATHENA_INVALID_ID16, box.background, box.x, box.y,
                        box.width, box.height, ATHENA_PAINT_RECT);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                const athena_dom_node_t& node = nodes_[box.node_index];
                source_style style = default_style(node, box.font_size);
                apply_rules(box.node_index, style);
                if (style.background_image != ATHENA_INVALID_ID16)
                {
                    athena_text_view_t value = string_view(style.background_image);
                    uint32_t begin = 0u;
                    uint32_t end = value.size;
                    if (end - begin < 5u || memcmp(value.data + begin, "url(", 4u) != 0 ||
                        value.data[end - 1u] != ')') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    begin += 4u;
                    --end;
                    while (begin < end && space((uint8_t)value.data[begin])) ++begin;
                    while (end > begin && space((uint8_t)value.data[end - 1u])) --end;
                    if (end - begin >= 2u && ((value.data[begin] == '\"' &&
                        value.data[end - 1u] == '\"') || (value.data[begin] == '\'' &&
                            value.data[end - 1u] == '\'')))
                    {
                        ++begin;
                        --end;
                    }
                    uint16_t resource = ATHENA_INVALID_ID16;
                    for (uint16_t source = 0u; source < sources_.size(); ++source)
                    {
                        if (sources_[source].kind == ATHENA_SOURCE_KIND_RESOURCE &&
                            same_bytes((const uint8_t*)sources_[source].path.data(),
                                sources_[source].path.size() - 1u,
                                (const uint8_t*)value.data + begin, end - begin))
                        {
                            resource = source;
                            break;
                        }
                    }
                    if (resource == ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const athena_status_t status = append_command(index, resource,
                        0xFFFFFFFFu, box.x, box.y, box.width, box.height, ATHENA_PAINT_IMAGE);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            for (uint16_t index = 0u; index < commands_.size(); ++index)
            {
                const athena_paint_command_t& command = commands_[index];
                const uint16_t atlas = command.kind == ATHENA_PAINT_IMAGE ?
                    command.source_index : ATHENA_INVALID_ID16;
                if (batches_.size() != 0u && batches_[batches_.size() - 1u].pipeline == command.kind &&
                    batches_[batches_.size() - 1u].atlas_page == atlas &&
                    batches_[batches_.size() - 1u].clip_index == command.clip_index)
                {
                    ++batches_[batches_.size() - 1u].command_count;
                    continue;
                }
                if (batches_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
                athena_paint_batch_t batch;
                memset(&batch, 0, sizeof(batch));
                batch.first_command = index;
                batch.command_count = 1u;
                batch.clip_index = command.clip_index;
                batch.atlas_page = atlas;
                batch.pipeline = command.kind;
                batch.blend = ATHENA_PAINT_BLEND_ALPHA;
                const athena_status_t status = batches_.push_back(batch);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t attach_metadata(athena_bake_config_t& config) ATHENA_NOEXCEPT
        {
            athena::vector<athena_source_record_t> sources(memory_);
            athena::vector<athena_resource_record_t> resources(memory_);
            athena::vector<athena_resource_lookup_t> lookup(memory_);
            athena::vector<uint8_t> strings(memory_);
            athena::vector<uint8_t> embedded(memory_);
            athena::vector<athena_resource_dependency_t> dependencies(memory_);
            athena::vector<athena_document_reference_t> references(memory_);
            athena::vector<athena_document_source_t> mappings(memory_);
            athena::vector<athena_document_record_t> documents(memory_);
            athena::vector<athena_source_map_t> maps(memory_);
            uint32_t embedded_cursor = 0u;
            uint32_t resource_cursor = 16u;
            for (uint16_t index = 1u; index < dependencies_.size(); ++index)
            {
                source_dependency value = std::move(dependencies_[index]);
                uint16_t position = index;
                while (position != 0u)
                {
                    const source_dependency& previous = dependencies_[position - 1u];
                    int order = compare_paths(previous.source, value.source);
                    if (order == 0) order = compare_paths(previous.target, value.target);
                    if (order < 0 || (order == 0 && previous.relation <= value.relation)) break;
                    dependencies_[position] = std::move(dependencies_[position - 1u]);
                    --position;
                }
                dependencies_[position] = std::move(value);
            }
            for (uint16_t index = 0u; index < sources_.size(); ++index)
            {
                source_file& file = sources_[index];
                if (file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
                {
                    if (resource_cursor > 0xFFFFFFFFu - file.bytes.size())
                        return ATHENA_STATUS_OUT_OF_MEMORY;
                    file.baked_offset = resource_cursor;
                    resource_cursor += file.bytes.size();
                    config.package_flags = (uint16_t)((config.package_flags &
                        (uint16_t)~ATHENA_PACKAGE_SELF_CONTAINED) |
                        ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
                }
                else if (file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME)
                {
                    config.package_flags = (uint16_t)((config.package_flags &
                        (uint16_t)~ATHENA_PACKAGE_SELF_CONTAINED) |
                        ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
                }
                const bool external_source = file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED ||
                    file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME;
                const bool embedded_source = !external_source &&
                    (file.resource_mode == ATHENA_RESOURCE_MODE_EMBEDDED ||
                        (config_.flags & (ATHENA_SOURCE_COMPILE_DEBUG_SOURCES |
                            ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES)) != 0u);
                athena_source_record_t source;
                memset(&source, 0, sizeof(source));
                source.content_id = file.content_id;
                source.path_offset = strings.size();
                source.source_offset = embedded_source ? embedded_cursor : 0u;
                source.source_size = file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME ?
                    file.external_size : file.bytes.size();
                source.path_size = file.path.size() - 1u;
                source.kind = (uint8_t)file.kind;
                source.flags = embedded_source ? (uint8_t)ATHENA_SOURCE_FLAG_EMBEDDED : 0u;
                if ((config_.flags & ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES) != 0u)
                    source.flags = (uint8_t)(source.flags | ATHENA_SOURCE_FLAG_RUNTIME);
                if (file.usage > 1u) source.flags = (uint8_t)(source.flags | ATHENA_SOURCE_FLAG_SHARED);
                if (file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
                    source.flags = (uint8_t)(source.flags | ATHENA_SOURCE_FLAG_EXTERNAL_BAKED);
                else if (file.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME)
                    source.flags = (uint8_t)(source.flags | ATHENA_SOURCE_FLAG_EXTERNAL_RUNTIME);
                athena_status_t status = add_record(sources, source);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = add_bytes(strings, (const uint8_t*)file.path.data(), file.path.size());
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (embedded_source)
                {
                    status = add_bytes(embedded, file.bytes.data(), file.bytes.size());
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    embedded_cursor += file.bytes.size();
                }
                athena_resource_record_t resource;
                memset(&resource, 0, sizeof(resource));
                resource.content_id = file.content_id;
                resource.data_offset = embedded_source ? source.source_offset : file.baked_offset;
                resource.data_size = source.source_size;
                resource.path_size = source.path_size;
                resource.source_index = index;
                resource.resource_index = index;
                resource.mode = file.resource_mode;
                resource.target_section_id = embedded_source ?
                    (uint16_t)ATHENA_PACKAGE_SECTION_SOURCES : 0u;
                resource.flags = file.usage > 1u ? (uint16_t)ATHENA_RESOURCE_FLAG_SHARED : 0u;
                resource.first_dependency_index = dependencies.size();
                for (uint16_t dependency = 0u; dependency < dependencies_.size(); ++dependency)
                {
                    const source_dependency& item = dependencies_[dependency];
                    if (same_text(item.source, view(file.path)))
                    {
                        uint16_t target = ATHENA_INVALID_ID16;
                        for (uint16_t candidate = 0u; candidate < sources_.size(); ++candidate)
                            if (same_text(sources_[candidate].path, view(item.target)))
                            {
                                target = candidate;
                                break;
                            }
                        if (target == ATHENA_INVALID_ID16) return ATHENA_STATUS_INVALID_ARGUMENT;
                        athena_resource_dependency_t record;
                        record.source_resource_index = index;
                        record.target_resource_index = target;
                        record.relation = item.relation;
                        record.reserved = 0u;
                        status = add_record(dependencies, record);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        ++resource.dependency_count;
                        if ((item.relation & ATHENA_RESOURCE_DEPENDENCY_PREFETCH) != 0u)
                        {
                            resource.flags = (uint16_t)(resource.flags |
                                ATHENA_RESOURCE_FLAG_PREFETCH);
                            config.package_flags = (uint16_t)(config.package_flags |
                                ATHENA_PACKAGE_REQUIRES_PRELOAD);
                        }
                    }
                }
                if (resource.dependency_count == 0u)
                    resource.first_dependency_index = 0u;
                athena_resource_lookup_t entry;
                entry.resource_index = index;
                entry.record_index = index;
                status = add_record(lookup, entry);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = add_record(resources, resource);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if ((config_.flags & ATHENA_SOURCE_COMPILE_DEBUG_SOURCES) != 0u)
                {
                    athena_source_map_t map;
                    memset(&map, 0, sizeof(map));
                    map.content_id = file.content_id;
                    map.target_offset = embedded_source ? source.source_offset : file.baked_offset;
                    map.source_offset = 0u;
                    map.line = 1u;
                    map.column = 1u;
                    map.target_section_id = embedded_source ?
                        (uint16_t)ATHENA_PACKAGE_SECTION_SOURCES : 0u;
                    map.source_index = index;
                    status = add_record(maps, map);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            for (uint16_t index = 0u; index < documents_.size(); ++index)
            {
                const source_document& document = documents_[index];
                athena_document_record_t record = document.record;
                bool name_stored = false;
                for (uint16_t source = 0u; source < sources.size(); ++source)
                {
                    if (same_text(sources_[source].path, view(document.name)))
                    {
                        record.name_offset = sources[source].path_offset;
                        name_stored = true;
                        break;
                    }
                }
                if (!name_stored)
                {
                    record.name_offset = strings.size();
                    const athena_status_t status = add_bytes(strings,
                        (const uint8_t*)document.name.data(), document.name.size());
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                for (uint16_t mapping = record.first_source_index;
                    mapping < record.first_source_index + record.source_count; ++mapping)
                {
                    const athena_document_source_t& source = mappings_[mapping];
                    if (sources_[source.source_index].usage <= 1u) continue;
                    if (source.kind == ATHENA_SOURCE_KIND_CSS)
                        record.flags = (uint16_t)(record.flags | ATHENA_DOCUMENT_FLAG_SHARED_STYLES);
                    else if (source.kind == ATHENA_SOURCE_KIND_RESOURCE)
                        record.flags = (uint16_t)(record.flags | ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES);
                }
                const athena_status_t document_status = add_record(documents, record);
                if (document_status != ATHENA_STATUS_SUCCESS) return document_status;
            }
            for (uint16_t index = 0u; index < mappings_.size(); ++index)
            {
                const athena_status_t status = add_record(mappings, mappings_[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            for (uint16_t index = 0u; index < references_.size(); ++index)
            {
                const source_reference& reference = references_[index];
                athena_document_reference_t record;
                memset(&record, 0, sizeof(record));
                record.source_document_id = document_remap_[reference.source_document_id];
                record.relation = ATHENA_DOCUMENT_RELATION_NAVIGATION;
                record.source_index = documents_[document_remap_[reference.source_document_id]].record.html_source_index;
                record.target_document_id = ATHENA_INVALID_ID16;
                for (uint16_t target = 0u; target < documents_.size(); ++target)
                    if (same_text(documents_[target].name, view(reference.target)))
                    {
                        record.target_document_id = documents_[target].record.document_id;
                        break;
                    }
                if (record.target_document_id == ATHENA_INVALID_ID16)
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                const athena_status_t status = add_record(references, record);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            for (uint16_t index = 1u; index < references.size(); ++index)
            {
                const athena_document_reference_t value = references[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_document_reference_t& previous = references[position - 1u];
                    if (previous.source_document_id < value.source_document_id ||
                        (previous.source_document_id == value.source_document_id &&
                            (previous.target_document_id < value.target_document_id ||
                                (previous.target_document_id == value.target_document_id &&
                                    previous.source_index <= value.source_index)))) break;
                    references[position] = previous;
                    --position;
                }
                references[position] = value;
            }
            for (uint16_t index = 1u; index < lookup.size(); ++index)
            {
                const athena_resource_lookup_t value = lookup[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_resource_record_t& previous = resources[lookup[position - 1u].record_index];
                    const athena_resource_record_t& current = resources[value.record_index];
                    if (previous.content_id < current.content_id ||
                        (previous.content_id == current.content_id &&
                            previous.resource_index <= current.resource_index)) break;
                    lookup[position] = lookup[position - 1u];
                    --position;
                }
                lookup[position] = value;
            }
            athena_status_t status = add_records(ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, sources);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_byte_section(ATHENA_PACKAGE_SECTION_SOURCE_STRINGS,
                    strings.data(), strings.size());
            if (status == ATHENA_STATUS_SUCCESS && embedded.size() != 0u)
                status = add_byte_section(ATHENA_PACKAGE_SECTION_SOURCES,
                    embedded.data(), embedded.size(),
                    (config_.flags & ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES) != 0u ?
                        (uint16_t)ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE : 0u);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_records(ATHENA_PACKAGE_SECTION_RESOURCES, resources);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_records(ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP, lookup, 4u);
            if (status == ATHENA_STATUS_SUCCESS && dependencies.size() != 0u)
                status = add_records(ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES, dependencies);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_records(ATHENA_PACKAGE_SECTION_DOCUMENTS, documents);
            if (status == ATHENA_STATUS_SUCCESS && references.size() != 0u)
                status = add_records(ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES, references);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_records(ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES, mappings, 4u);
            if (status == ATHENA_STATUS_SUCCESS && maps.size() != 0u)
                status = add_records(ATHENA_PACKAGE_SECTION_SOURCE_MAPS, maps);
            if ((config_.flags & ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES) != 0u)
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_HAS_RUNTIME_SOURCES);
            if (resource_cursor != 16u)
                config.package_flags = (uint16_t)((config.package_flags &
                    (uint16_t)~ATHENA_PACKAGE_SELF_CONTAINED) |
                    ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
            return status;
        }

        athena::monotonic_buffer_resource& memory_;
        athena_source_compile_config_t config_;
        athena::vector<source_file> sources_;
        athena::vector<source_document> documents_;
        athena::vector<athena_document_source_t> mappings_;
        athena::vector<source_reference> references_;
        athena::vector<source_dependency> dependencies_;
        athena::vector<source_string> strings_;
        athena::vector<athena_interned_string_t> string_table_;
        athena::chunked_vector<uint8_t> string_pool_;
        athena::vector<uint16_t> remap_;
        athena::vector<athena_dom_node_t> nodes_;
        athena::vector<athena_dom_attribute_t> attributes_;
        athena::vector<athena_css_rule_t> rules_;
        athena::vector<athena_css_selector_part_t> parts_;
        athena::vector<athena_css_declaration_t> declarations_;
        athena::vector<athena_css_lookup_t> lookup_;
        athena::vector<athena_dom_id_lookup_t> id_lookup_;
        athena::vector<uint16_t> classes_;
        athena::vector<source_section> sections_;
        athena::vector<athena_semantic_chunk_t> chunks_;
        athena::chunked_vector<uint8_t> stream_bytes_;
        athena::vector<athena_layout_box_t> boxes_;
        athena::vector<athena_layout_text_t> texts_;
        athena::vector<athena_layout_glyph_t> glyphs_;
        athena::vector<uint16_t> box_map_;
        athena::vector<uint16_t> clip_for_box_;
        athena::vector<athena_paint_command_t> commands_;
        athena::vector<athena_paint_batch_t> batches_;
        athena::vector<athena_paint_clip_t> clips_;
        athena_layout_profile_t profile_;
        uint16_t current_document_;
        uint16_t default_document_;
        uint16_t document_remap_[256];
        source_frame frames_[64];
        uint16_t depth_;
        uint32_t stream_size_;
        bool ready_;
    };

    struct source_session_state
    {
        athena::callback_memory_resource upstream;
        athena::monotonic_buffer_resource memory;
        source_compiler compiler;
        uint8_t cancelled;
        uint8_t finished;

        explicit source_session_state(const athena_source_compile_config_t& config,
            uint32_t state_bytes) ATHENA_NOEXCEPT
            : upstream((athena::allocate_callback_t)config.allocate,
                  (athena::deallocate_callback_t)config.deallocate, config.user_data),
              memory(static_cast<uint8_t*>(config.memory) + state_bytes,
                  config.memory_size - state_bytes,
                  (config.flags & ATHENA_SOURCE_COMPILE_REALLOCATION) != 0u ? &upstream : 0),
              compiler(memory, config), cancelled(0u), finished(0u)
        {
        }
    };
}
}
#endif

athena_source_compile_config_t athena_source_compile_config_create(void) ATHENA_NOEXCEPT
{
    athena_source_compile_config_t config;
    memset(&config, 0, sizeof(config));
    config.struct_size = (uint16_t)sizeof(config);
    config.struct_version = (uint16_t)ATHENA_SOURCE_COMPILE_CONFIG_VERSION;
    config.html_profile = (uint16_t)ATHENA_HTML_PROFILE_HTML_5_3;
    config.css_profile = (uint16_t)ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST;
    config.viewport_width = 640u;
    config.viewport_height = 480u;
    config.font_size = 16u;
    config.flags = (uint16_t)(ATHENA_SOURCE_COMPILE_SEMANTIC |
        ATHENA_SOURCE_COMPILE_LAYOUT | ATHENA_SOURCE_COMPILE_PAINT);
    config.document_count = 1u;
    config.default_document_id = 0u;
    config.payload_alignment = 64u;
    config.chunk_bytes = 256u;
    return config;
}

#if ATHENA_SOURCE_COMPILE_ENABLED && ATHENA_BAKER_ENABLED && \
    ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED && \
    ATHENA_LAYOUT_ENABLED && ATHENA_PAINT_ENABLED && defined(__cplusplus)
static athena::detail::source_session_state* athena_detail_source_state(
    athena_source_session_t* session) ATHENA_NOEXCEPT
{
    return session != 0 && session->state != 0 &&
        session->struct_size == sizeof(athena_source_session_t) &&
        session->struct_version == ATHENA_SOURCE_SESSION_VERSION ?
        (athena::detail::source_session_state*)session->state : 0;
}

athena_status_t athena_source_compile_init(athena_source_session_t* session,
    const athena_source_compile_config_t* config) ATHENA_NOEXCEPT
{
    if (session == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    memset(session, 0, sizeof(*session));
    if (config == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (config->html_profile != ATHENA_HTML_PROFILE_HTML_5_3 ||
        config->css_profile != ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST)
        return ATHENA_STATUS_NOT_COMPILED;
#if !ATHENA_REALLOCATION_ENABLED
    if ((config->flags & ATHENA_SOURCE_COMPILE_REALLOCATION) != 0u)
        return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_CPU_STREAMING_ENABLED || !ATHENA_SEMANTIC_STREAM_ENABLED
    if ((config->flags & ATHENA_SOURCE_COMPILE_STREAM) != 0u)
        return ATHENA_STATUS_NOT_COMPILED;
#endif
    if (config->memory == 0 ||
        config->struct_size != sizeof(athena_source_compile_config_t) ||
        config->struct_version != ATHENA_SOURCE_COMPILE_CONFIG_VERSION ||
        config->document_count == 0u || config->document_count > 256u ||
        config->default_document_id >= config->document_count ||
        config->payload_alignment == 0u || config->payload_alignment > 64u ||
        (config->payload_alignment & (config->payload_alignment - 1u)) != 0u ||
        (config->flags & (uint16_t)~(ATHENA_SOURCE_COMPILE_SEMANTIC |
            ATHENA_SOURCE_COMPILE_LAYOUT | ATHENA_SOURCE_COMPILE_PAINT |
            ATHENA_SOURCE_COMPILE_DEBUG_SOURCES | ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES |
            ATHENA_SOURCE_COMPILE_STREAM | ATHENA_SOURCE_COMPILE_REALLOCATION)) != 0u ||
        (config->flags & ATHENA_SOURCE_COMPILE_SEMANTIC) == 0u ||
        ((config->flags & ATHENA_SOURCE_COMPILE_STREAM) != 0u &&
            (config->chunk_bytes == 0u ||
                (config->flags & (ATHENA_SOURCE_COMPILE_LAYOUT |
                    ATHENA_SOURCE_COMPILE_PAINT)) != 0u)) ||
        ((config->flags & ATHENA_SOURCE_COMPILE_REALLOCATION) != 0u &&
            (config->allocate == 0 || config->deallocate == 0)))
        return ATHENA_STATUS_INVALID_ARGUMENT;
    const uint16_t alignment = (uint16_t)ATHENA_ALIGNOF(athena::detail::source_session_state);
    const uint32_t state_bytes = (uint32_t)(sizeof(athena::detail::source_session_state) +
        alignment - 1u) & ~(uint32_t)(alignment - 1u);
    if (((uintptr_t)config->memory & (uintptr_t)(alignment - 1u)) != 0u)
        return ATHENA_STATUS_INVALID_ARGUMENT;
    if (config->memory_size <= state_bytes) return ATHENA_STATUS_OUT_OF_MEMORY;
    athena::detail::source_session_state* state =
        new (config->memory) athena::detail::source_session_state(*config, state_bytes);
    if (!state->compiler.ready())
    {
        state->~source_session_state();
        return ATHENA_STATUS_OUT_OF_MEMORY;
    }
    session->state = state;
    session->struct_size = (uint16_t)sizeof(*session);
    session->struct_version = (uint16_t)ATHENA_SOURCE_SESSION_VERSION;
    session->flags = config->flags;
    session->stats.memory_high_water = state->memory.stats().peak_bytes;
    return ATHENA_STATUS_SUCCESS;
}

athena_status_t athena_source_compile_add_document(athena_source_session_t* session,
    const athena_source_document_t* document, uint16_t* document_id) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0 || document == 0 || document_id == 0)
        return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    return state->compiler.add_document(document->name, document_id);
}

athena_status_t athena_source_compile_set_default(athena_source_session_t* session,
    athena_text_view_t name) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    return state->compiler.set_default(name);
}

athena_status_t athena_source_compile_add_source(athena_source_session_t* session,
    const athena_source_input_t* input, uint16_t* source_index) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0 || input == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    return state->compiler.add_source(*input, source_index);
}

athena_status_t athena_source_compile_add_reference(athena_source_session_t* session,
    const athena_source_reference_t* reference) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0 || reference == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    return state->compiler.add_reference(reference->target);
}

athena_status_t athena_source_compile_add_dependency(athena_source_session_t* session,
    const athena_source_dependency_t* dependency) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0 || dependency == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    return state->compiler.add_dependency(dependency->source, dependency->target,
        dependency->relation);
}

athena_status_t athena_source_compile_finish(athena_source_session_t* session,
    athena_source_output_t* output) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0 || output == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    if (state->cancelled != 0u) return ATHENA_STATUS_CANCELLED;
    if (state->finished != 0u) return ATHENA_STATUS_INVALID_STATE;
    state->finished = 1u;
    output->package_size = 0u;
    output->resource_size = 0u;
    output->chunk_size = 0u;
    output->payload_alignment = 0u;
    const athena_status_t status = state->compiler.build(output);
    session->stats.output_size = output->package_size;
    session->stats.memory_high_water = state->memory.stats().peak_bytes +
        state->upstream.stats().peak_bytes;
    session->stats.source_bytes = state->compiler.source_bytes();
    session->stats.source_count = state->compiler.source_count();
    session->stats.document_count = state->compiler.document_count();
    session->stats.section_count = state->compiler.section_count();
    const uint32_t allocations = state->memory.stats().allocations +
        state->upstream.stats().allocations;
    session->stats.allocation_count = (uint16_t)(allocations > 65535u ? 65535u : allocations);
    return status;
}

athena_status_t athena_source_compile_cancel(athena_source_session_t* session)
    ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0) return ATHENA_STATUS_INVALID_ARGUMENT;
    state->cancelled = 1u;
    session->flags = (uint16_t)(session->flags | ATHENA_SOURCE_COMPILE_CANCELLED);
    return ATHENA_STATUS_SUCCESS;
}

void athena_source_compile_release(athena_source_session_t* session) ATHENA_NOEXCEPT
{
    athena::detail::source_session_state* state = athena_detail_source_state(session);
    if (state == 0)
    {
        if (session != 0) memset(session, 0, sizeof(*session));
        return;
    }
    state->~source_session_state();
    session->state = 0;
    memset(&session->stats, 0, sizeof(session->stats));
    session->struct_size = 0u;
    session->struct_version = 0u;
    session->flags = 0u;
    session->reserved = 0u;
}

#else
athena_status_t athena_source_compile_init(athena_source_session_t* session,
    const athena_source_compile_config_t* config) ATHENA_NOEXCEPT
{
    (void)session;
    (void)config;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_add_document(athena_source_session_t* session,
    const athena_source_document_t* document, uint16_t* document_id) ATHENA_NOEXCEPT
{
    (void)session;
    (void)document;
    (void)document_id;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_set_default(athena_source_session_t* session,
    athena_text_view_t name) ATHENA_NOEXCEPT
{
    (void)session;
    (void)name;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_add_source(athena_source_session_t* session,
    const athena_source_input_t* input, uint16_t* source_index) ATHENA_NOEXCEPT
{
    (void)session;
    (void)input;
    (void)source_index;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_add_reference(athena_source_session_t* session,
    const athena_source_reference_t* reference) ATHENA_NOEXCEPT
{
    (void)session;
    (void)reference;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_add_dependency(athena_source_session_t* session,
    const athena_source_dependency_t* dependency) ATHENA_NOEXCEPT
{
    (void)session;
    (void)dependency;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_finish(athena_source_session_t* session,
    athena_source_output_t* output) ATHENA_NOEXCEPT
{
    (void)session;
    (void)output;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

athena_status_t athena_source_compile_cancel(athena_source_session_t* session)
    ATHENA_NOEXCEPT
{
    (void)session;
    return (athena_status_t)ATHENA_STATUS_NOT_COMPILED;
}

void athena_source_compile_release(athena_source_session_t* session) ATHENA_NOEXCEPT
{
    if (session != 0) memset(session, 0, sizeof(*session));
}
#endif

/* ======================== END SECTION 34 ================================== */
#endif

#endif
