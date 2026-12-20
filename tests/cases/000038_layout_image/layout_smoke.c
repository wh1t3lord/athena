#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <string.h>

#if defined(__cplusplus)
    #define ATHENA_LAYOUT_TEST_MODE "C++"
#else
    #define ATHENA_LAYOUT_TEST_MODE "C99"
#endif

#define ATHENA_TEST_CHECK(expression)                                       \
    if (!(expression))                                                      \
    {                                                                       \
        printf("layout %s check failed at line %d\n",                     \
            ATHENA_LAYOUT_TEST_MODE, __LINE__);                             \
        return 1;                                                           \
    }                                                                       \
    else                                                                    \
        ((void)0)

typedef struct io_state_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint32_t cursor;
    uint16_t read_calls;
} io_state_t;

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

static int box_is(const athena_layout_image_t* image, uint16_t index,
    uint16_t node, uint16_t parent, uint16_t end, float x, float y,
    float width, float height, uint32_t color, uint32_t background,
    uint16_t display)
{
    athena_layout_box_t box;
    return athena_layout_box(image, index, &box) &&
        (box.node_index == node) && (box.parent == parent) &&
        (box.subtree_end == end) && (box.x == x) && (box.y == y) &&
        (box.width == width) && (box.height == height) &&
        (box.color == color) && (box.background == background) &&
        (box.flags == display) && (box.font_size == 16u) &&
        (box.reserved == 0u);
}

