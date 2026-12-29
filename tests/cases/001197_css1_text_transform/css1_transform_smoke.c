#include "../../support/render_test.h"

#define TRANSFORM_CHECK(expression) \
    if (!(expression)) { printf("CSS1 transform check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define TRANSFORM_PACKAGE_CAPACITY 16384u

typedef struct transform_case_t
{
    const char* id;
    uint16_t flags;
    uint8_t input;
} transform_case_t;

static const transform_case_t cases[] = {
    {"root", 0u, 0u},
    {"transform-none", 0u, 0u},
    {"transform-uppercase", 2u, 0u},
    {"transform-lowercase", 4u, 0u},
    {"transform-capitalize", 1u, 0u},
    {"transform-parent", 2u, 0u},
    {"transform-child-default", 2u, 0u},
    {"transform-child-none", 0u, 0u},
    {"transform-child-inherit", 2u, 0u},
    {"transform-child-lowercase", 4u, 0u},
    {"transform-invalid", 2u, 0u},
    {"transform-keyword-case", 2u, 0u},
    {"transform-unicode-uppercase", 2u, 1u},
    {"transform-unicode-lowercase", 4u, 1u},
    {"transform-unicode-capitalize", 1u, 1u},
    {"transform-latin-uppercase", 2u, 2u},
    {"transform-latin-lowercase", 4u, 2u},
    {"transform-greek-uppercase", 2u, 3u}
};

static const uint32_t ascii_input[] = {
    0x68u, 0x45u, 0x6Cu, 0x4Cu, 0x6Fu, 0x20u, 0x77u, 0x4Fu, 0x72u, 0x4Cu, 0x64u
};
static const uint32_t cyrillic_input[] = {
    0x43Fu, 0x420u, 0x438u, 0x412u, 0x435u, 0x422u, 0x20u, 0x43Cu, 0x418u, 0x440u
};
static const uint32_t latin_input[] = {
    0x68u, 0xE9u, 0x6Cu, 0x6Cu, 0x6Fu, 0x20u, 0xE4u, 0xF6u, 0xFCu
};
static const uint32_t greek_input[] = {0x3B1u, 0x3B2u, 0x3B3u, 0x20u, 0x3B4u, 0x3B5u, 0x3B6u};

static const uint32_t* transform_input(uint8_t input, uint16_t* size)
{
    if (input == 1u)
    {
        *size = 10u;
        return cyrillic_input;
    }
    if (input == 2u)
    {
        *size = 9u;
        return latin_input;
    }
    if (input == 3u)
    {
        *size = 7u;
        return greek_input;
    }
    *size = 11u;
    return ascii_input;
}

static uint32_t transform_expected(uint32_t codepoint, uint16_t flags, uint8_t word_start)
{
    if (flags == 2u || (flags == 1u && word_start != 0u))
    {
        if (codepoint >= 0x61u && codepoint <= 0x7Au) return codepoint - 0x20u;
        if ((codepoint >= 0xE0u && codepoint <= 0xF6u) ||
            (codepoint >= 0xF8u && codepoint <= 0xFEu)) return codepoint - 0x20u;
        if (codepoint == 0xFFu) return 0x178u;
        if ((codepoint >= 0x3B1u && codepoint <= 0x3C1u) ||
            (codepoint >= 0x3C3u && codepoint <= 0x3CBu)) return codepoint - 0x20u;
        if (codepoint == 0x3C2u) return 0x3A3u;
        if ((codepoint >= 0x430u && codepoint <= 0x44Fu) ||
            (codepoint >= 0x450u && codepoint <= 0x45Fu)) return codepoint - 0x20u;
    }
    else if (flags == 4u)
    {
        if (codepoint >= 0x41u && codepoint <= 0x5Au) return codepoint + 0x20u;
        if ((codepoint >= 0xC0u && codepoint <= 0xD6u) ||
            (codepoint >= 0xD8u && codepoint <= 0xDEu)) return codepoint + 0x20u;
        if (codepoint == 0x178u) return 0xFFu;
        if ((codepoint >= 0x391u && codepoint <= 0x3A1u) ||
            (codepoint >= 0x3A3u && codepoint <= 0x3ABu)) return codepoint + 0x20u;
        if ((codepoint >= 0x400u && codepoint <= 0x40Fu) ||
            (codepoint >= 0x410u && codepoint <= 0x42Fu)) return codepoint + 0x20u;
    }
    return codepoint;
}

static uint16_t transform_index(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) &&
            text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int transform_visible(const athena_render_target_t* target, const athena_layout_glyph_t* glyph)
{
    const uint16_t left = (uint16_t)(glyph->x + 0.5f);
    const uint16_t top = (uint16_t)(glyph->y + 0.5f);
    uint16_t row;
    for (row = 0u; row < 14u; ++row)
    {
        uint16_t column;
        for (column = 0u; column < 10u; ++column)
        {
            const uint8_t* pixel = target->pixels + (size_t)(top + row) * target->stride_bytes +
                (size_t)(left + column) * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[TRANSFORM_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_config_t session;
    const athena_feature_set_t features = athena_get_compiled_features();
    uint16_t visible = 0u;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    TRANSFORM_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_TRANSFORM) != 0u);
    TRANSFORM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(semantic.nodes.count == 53u && frame.layout.texts.count == 54u &&
        frame.layout.glyphs.count == 187u && frame.commands.count == 54u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TRANSFORM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    TRANSFORM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(stats.command_count == 54u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_text_transform_t transform;
        const uint16_t node = transform_index(&semantic, cases[index].id);
        uint16_t input_size = 0u;
        const uint32_t* input = transform_input(cases[index].input, &input_size);
        uint16_t position = 0u;
        uint16_t runs = 0u;
        uint16_t text_index;
        float origin = 0.0f;
        TRANSFORM_CHECK(node != ATHENA_INVALID_ID16);
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, node, &transform) ==
            ATHENA_STATUS_SUCCESS);
        TRANSFORM_CHECK(transform.node_index == node && transform.flags == cases[index].flags &&
            transform.reserved[0] == 0u && transform.reserved[1] == 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t source;
            athena_package_section_view_t glyphs;
            athena_paint_command_t command;
            uint16_t glyph_index;
            TRANSFORM_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            TRANSFORM_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent != node) continue;
            TRANSFORM_CHECK(runs < 3u && text.reserved == 0u);
            TRANSFORM_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) ==
                ATHENA_STATUS_SUCCESS);
            TRANSFORM_CHECK(athena_paint_command(&frame, text_index, &command) != 0u &&
                command.kind == ATHENA_PAINT_TEXT && command.source_index == text_index &&
                command.width == (float)(text.glyph_count * 8u));
            for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                const uint32_t base = input[position];
                const uint8_t word_start = (uint8_t)(position == 0u || input[position - 1u] == 0x20u);
                memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
                if (position == 0u) origin = glyph.x;
                {
                    const uint32_t expected = transform_expected(base, cases[index].flags, word_start);
                    if (glyph.codepoint != expected || glyph.x != origin + (float)(position * 8u))
                    {
                        printf("%s[%u]: codepoint %08X expected %08X, x %f expected %f\n",
                            cases[index].id, (unsigned int)position, (unsigned int)glyph.codepoint,
                            (unsigned int)expected, glyph.x, origin + (float)(position * 8u));
                        return 1;
                    }
                }
                TRANSFORM_CHECK(transform_visible(&target, &glyph) != 0);
                ++visible;
                ++position;
            }
            ++runs;
        }
        TRANSFORM_CHECK(runs == 3u && position == input_size);
    }
    TRANSFORM_CHECK(visible == 187u);
    TRANSFORM_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        TRANSFORM_CHECK(output != 0);
        TRANSFORM_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        TRANSFORM_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_text_transform_t first;
        athena_css1_text_transform_t original;
        athena_css1_text_transform_t second;
        athena_css1_text_transform_t query;
        uint8_t* records;
        TRANSFORM_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_TEXT_TRANSFORM, &section) != 0u && section.count == 20u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved[0] = 1u;
        memcpy(records, &first, sizeof(first));
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 3u;
        memcpy(records, &first, sizeof(first));
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TRANSFORM_CHECK(athena_css1_text_transform(&semantic, original.node_index, &first) ==
            ATHENA_STATUS_SUCCESS);
        TRANSFORM_CHECK(athena_css1_text_transform(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    TRANSFORM_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_TRANSFORM, 0u) ==
        ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    TRANSFORM_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_TRANSFORM, 1u) ==
        ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 transform: 18 cases, 54 runs, 187 codepoints, one draw call: success\n");
    return 0;
}
