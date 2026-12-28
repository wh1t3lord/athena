#include "../../support/render_test.h"

#define SPACING_CHECK(expression) \
    if (!(expression)) { printf("CSS1 spacing check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SPACING_PACKAGE_CAPACITY 16384u

typedef struct spacing_case_t
{
    const char* id;
    int16_t word;
    int16_t letter;
    uint16_t advances[3];
} spacing_case_t;

static const spacing_case_t cases[] = {
    {"root", 0, 0, {128u, 128u, 128u}},
    {"spacing-normal", 0, 0, {128u, 128u, 128u}},
    {"spacing-word", 128, 0, {128u, 256u, 128u}},
    {"spacing-letter", 0, 64, {192u, 192u, 192u}},
    {"spacing-negative", 0, -32, {96u, 96u, 96u}},
    {"spacing-word-negative", -64, 0, {128u, 64u, 128u}},
    {"spacing-em", 128, 128, {256u, 384u, 256u}},
    {"spacing-physical", 256, 21, {149u, 405u, 149u}},
    {"spacing-parent", 32, 16, {144u, 176u, 144u}},
    {"spacing-inherit", 32, 16, {144u, 176u, 144u}},
    {"spacing-normal-child", 0, 0, {128u, 128u, 128u}},
    {"spacing-default-child", 32, 16, {144u, 176u, 144u}},
    {"spacing-invalid", 0, 32, {160u, 160u, 160u}},
    {"spacing-zero", 0, 0, {128u, 128u, 128u}}
};

static uint16_t spacing_index(const athena_semantic_image_t* image, const char* id)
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

static int spacing_visible(const athena_render_target_t* target, const athena_layout_glyph_t* glyph)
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
    ATHENA_ALIGNAS(64) uint8_t bytes[SPACING_PACKAGE_CAPACITY];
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
    SPACING_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_SPACING) != 0u);
    SPACING_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(semantic.nodes.count == 42u && frame.layout.texts.count == 42u &&
        frame.layout.glyphs.count == 42u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SPACING_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    SPACING_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(stats.command_count == 42u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_text_spacing_t spacing;
        const uint16_t node = spacing_index(&semantic, cases[index].id);
        uint16_t text_index;
        uint16_t found = 0u;
        uint32_t offset_q4 = 0u;
        float origin = 0.0f;
        SPACING_CHECK(node != ATHENA_INVALID_ID16);
        SPACING_CHECK(athena_css1_text_spacing(&semantic, node, &spacing) == ATHENA_STATUS_SUCCESS);
        SPACING_CHECK(spacing.node_index == node && spacing.word_q4 == cases[index].word &&
            spacing.letter_q4 == cases[index].letter && spacing.reserved == 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t source;
            athena_package_section_view_t glyphs;
            athena_layout_glyph_t glyph;
            athena_paint_command_t command;
            SPACING_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            SPACING_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent != node) continue;
            SPACING_CHECK(found < 3u && text.glyph_count == 1u && text.flags == 0u &&
                text.reserved == cases[index].advances[found]);
            SPACING_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) ==
                ATHENA_STATUS_SUCCESS && glyphs.count == 1u);
            memcpy(&glyph, glyphs.data, sizeof(glyph));
            if (found == 0u) origin = glyph.x;
            SPACING_CHECK(glyph.text_index == text_index &&
                glyph.codepoint == (found == 1u ? 32u : found == 0u ? 97u : 98u) &&
                glyph.x == origin + (float)offset_q4 / 16.0f);
            SPACING_CHECK(athena_paint_command(&frame, text_index, &command) != 0u &&
                command.kind == ATHENA_PAINT_TEXT && command.source_index == text_index &&
                command.width == (float)text.reserved / 16.0f && command.x == text.x);
            if (glyph.codepoint != 32u)
            {
                SPACING_CHECK(spacing_visible(&target, &glyph) != 0);
                ++visible;
            }
            offset_q4 += cases[index].advances[found];
            ++found;
        }
        SPACING_CHECK(found == 3u);
    }
    SPACING_CHECK(visible == 28u);
    SPACING_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        SPACING_CHECK(output != 0);
        SPACING_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        SPACING_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_text_spacing_t first;
        athena_css1_text_spacing_t original;
        athena_css1_text_spacing_t second;
        athena_css1_text_spacing_t query;
        uint8_t* records;
        SPACING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_TEXT_SPACING, &section) != 0u && section.count == 16u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        SPACING_CHECK(athena_css1_text_spacing(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        SPACING_CHECK(athena_css1_text_spacing(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        SPACING_CHECK(athena_css1_text_spacing(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        SPACING_CHECK(athena_css1_text_spacing(&semantic, original.node_index, &first) ==
            ATHENA_STATUS_SUCCESS);
        SPACING_CHECK(athena_css1_text_spacing(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    SPACING_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_SPACING, 0u) ==
        ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    SPACING_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_SPACING, 1u) ==
        ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SPACING_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 spacing: 14 cases, 42 glyph runs, 28 visible glyphs, one draw call: success\n");
    return 0;
}
