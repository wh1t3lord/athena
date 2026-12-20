#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <string.h>

#if defined(__cplusplus)
    #define ATHENA_TEST_MODE "C++"
#else
    #define ATHENA_TEST_MODE "C99"
#endif

#define ATHENA_TEST_CHECK(expression)                                \
    if (!(expression))                                               \
    {                                                                \
        printf("paint %s check failed at line %d\n",               \
            ATHENA_TEST_MODE, __LINE__);                             \
        return 1;                                                    \
    }                                                                \
    else                                                             \
        ((void)0)

typedef struct io_state_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint32_t cursor;
    uint16_t read_calls;
} io_state_t;

typedef struct expected_command_t
{
    uint16_t box;
    uint16_t source;
    uint16_t clip;
    uint32_t color;
    float x;
    float y;
    float width;
    float height;
    uint8_t kind;
} expected_command_t;

static size_t read_callback(void* user_data, void* destination, uint32_t bytes)
{
    io_state_t* io = (io_state_t*)user_data;
    if (bytes > io->size - io->cursor)
    {
        bytes = io->size - io->cursor;
    }
    memcpy(destination, io->bytes + io->cursor, bytes);
    io->cursor += bytes;
    ++io->read_calls;
    return bytes;
}

static athena_status_t load_package(const uint8_t* bytes, uint32_t size,
    athena_package_t* package, io_state_t* io)
{
    athena_package_reader_t reader;
    memset(&reader, 0, sizeof(reader));
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = size;
    reader.memory = (void*)(bytes + ATHENA_BINARY_HEADER_SIZE);
    reader.memory_size = size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = read_callback;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    return athena_package_load(&reader, package);
}

static uint8_t* record_at(athena_package_t* package, uint16_t section_id,
    uint16_t index, uint16_t stride)
{
    athena_package_section_t section;
    if (!athena_package_section_find(&package->header, package->payload,
            section_id, &section))
    {
        return 0;
    }
    return (uint8_t*)(package->payload + section.offset + (uint32_t)index * stride);
}

static int open_invalid(athena_package_t* package, athena_paint_frame_t* frame)
{
    return (athena_paint_open(package, 0, frame) == ATHENA_STATUS_UNSUPPORTED_FORMAT) &&
        (frame->struct_size == 0u) && (frame->layout.package == 0);
}

static int command_is(const athena_paint_frame_t* frame, uint16_t index,
    const expected_command_t* expected)
{
    athena_paint_command_t command;
    return athena_paint_command(frame, index, &command) &&
        (command.box_index == expected->box) &&
        (command.source_index == expected->source) &&
        (command.clip_index == expected->clip) && (command.color == expected->color) &&
        (command.x == expected->x) && (command.y == expected->y) &&
        (command.width == expected->width) && (command.height == expected->height) &&
        (command.kind == expected->kind) && (command.flags == 0u) &&
        (command.reserved == 0u);
}

static int malformed_commands(athena_package_t* package, athena_paint_frame_t* frame)
{
    athena_paint_command_t command;
    uint8_t* data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT, 6u,
        (uint16_t)sizeof(command));
    if (data == 0) return 0;
    memcpy(&command, data, sizeof(command));
    command.clip_index = ATHENA_INVALID_ID16;
    memcpy(data, &command, sizeof(command));
    if (!open_invalid(package, frame)) return 0;
    command.clip_index = 0u;
    memcpy(data, &command, sizeof(command));
    if (athena_paint_open(package, 0, frame) != ATHENA_STATUS_SUCCESS) return 0;

    data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT, 9u,
        (uint16_t)sizeof(command));
    memcpy(&command, data, sizeof(command));
    command.source_index = ATHENA_INVALID_ID16;
    memcpy(data, &command, sizeof(command));
    if (!open_invalid(package, frame)) return 0;
    command.source_index = 2u;
    memcpy(data, &command, sizeof(command));
    if (athena_paint_open(package, 0, frame) != ATHENA_STATUS_SUCCESS) return 0;

    data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT, 1u,
        (uint16_t)sizeof(command));
    memcpy(&command, data, sizeof(command));
    command.source_index = ATHENA_INVALID_ID16;
    memcpy(data, &command, sizeof(command));
    if (!open_invalid(package, frame)) return 0;
    command.source_index = 0u;
    memcpy(data, &command, sizeof(command));
    return athena_paint_open(package, 0, frame) == ATHENA_STATUS_SUCCESS;
}