static int glyph_is(const athena_layout_image_t* image, uint16_t index,
    uint32_t codepoint, float x, float y, uint16_t text, uint16_t flags)
{
    athena_layout_glyph_t glyph;
    memcpy(&glyph, image->glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
    return (glyph.codepoint == codepoint) && (glyph.x == x) && (glyph.y == y) &&
        (glyph.text_index == text) && (glyph.flags == flags);
}

static int malformed_box(athena_package_t* package, athena_layout_image_t* image)
{
    athena_package_section_t section;
    athena_layout_box_t box;
    uint8_t* data;
    if (!athena_package_section_find(&package->header, package->payload,
            ATHENA_PACKAGE_SECTION_LAYOUT, &section))
    {
        return 0;
    }
    data = (uint8_t*)(package->payload + section.offset);
    memcpy(&box, data, sizeof(box));
    box.subtree_end = 0u;
    memcpy(data, &box, sizeof(box));
    if (athena_layout_open(package, 0, image) != ATHENA_STATUS_UNSUPPORTED_FORMAT)
    {
        return 0;
    }
    box.subtree_end = 6u;
    memcpy(data, &box, sizeof(box));
    return (athena_layout_open(package, 0, image) == ATHENA_STATUS_SUCCESS) &&
        (image->struct_size != 0u);
}

static int malformed_text(athena_package_t* package, athena_layout_image_t* image)
{
    athena_package_section_t section;
    athena_layout_text_t text;
    uint8_t* data;
    if (!athena_package_section_find(&package->header, package->payload,
            ATHENA_PACKAGE_SECTION_LAYOUT_TEXT, &section))
    {
        return 0;
    }
    data = (uint8_t*)(package->payload + section.offset);
    memcpy(&text, data, sizeof(text));
    text.first_glyph = 1u;
    memcpy(data, &text, sizeof(text));
    if (athena_layout_open(package, 0, image) != ATHENA_STATUS_UNSUPPORTED_FORMAT)
    {
        return 0;
    }
    text.first_glyph = 0u;
    memcpy(data, &text, sizeof(text));
    return athena_layout_open(package, 0, image) == ATHENA_STATUS_SUCCESS;
}

static int malformed_glyph(athena_package_t* package, athena_layout_image_t* image)
{
    athena_package_section_t section;
    athena_layout_glyph_t glyph;
    uint8_t* data;
    if (!athena_package_section_find(&package->header, package->payload,
            ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS, &section))
    {
        return 0;
    }
    data = (uint8_t*)(package->payload + section.offset);
    memcpy(&glyph, data, sizeof(glyph));
    glyph.text_index = ATHENA_INVALID_ID16;
    memcpy(data, &glyph, sizeof(glyph));
    if (athena_layout_open(package, 0, image) != ATHENA_STATUS_UNSUPPORTED_FORMAT)
    {
        return 0;
    }
    glyph.text_index = 0u;
    memcpy(data, &glyph, sizeof(glyph));
    return athena_layout_open(package, 0, image) == ATHENA_STATUS_SUCCESS;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[8192];
    size_t file_size;
    athena_package_t package;
    io_state_t io;
    athena_layout_image_t image;
    athena_layout_profile_t expected;
    athena_feature_set_t features;
    uint16_t text_index;
    uint16_t glyph_count = 0u;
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
    ATHENA_TEST_CHECK(file_size == 4928u);
    ATHENA_TEST_CHECK(athena_bake_content_id(bytes, (uint32_t)file_size) ==
        0xC45F0AC3u);
    ATHENA_TEST_CHECK(load_package(bytes, (uint32_t)file_size, &package, &io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    features = athena_get_compiled_features();
    ATHENA_TEST_CHECK((features.words[ATHENA_FEATURE_LAYOUT /
        ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)((uint16_t)1u <<
        (ATHENA_FEATURE_LAYOUT % ATHENA_FEATURE_BITS_PER_WORD))) != 0u);
    ATHENA_TEST_CHECK(athena_layout_open(0, 0, &image) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_layout_open(&package, 0, 0) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_layout_open(&package, 0, &image) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(image.struct_size == sizeof(athena_layout_image_t));
    ATHENA_TEST_CHECK(image.struct_version == ATHENA_LAYOUT_IMAGE_VERSION);
    ATHENA_TEST_CHECK(image.profile.profile == ATHENA_LAYOUT_PROFILE_BASIC);
    ATHENA_TEST_CHECK(image.profile.viewport_width == 640u &&
        image.profile.viewport_height == 480u && image.profile.font_size == 16u);
    ATHENA_TEST_CHECK(image.boxes.count == 6u && image.texts.count == 23u &&
        image.glyphs.count == 66u);
    ATHENA_TEST_CHECK(image.boxes.stride == sizeof(athena_layout_box_t) &&
        image.texts.stride == sizeof(athena_layout_text_t) &&
        image.glyphs.stride == sizeof(athena_layout_glyph_t));

    ATHENA_TEST_CHECK(box_is(&image, 0u, 2u, ATHENA_INVALID_ID16, 6u,
        0.0f, 0.0f, 640.0f, 120.0f, 0xFF000000u, 0u,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    ATHENA_TEST_CHECK(box_is(&image, 1u, 8u, 0u, 6u,
        8.0f, 8.0f, 320.0f, 104.0f, 0xFFFFFFFFu, 0x202020FFu,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    ATHENA_TEST_CHECK(box_is(&image, 2u, 10u, 1u, 6u,
        14.0f, 14.0f, 308.0f, 96.0f, 0xFFFFFFFFu, 0x22002200u,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    ATHENA_TEST_CHECK(box_is(&image, 3u, 12u, 2u, 5u,
        18.0f, 38.0f, 300.0f, 16.0f, 0xFF0000FFu, 0u,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    ATHENA_TEST_CHECK(box_is(&image, 4u, 14u, 3u, 5u,
        66.0f, 38.0f, 64.0f, 16.0f, 0x0000FFFFu, 0u,
        ATHENA_LAYOUT_DISPLAY_INLINE));
    ATHENA_TEST_CHECK(box_is(&image, 5u, 18u, 2u, 6u,
        18.0f, 70.0f, 300.0f, 32.0f, 0xFF0000FFu, 0u,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    {
        athena_layout_box_t box;
        ATHENA_TEST_CHECK(athena_layout_box(&image, 2u, &box));
        ATHENA_TEST_CHECK(box.padding[0] == 8.0f && box.padding[1] == 4.0f &&
            box.padding[2] == 8.0f && box.padding[3] == 4.0f);
        ATHENA_TEST_CHECK(box.margin[0] == 4.0f && box.margin[1] == 4.0f &&
            box.margin[2] == 4.0f && box.margin[3] == 4.0f);
        ATHENA_TEST_CHECK(!athena_layout_box(&image, 6u, &box));
    }

    for (text_index = 0u; text_index < image.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        uint16_t glyph_index;
        ATHENA_TEST_CHECK(athena_layout_text(&image, text_index, &text));
        ATHENA_TEST_CHECK((text.node_index == 13u) || (text.node_index == 15u) ||
            (text.node_index == 16u) || (text.node_index == 19u));
        ATHENA_TEST_CHECK(text.font_size == 16u && text.first_glyph == glyph_count);
        ATHENA_TEST_CHECK(athena_layout_glyphs(&image, text_index, &glyphs) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(glyphs.count == text.glyph_count &&
            glyphs.size == (uint32_t)text.glyph_count * sizeof(athena_layout_glyph_t) &&
            glyphs.stride == sizeof(athena_layout_glyph_t));
        for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph),
                sizeof(glyph));
            ATHENA_TEST_CHECK(glyph.text_index == text_index);
        }
        glyph_count = (uint16_t)(glyph_count + text.glyph_count);
    }
    ATHENA_TEST_CHECK(glyph_count == 66u);
    ATHENA_TEST_CHECK(glyph_is(&image, 5u, 0x20u, 58.0f, 38.0f, 0u,
        ATHENA_LAYOUT_GLYPH_WHITESPACE));
    ATHENA_TEST_CHECK(glyph_is(&image, 13u, 0x03B2u, 122.0f, 38.0f, 3u,
        ATHENA_LAYOUT_GLYPH_FALLBACK));
    ATHENA_TEST_CHECK(glyph_is(&image, 15u, 0x55u, 138.0f, 38.0f, 5u, 0u));
    ATHENA_TEST_CHECK(glyph_is(&image, 49u, 0x73u, 18.0f, 86.0f, 18u,
        ATHENA_LAYOUT_GLYPH_LINE_BREAK));
    {
        athena_layout_text_t text;
        ATHENA_TEST_CHECK(athena_layout_text(&image, 0u, &text) &&
            text.x == 18.0f && text.y == 38.0f && text.color == 0xFF0000FFu &&
            text.glyph_count == 6u);
        ATHENA_TEST_CHECK(athena_layout_text(&image, 18u, &text) &&
            text.x == 18.0f && text.y == 86.0f && text.glyph_count == 8u);
        ATHENA_TEST_CHECK(!athena_layout_text(&image, 23u, &text));
        ATHENA_TEST_CHECK(athena_layout_glyphs(&image, 23u, 0) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }

    expected = image.profile;
    ATHENA_TEST_CHECK(athena_layout_open(&package, &expected, &image) ==
        ATHENA_STATUS_SUCCESS);
    ++expected.viewport_width;
    ATHENA_TEST_CHECK(athena_layout_open(&package, &expected, &image) ==
        ATHENA_STATUS_PROFILE_MISMATCH);
    ATHENA_TEST_CHECK(image.struct_size == 0u && image.package == 0);
    ATHENA_TEST_CHECK(malformed_box(&package, &image));
    ATHENA_TEST_CHECK(malformed_text(&package, &image));
    ATHENA_TEST_CHECK(malformed_glyph(&package, &image));
    {
        athena_package_section_t section;
        athena_layout_profile_t* profile;
        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE, &section));
        profile = (athena_layout_profile_t*)(void*)(package.payload + section.offset);
        profile->viewport_width = 0u;
        ATHENA_TEST_CHECK(athena_layout_open(&package, 0, &image) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        profile->viewport_width = 640u;
        ATHENA_TEST_CHECK(athena_layout_open(&package, 0, &image) ==
            ATHENA_STATUS_SUCCESS);
    }
    {
        const uint16_t word = ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD;
        const uint16_t bit = (uint16_t)((uint16_t)1u <<
            (ATHENA_FEATURE_LAYOUT % ATHENA_FEATURE_BITS_PER_WORD));
        package.header.required_features[word] =
            (uint16_t)(package.header.required_features[word] & (uint16_t)~bit);
        ATHENA_TEST_CHECK(athena_layout_open(&package, 0, &image) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        package.header.required_features[word] =
            (uint16_t)(package.header.required_features[word] | bit);
        ATHENA_TEST_CHECK(athena_layout_open(&package, 0, &image) ==
            ATHENA_STATUS_SUCCESS);
    }
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    {
        const char* encoded = ATHENA_TEXT("Athena");
        athena_text_view_t text = athena_text_view_from_z(encoded);
        ATHENA_TEST_CHECK(text.size == 6u && memcmp(text.data, "Athena", 6u) == 0);
    }
#endif
    printf("athena layout %s smoke: success\n", ATHENA_LAYOUT_TEST_MODE);
    return 0;
}
