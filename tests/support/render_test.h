#ifndef ATHENA_TESTS_RENDER_TEST_H
#define ATHENA_TESTS_RENDER_TEST_H

#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ATHENA_TEST_RENDER_WIDTH 640u
#define ATHENA_TEST_RENDER_HEIGHT 480u
#define ATHENA_TEST_RENDER_STRIDE (ATHENA_TEST_RENDER_WIDTH * 4u)
#define ATHENA_TEST_RENDER_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * ATHENA_TEST_RENDER_HEIGHT)
#define ATHENA_TEST_RENDER_PACKAGE_CAPACITY 16384u
#if defined(_MSC_VER) && !defined(__cplusplus)
    #define ATHENA_TEST_RENDER_INLINE __inline
#else
    #define ATHENA_TEST_RENDER_INLINE inline
#endif

typedef struct athena_test_render_buffer_t
{
    uint8_t* allocation;
    uint8_t* data;
} athena_test_render_buffer_t;

typedef struct athena_test_render_io_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint32_t cursor;
    uint16_t read_calls;
} athena_test_render_io_t;

static ATHENA_TEST_RENDER_INLINE void athena_test_render_free(athena_test_render_buffer_t* buffer)
{
    free(buffer->allocation);
    buffer->allocation = 0;
    buffer->data = 0;
}

static ATHENA_TEST_RENDER_INLINE int athena_test_render_allocate(athena_test_render_buffer_t* buffer,
    uint32_t bytes, uint16_t alignment)
{
    uintptr_t address;
    buffer->allocation = (uint8_t*)malloc((size_t)bytes + alignment - 1u);
    if (buffer->allocation == 0)
    {
        buffer->data = 0;
        return 0;
    }
    address = ((uintptr_t)buffer->allocation + alignment - 1u) &
        ~(uintptr_t)(alignment - 1u);
    buffer->data = (uint8_t*)address;
    return 1;
}

static ATHENA_TEST_RENDER_INLINE size_t athena_test_render_read(void* user_data, void* destination,
    uint32_t bytes)
{
    athena_test_render_io_t* io = (athena_test_render_io_t*)user_data;
    if (bytes > io->size - io->cursor)
    {
        bytes = io->size - io->cursor;
    }
    memcpy(destination, io->bytes + io->cursor, bytes);
    io->cursor += bytes;
    ++io->read_calls;
    return bytes;
}

static ATHENA_TEST_RENDER_INLINE athena_status_t athena_test_render_open(const char* path, uint8_t* bytes,
    uint32_t capacity, athena_package_t* package, athena_paint_frame_t* frame,
    athena_test_render_io_t* io)
{
    FILE* file = fopen(path, "rb");
    size_t size;
    athena_package_reader_t reader;
    athena_status_t status;
    if (file == 0)
    {
        return ATHENA_STATUS_IO_ERROR;
    }
    size = fread(bytes, 1u, capacity, file);
    if ((size <= ATHENA_BINARY_HEADER_SIZE) || !feof(file) || ferror(file))
    {
        fclose(file);
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }
    fclose(file);
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = (uint32_t)size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    status = athena_package_load(&reader, package);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        return status;
    }
    if ((package->read_calls != 2u) || (io->read_calls != 2u))
    {
        return ATHENA_STATUS_IO_ERROR;
    }
    return athena_paint_open(package, 0, frame);
}

static ATHENA_TEST_RENDER_INLINE uint32_t athena_test_render_hash(const athena_render_target_t* target)
{
    return athena_bake_content_id(target->pixels,
        target->stride_bytes * target->height);
}

static ATHENA_TEST_RENDER_INLINE int athena_test_render_pixel(const athena_render_target_t* target,
    uint16_t x, uint16_t y, uint32_t expected)
{
    const uint8_t* pixel;
    if ((x >= target->width) || (y >= target->height))
    {
        return 0;
    }
    pixel = target->pixels + (size_t)y * target->stride_bytes + (size_t)x * 4u;
    return (pixel[0] == (uint8_t)(expected >> 24u)) &&
        (pixel[1] == (uint8_t)(expected >> 16u)) &&
        (pixel[2] == (uint8_t)(expected >> 8u)) &&
        (pixel[3] == (uint8_t)expected);
}

static ATHENA_TEST_RENDER_INLINE uint32_t athena_test_render_pack(const uint8_t* rgba)
{
    return ((uint32_t)rgba[0] << 24u) | ((uint32_t)rgba[1] << 16u) |
        ((uint32_t)rgba[2] << 8u) | rgba[3];
}

static ATHENA_TEST_RENDER_INLINE uint8_t athena_test_render_multiply(uint8_t source, uint8_t tint)
{
    return (uint8_t)(((uint16_t)source * tint + 127u) / 255u);
}

static ATHENA_TEST_RENDER_INLINE uint8_t athena_test_render_blend(uint8_t source, uint8_t destination,
    uint8_t alpha)
{
    return (uint8_t)(((uint16_t)source * alpha +
        (uint16_t)destination * (uint16_t)(255u - alpha) + 127u) / 255u);
}

static ATHENA_TEST_RENDER_INLINE uint32_t athena_test_render_image_color(uint32_t source, uint32_t tint,
    uint32_t background)
{
    uint8_t result[4];
    uint8_t channel;
    for (channel = 0u; channel < 3u; ++channel)
    {
        const uint8_t shift = (uint8_t)(24u - channel * 8u);
        result[channel] = athena_test_render_blend(athena_test_render_multiply(
            (uint8_t)(source >> shift), (uint8_t)(tint >> shift)),
            (uint8_t)(background >> shift), athena_test_render_multiply(
                (uint8_t)source, (uint8_t)tint));
    }
    result[3] = 255u;
    return athena_test_render_pack(result);
}

#endif