static int malformed_batches(athena_package_t* package, athena_paint_frame_t* frame)
{
    athena_paint_batch_t batch;
    uint8_t* data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT_BATCHES, 0u,
        (uint16_t)sizeof(batch));
    if (data == 0) return 0;
    memcpy(&batch, data, sizeof(batch));
    batch.first_command = 1u;
    memcpy(data, &batch, sizeof(batch));
    if (!open_invalid(package, frame)) return 0;
    batch.first_command = 0u;
    memcpy(data, &batch, sizeof(batch));
    if (athena_paint_open(package, 0, frame) != ATHENA_STATUS_SUCCESS) return 0;

    data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT_BATCHES, 4u,
        (uint16_t)sizeof(batch));
    memcpy(&batch, data, sizeof(batch));
    batch.atlas_page = 1u;
    memcpy(data, &batch, sizeof(batch));
    if (!open_invalid(package, frame)) return 0;
    batch.atlas_page = 2u;
    memcpy(data, &batch, sizeof(batch));
    return athena_paint_open(package, 0, frame) == ATHENA_STATUS_SUCCESS;
}

static int malformed_clip(athena_package_t* package, athena_paint_frame_t* frame)
{
    athena_paint_clip_t clip;
    uint8_t* data = record_at(package, ATHENA_PACKAGE_SECTION_PAINT_CLIPS, 1u,
        (uint16_t)sizeof(clip));
    if (data == 0) return 0;
    memcpy(&clip, data, sizeof(clip));
    clip.parent = ATHENA_INVALID_ID16;
    memcpy(data, &clip, sizeof(clip));
    if (!open_invalid(package, frame)) return 0;
    clip.parent = 0u;
    memcpy(data, &clip, sizeof(clip));
    return athena_paint_open(package, 0, frame) == ATHENA_STATUS_SUCCESS;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[8192];
    size_t file_size;
    athena_package_t package;
    io_state_t io;
    athena_paint_frame_t frame;
    const expected_command_t expected[15] = {
        {1u, 65535u, 65535u, 0x202020FFu, 8.0f, 8.0f, 624.0f, 144.0f, 0u},
        {2u, 0u, 65535u, 0xFF0000FFu, 8.0f, 24.0f, 56.0f, 16.0f, 1u},
        {3u, 1u, 65535u, 0x0000FFFFu, 64.0f, 24.0f, 48.0f, 16.0f, 1u},
        {2u, 2u, 65535u, 0xFF0000FFu, 112.0f, 24.0f, 8.0f, 16.0f, 1u},
        {2u, 3u, 65535u, 0xFF0000FFu, 120.0f, 24.0f, 40.0f, 16.0f, 1u},
        {4u, 65535u, 0u, 0x404040FFu, 12.0f, 56.0f, 616.0f, 64.0f, 0u},
        {5u, 4u, 0u, 0xFF0000FFu, 16.0f, 76.0f, 56.0f, 16.0f, 1u},
        {6u, 5u, 0u, 0x0000FFFFu, 72.0f, 76.0f, 32.0f, 16.0f, 1u},
        {5u, 6u, 0u, 0xFF0000FFu, 104.0f, 76.0f, 8.0f, 16.0f, 1u},
        {7u, 2u, 0u, 0xFFFFFFFFu, 18.0f, 108.0f, 32.0f, 16.0f, 2u},
        {8u, 2u, 0u, 0xFFFFFFFFu, 18.0f, 126.0f, 32.0f, 16.0f, 2u},
        {9u, 1u, 1u, 0xFFFFFFFFu, 18.0f, 144.0f, 32.0f, 16.0f, 2u},
        {10u, 7u, 65535u, 0xFF0000FFu, 8.0f, 136.0f, 40.0f, 16.0f, 1u},
        {10u, 8u, 65535u, 0xFF0000FFu, 48.0f, 136.0f, 8.0f, 16.0f, 1u},
        {10u, 9u, 65535u, 0xFF0000FFu, 56.0f, 136.0f, 40.0f, 16.0f, 1u}
    };
    const athena_paint_batch_t expected_batches[7] = {
        {0u, 1u, 65535u, 65535u, 0u, 1u, 0u},
        {1u, 4u, 65535u, 65535u, 1u, 1u, 0u},
        {5u, 1u, 0u, 65535u, 0u, 1u, 0u},
        {6u, 3u, 0u, 65535u, 1u, 1u, 0u},
        {9u, 2u, 0u, 2u, 2u, 1u, 0u},
        {11u, 1u, 1u, 1u, 2u, 1u, 0u},
        {12u, 3u, 65535u, 65535u, 1u, 1u, 0u}
    };
    if (argc != 2)
    {
        return 1;
    }
    {
        FILE* file = fopen(argv[1], "rb");
        ATHENA_TEST_CHECK(file != 0);
        file_size = fread(bytes, 1u, sizeof(bytes), file);
        fclose(file);
    }
    ATHENA_TEST_CHECK(file_size == 5504u);
    ATHENA_TEST_CHECK(athena_bake_content_id(bytes, (uint32_t)file_size) ==
        0x79B5E5E0u);
    ATHENA_TEST_CHECK(load_package(bytes, (uint32_t)file_size, &package, &io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ATHENA_TEST_CHECK(athena_paint_open(0, 0, &frame) == ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_paint_open(&package, 0, 0) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_paint_open(&package, 0, &frame) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(frame.struct_size == sizeof(athena_paint_frame_t));
    ATHENA_TEST_CHECK(frame.struct_version == ATHENA_PAINT_FRAME_VERSION);
    ATHENA_TEST_CHECK(frame.commands.count == 15u && frame.batches.count == 7u &&
        frame.clips.count == 2u);
    ATHENA_TEST_CHECK(frame.commands.stride == sizeof(athena_paint_command_t) &&
        frame.batches.stride == sizeof(athena_paint_batch_t) &&
        frame.clips.stride == sizeof(athena_paint_clip_t));
    ATHENA_TEST_CHECK(frame.layout.boxes.count == 11u && frame.layout.texts.count == 10u &&
        frame.layout.glyphs.count == 42u);
    {
        athena_feature_set_t features = athena_get_compiled_features();
        ATHENA_TEST_CHECK((features.words[ATHENA_FEATURE_PAINT /
            ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)((uint16_t)1u <<
            (ATHENA_FEATURE_PAINT % ATHENA_FEATURE_BITS_PER_WORD))) != 0u);
    }
    for (uint16_t index = 0u; index < 15u; ++index)
    {
        ATHENA_TEST_CHECK(command_is(&frame, index, &expected[index]));
        if (expected[index].kind == ATHENA_PAINT_TEXT)
        {
            athena_package_section_view_t glyphs;
            athena_layout_text_t text;
            ATHENA_TEST_CHECK(athena_layout_text(&frame.layout,
                expected[index].source, &text));
            ATHENA_TEST_CHECK(athena_paint_glyphs(&frame, index, &glyphs) ==
                ATHENA_STATUS_SUCCESS);
            ATHENA_TEST_CHECK(glyphs.count == text.glyph_count &&
                glyphs.data == frame.layout.glyphs.data +
                    (size_t)text.first_glyph * sizeof(athena_layout_glyph_t));
        }
        else
        {
            athena_package_section_view_t glyphs;
            ATHENA_TEST_CHECK(athena_paint_glyphs(&frame, index, &glyphs) ==
                ATHENA_STATUS_UNSUPPORTED_FEATURE);
        }
    }
    {
        athena_paint_command_t command;
        athena_paint_batch_t batch;
        athena_paint_clip_t clip;
        ATHENA_TEST_CHECK(!athena_paint_command(&frame, 15u, &command));
        ATHENA_TEST_CHECK(!athena_paint_batch(&frame, 7u, &batch));
        ATHENA_TEST_CHECK(!athena_paint_clip(&frame, 2u, &clip));
    }
    for (uint16_t index = 0u; index < 7u; ++index)
    {
        athena_paint_batch_t batch;
        athena_package_section_view_t commands;
        ATHENA_TEST_CHECK(athena_paint_batch(&frame, index, &batch));
        ATHENA_TEST_CHECK(memcmp(&batch, &expected_batches[index], sizeof(batch)) == 0);
        ATHENA_TEST_CHECK(athena_paint_commands(&frame, index, &commands) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(commands.count == batch.command_count &&
            commands.size == (uint32_t)batch.command_count * sizeof(athena_paint_command_t));
        ATHENA_TEST_CHECK(commands.data == frame.commands.data +
            (size_t)batch.first_command * sizeof(athena_paint_command_t));
    }
    ATHENA_TEST_CHECK(athena_paint_commands(&frame, 7u, 0) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    {
        athena_paint_clip_t clip;
        ATHENA_TEST_CHECK(athena_paint_clip(&frame, 0u, &clip) &&
            clip.box_index == 4u && clip.parent == ATHENA_INVALID_ID16 &&
            clip.depth == 0u && clip.x == 12.0f && clip.y == 56.0f &&
            clip.width == 616.0f && clip.height == 64.0f);
        ATHENA_TEST_CHECK(athena_paint_clip(&frame, 1u, &clip) &&
            clip.box_index == 9u && clip.parent == 0u && clip.depth == 1u &&
            clip.x == 18.0f && clip.y == 144.0f && clip.width == 32.0f &&
            clip.height == 0.0f);
    }
    {
        athena_layout_profile_t expected_profile = frame.layout.profile;
        ++expected_profile.viewport_width;
        ATHENA_TEST_CHECK(athena_paint_open(&package, &expected_profile, &frame) ==
            ATHENA_STATUS_PROFILE_MISMATCH);
        ATHENA_TEST_CHECK(frame.struct_size == 0u && frame.layout.package == 0);
    }
    ATHENA_TEST_CHECK(malformed_commands(&package, &frame));
    ATHENA_TEST_CHECK(malformed_batches(&package, &frame));
    ATHENA_TEST_CHECK(malformed_clip(&package, &frame));
    {
        const uint16_t word = ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD;
        const uint16_t bit = (uint16_t)((uint16_t)1u <<
            (ATHENA_FEATURE_PAINT % ATHENA_FEATURE_BITS_PER_WORD));
        package.header.required_features[word] =
            (uint16_t)(package.header.required_features[word] & (uint16_t)~bit);
        ATHENA_TEST_CHECK(athena_paint_open(&package, 0, &frame) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        package.header.required_features[word] =
            (uint16_t)(package.header.required_features[word] | bit);
        ATHENA_TEST_CHECK(athena_paint_open(&package, 0, &frame) == ATHENA_STATUS_SUCCESS);
    }
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    {
        const char* encoded = ATHENA_TEXT("Paint");
        athena_text_view_t text = athena_text_view_from_z(encoded);
        ATHENA_TEST_CHECK(text.size == 5u && memcmp(text.data, "Paint", 5u) == 0);
    }
#endif
    printf("athena paint %s smoke: success\n", ATHENA_TEST_MODE);
    return 0;
}
