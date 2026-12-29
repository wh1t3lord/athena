#include "../../support/render_test.h"

#define INDENT_CHECK(expression) \
    if (!(expression)) { printf("CSS1 indent check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define INDENT_PACKAGE_CAPACITY 16384u

typedef struct indent_case_t
{
    const char* id;
    int16_t indent;
    uint16_t flags;
    uint16_t width;
    uint16_t align;
} indent_case_t;

static const indent_case_t cases[] = {
    {"root", 0, 0u, 0u, 0u},
    {"indent-zero", 0, 0u, 96u, 0u},
    {"indent-length", 192, 0u, 96u, 0u},
    {"indent-negative", -128, 0u, 96u, 0u},
    {"indent-em", 128, 0u, 96u, 0u},
    {"indent-ex", 128, 0u, 96u, 0u},
    {"indent-pc", 256, 0u, 96u, 0u},
    {"indent-pt", 21, 0u, 96u, 0u},
    {"indent-percent", 400, 1u, 96u, 0u},
    {"indent-percent-negative", -200, 1u, 96u, 0u},
    {"indent-parent", 256, 0u, 96u, 0u},
    {"indent-child-default", 256, 0u, 96u, 0u},
    {"indent-child-zero", 0, 0u, 96u, 0u},
    {"indent-child-inherit", 256, 0u, 96u, 0u},
    {"indent-child-negative", -64, 0u, 96u, 0u},
    {"indent-invalid", 192, 0u, 96u, 0u},
    {"indent-wrap", 256, 0u, 60u, 0u},
    {"indent-center", 192, 0u, 96u, 1u}
};

static const uint32_t normal_input[] = {97u, 97u, 32u, 98u, 98u};
static const uint32_t wrap_input[] = {
    97u, 97u, 32u, 98u, 98u, 32u, 99u, 99u, 32u, 101u, 101u, 32u, 102u, 102u
};

static uint16_t indent_index(const athena_semantic_image_t* image, const char* id)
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

static uint16_t indent_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int indent_visible(const athena_render_target_t* target, const athena_layout_glyph_t* glyph)
{
    const int16_t left = (int16_t)(glyph->x + 0.5f);
    const uint16_t top = (uint16_t)(glyph->y + 0.5f);
    uint16_t row;
    for (row = 0u; row < 14u; ++row)
    {
        int16_t column;
        for (column = 0; column < 10; ++column)
        {
            const int16_t x = (int16_t)(left + column);
            const uint8_t* pixel;
            if (x < 0 || x >= 640) continue;
            pixel = target->pixels + (size_t)(top + row) * target->stride_bytes +
                (size_t)x * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[INDENT_PACKAGE_CAPACITY];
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
    INDENT_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_INDENT) != 0u);
    INDENT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(semantic.nodes.count == 53u && frame.layout.texts.count == 60u &&
        frame.layout.glyphs.count == 99u && frame.commands.count == 60u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    INDENT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    INDENT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(stats.command_count == 60u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_text_indent_t indent;
        athena_layout_box_t box;
        const uint16_t node = indent_index(&semantic, cases[index].id);
        const uint32_t* input = cases[index].width == 60u ? wrap_input : normal_input;
        float amount;
        uint16_t text_index;
        uint16_t position = 0u;
        uint16_t runs = 0u;
        INDENT_CHECK(node != ATHENA_INVALID_ID16 && indent_box(&frame.layout, node, &box) != 0u);
        INDENT_CHECK(cases[index].width == 0u || box.width == (float)cases[index].width);
        amount = (cases[index].flags & ATHENA_CSS1_TEXT_INDENT_PERCENT) != 0u ?
            box.width * ((float)cases[index].indent / 1600.0f) :
            (float)cases[index].indent / 16.0f;
        INDENT_CHECK(athena_css1_text_indent(&semantic, node, &indent) == ATHENA_STATUS_SUCCESS);
        INDENT_CHECK(indent.node_index == node && indent.indent_q4 == cases[index].indent &&
            indent.flags == cases[index].flags && indent.reserved == 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t source;
            athena_package_section_view_t glyphs;
            athena_paint_command_t command;
            uint16_t glyph_index;
            INDENT_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            INDENT_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent != node) continue;
            INDENT_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) ==
                ATHENA_STATUS_SUCCESS && glyphs.count == text.glyph_count);
            for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                uint16_t line_position = position;
                float start = box.x;
                memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
                if (cases[index].width == 60u)
                {
                    if (position < 6u) start += amount;
                    if (position >= 6u && position < 12u) line_position = position - 6u;
                    else if (position >= 12u) line_position = position - 12u;
                }
                else
                {
                    start += amount;
                    if (cases[index].align == 1u)
                        start += (box.width - amount - 40.0f) * 0.5f;
                }
                if (glyph.codepoint != input[position] ||
                    glyph.x != start + (float)(line_position * 8u))
                {
                    printf("%s[%u]: glyph %08X/%f, expected %08X/%f\n", cases[index].id,
                        (unsigned int)position, (unsigned int)glyph.codepoint, glyph.x,
                        (unsigned int)input[position], start + (float)(line_position * 8u));
                    return 1;
                }
                if (glyph.codepoint != 32u)
                {
                    if (indent_visible(&target, &glyph) == 0)
                    {
                        printf("%s[%u]: invisible glyph at %f/%f\n", cases[index].id,
                            (unsigned int)position, glyph.x, glyph.y);
                        return 1;
                    }
                    ++visible;
                }
                if (glyph_index == 0u)
                {
                    INDENT_CHECK(text.x == glyph.x && text.reserved == text.glyph_count * 128u);
                    INDENT_CHECK(athena_paint_command(&frame, text_index, &command) != 0u &&
                        command.kind == ATHENA_PAINT_TEXT && command.source_index == text_index &&
                        command.width == (float)text.reserved / 16.0f && command.x == text.x);
                }
                ++position;
            }
            ++runs;
        }
        INDENT_CHECK(position == (cases[index].width == 60u ? 14u : 5u));
        INDENT_CHECK(runs == (cases[index].width == 60u ? 9u : 3u));
    }
    INDENT_CHECK(visible == 78u);
    INDENT_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        INDENT_CHECK(output != 0);
        INDENT_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        INDENT_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_text_indent_t first;
        athena_css1_text_indent_t original;
        athena_css1_text_indent_t second;
        athena_css1_text_indent_t query;
        uint8_t* records;
        INDENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_TEXT_INDENT, &section) != 0u && section.count == 20u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        INDENT_CHECK(athena_css1_text_indent(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 2u;
        memcpy(records, &first, sizeof(first));
        INDENT_CHECK(athena_css1_text_indent(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        INDENT_CHECK(athena_css1_text_indent(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        INDENT_CHECK(athena_css1_text_indent(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        INDENT_CHECK(athena_css1_text_indent(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        INDENT_CHECK(athena_css1_text_indent(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    INDENT_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_INDENT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    INDENT_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_INDENT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    INDENT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 indent: 18 cases, 60 runs, 99 glyphs, 78 visible glyphs, one draw call: success\n");
    return 0;
}
