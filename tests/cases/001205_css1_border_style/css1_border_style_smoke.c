#include "../../support/render_test.h"

#define BORDER_STYLE_CHECK(expression) \
    if (!(expression)) { printf("CSS1 border style check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_STYLE_PACKAGE_CAPACITY 32768u
#define BORDER_STYLE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct border_style_case_t
{
    const char* id;
    const char* container;
    uint8_t styles[4];
    float x;
    float y;
    float width;
    float height;
} border_style_case_t;

#define SC(id, container, t, r, b, l, x, y, w, h) \
    {#id, #container, {ATHENA_CSS1_BORDER_STYLE_##t, ATHENA_CSS1_BORDER_STYLE_##r, \
        ATHENA_CSS1_BORDER_STYLE_##b, ATHENA_CSS1_BORDER_STYLE_##l}, \
        (float)(x), (float)(y), (float)(w), (float)(h)}
#define SC_ALL(id, container, style, x, y, w, h) \
    SC(id, container, style, style, style, style, x, y, w, h)
static const border_style_case_t cases[] = {
    SC_ALL(style-initial, case-initial, NONE, 0, 0, 120, 24),
    SC_ALL(style-short1, case-short1, SOLID, 0, 0, 128, 32),
    SC(style-short2, case-short2, DOTTED, DASHED, DOTTED, DASHED, 0, 0, 128, 32),
    SC(style-short3, case-short3, DOUBLE, GROOVE, RIDGE, GROOVE, 0, 0, 128, 32),
    SC(style-short4, case-short4, INSET, OUTSET, SOLID, DASHED, 0, 0, 128, 32),
    SC(style-longhands, case-longhands, DOTTED, DASHED, DOUBLE, SOLID, 0, 0, 128, 32),
    SC_ALL(style-none, case-none, NONE, 0, 0, 120, 24),
    SC_ALL(style-hidden, case-hidden, HIDDEN, 0, 0, 120, 24),
    SC_ALL(style-dotted, case-dotted, DOTTED, 0, 0, 128, 32),
    SC_ALL(style-dashed, case-dashed, DASHED, 0, 0, 128, 32),
    SC_ALL(style-solid, case-solid, SOLID, 0, 0, 128, 32),
    SC_ALL(style-double, case-double, DOUBLE, 0, 0, 128, 32),
    SC_ALL(style-groove, case-groove, GROOVE, 0, 0, 128, 32),
    SC_ALL(style-ridge, case-ridge, RIDGE, 0, 0, 128, 32),
    SC_ALL(style-inset, case-inset, INSET, 0, 0, 128, 32),
    SC_ALL(style-outset, case-outset, OUTSET, 0, 0, 128, 32),
    SC(style-override, case-override, SOLID, DOTTED, DOTTED, DOTTED, 0, 0, 128, 32),
    SC_ALL(style-invalid, case-invalid, DASHED, 0, 0, 128, 32),
    SC(style-invalid-longhand, case-invalid-longhand, SOLID, DASHED, DASHED, DASHED, 0, 0, 128, 32),
    SC_ALL(style-initial-medium, case-initial-medium, SOLID, 0, 0, 126, 30),
    SC_ALL(style-zero, case-zero, SOLID, 0, 0, 120, 24),
    SC_ALL(style-parent-default, case-family-default, DOTTED, 0, 0, 128, 32),
    SC_ALL(style-child-default, case-family-default, NONE, 4, 4, 72, 24),
    SC_ALL(style-parent-inherit, case-family-inherit, DASHED, 0, 0, 128, 40),
    SC_ALL(style-child-inherit, case-family-inherit, DASHED, 4, 4, 80, 32),
    SC(style-inline, case-inline, SOLID, DASHED, DOUBLE, DOTTED, 8, -3, 24, 30)
};
#undef SC_ALL
#undef SC

static uint16_t border_style_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t border_style_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output, uint16_t* box_index)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node)
        {
            if (box_index != 0) *box_index = index;
            return 1u;
        }
    return 0u;
}

static int border_style_pixel(const athena_render_target_t* target, float x, float y,
    uint32_t expected)
{
    const int16_t left = (int16_t)x;
    const int16_t top = (int16_t)y;
    const uint8_t* pixel;
    if (left < 0 || top < 0 || left >= 640 || top >= 900) return 0;
    pixel = target->pixels + (size_t)top * target->stride_bytes + (size_t)left * 4u;
    return pixel[0] == ((expected >> 24) & 0xFFu) && pixel[1] == ((expected >> 16) & 0xFFu) &&
        pixel[2] == ((expected >> 8) & 0xFFu) && pixel[3] == (expected & 0xFFu);
}

static int border_style_visible(const athena_render_target_t* target,
    const athena_layout_glyph_t* glyph)
{
    const int16_t left = (int16_t)(glyph->x + 0.5f);
    const int16_t top = (int16_t)(glyph->y + 0.5f);
    uint16_t row;
    if (left < 0 || top < 0) return 0;
    for (row = 0u; row < 14u; ++row)
    {
        uint16_t column;
        for (column = 0u; column < 10u; ++column)
        {
            const uint8_t* pixel = target->pixels + (size_t)(top + (int16_t)row) *
                target->stride_bytes + (size_t)(left + (int16_t)column) * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[BORDER_STYLE_PACKAGE_CAPACITY];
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
    athena_feature_extension_t extension;
    const athena_feature_set_t features = athena_get_compiled_features();
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t visible = 0u;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    BORDER_STYLE_CHECK(!athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BORDER_STYLE));
    BORDER_STYLE_CHECK(athena_feature_set_contains_extension(&extensions,
        ATHENA_FEATURE_CSS_1_BORDER_STYLE) != 0u);
    BORDER_STYLE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(package.read_calls == 2u);
    BORDER_STYLE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(frame.layout.texts.count == 3u && frame.layout.glyphs.count == 3u &&
        frame.commands.count == 356u && frame.batches.count == 4u);
    {
        athena_package_feature_extensions_t requirements;
        BORDER_STYLE_CHECK(athena_package_feature_extensions(&package, &requirements) ==
            ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            BORDER_STYLE_CHECK(requirements.required_features[index] == 0u);
            BORDER_STYLE_CHECK(requirements.optional_features[index] ==
                (index == 0u ? 1u : 0u));
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BORDER_STYLE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_test_render_allocate(&pixels, BORDER_STYLE_PIXEL_BYTES, 64u));
    BORDER_STYLE_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        BORDER_STYLE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(stats.command_count == 356u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_border_style_t border;
        athena_css1_border_width_t widths;
        athena_css1_border_color_t colors;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = border_style_node(&semantic, cases[index].id);
        const uint16_t parent = border_style_node(&semantic, cases[index].container);
        uint16_t box_index = ATHENA_INVALID_ID16;
        uint16_t expected_commands = 0u;
        uint16_t actual_commands = 0u;
        uint16_t command_index;
        uint8_t side;
        BORDER_STYLE_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        BORDER_STYLE_CHECK(border_style_box(&frame.layout, node, &box, &box_index) != 0u &&
            border_style_box(&frame.layout, parent, &container, 0) != 0u);
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, node, &border) == ATHENA_STATUS_SUCCESS);
        BORDER_STYLE_CHECK(athena_css1_border_width(&semantic, node, &widths) == ATHENA_STATUS_SUCCESS);
        BORDER_STYLE_CHECK(athena_css1_border_color(&semantic, node, &colors) == ATHENA_STATUS_SUCCESS);
        BORDER_STYLE_CHECK(border.node_index == node && border.reserved[0] == 0u && border.reserved[1] == 0u);
        for (side = 0u; side < 4u; ++side)
        {
            uint16_t rect_index;
            BORDER_STYLE_CHECK(border.styles[side] == cases[index].styles[side]);
            BORDER_STYLE_CHECK(colors.colors[side] == 0x804020FFu);
            for (rect_index = 0u;; ++rect_index)
            {
                athena_paint_command_t fragment;
                uint16_t found = 0u;
                if (!athena_css1_border_style_rect(&box, widths.values_q4, border.styles[side],
                    colors.colors[side], side, rect_index, &fragment)) break;
                ++expected_commands;
                for (command_index = 0u; command_index < frame.commands.count; ++command_index)
                {
                    athena_paint_command_t command;
                    BORDER_STYLE_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
                    if (command.box_index == box_index && command.source_index == box_index &&
                        command.kind == ATHENA_PAINT_RECT && command.x == fragment.x &&
                        command.y == fragment.y && command.width == fragment.width &&
                        command.height == fragment.height && command.color == fragment.color) ++found;
                }
                BORDER_STYLE_CHECK(found == 1u);
                BORDER_STYLE_CHECK(border_style_pixel(&target, fragment.x + fragment.width * 0.5f,
                    fragment.y + fragment.height * 0.5f, fragment.color) != 0);
                BORDER_STYLE_CHECK(rect_index < 1024u);
            }
        }
        BORDER_STYLE_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            BORDER_STYLE_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index == box_index && command.source_index == box_index &&
                command.kind == ATHENA_PAINT_RECT) ++actual_commands;
        }
        BORDER_STYLE_CHECK(actual_commands == expected_commands);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        BORDER_STYLE_CHECK(border_style_visible(&target, &glyph) != 0);
        ++visible;
    }
    BORDER_STYLE_CHECK(visible == 3u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    {
        athena_layout_glyph_t inline_glyphs[3];
        memcpy(inline_glyphs, frame.layout.glyphs.data, sizeof(inline_glyphs));
        BORDER_STYLE_CHECK(inline_glyphs[0].x == 0.0f && inline_glyphs[1].x == 18.0f &&
            inline_glyphs[2].x == 32.0f);
        BORDER_STYLE_CHECK(inline_glyphs[0].y == inline_glyphs[1].y &&
            inline_glyphs[1].y == inline_glyphs[2].y);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BORDER_STYLE_CHECK(output != 0);
        BORDER_STYLE_CHECK(fwrite(pixels.data, 1u, BORDER_STYLE_PIXEL_BYTES, output) == BORDER_STYLE_PIXEL_BYTES);
        BORDER_STYLE_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_border_style_t first;
        athena_css1_border_style_t original;
        athena_css1_border_style_t second;
        athena_css1_border_style_t query;
        uint8_t* records;
        BORDER_STYLE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_BORDER_STYLE, &section) != 0u && section.count == 53u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved[0] = 1u;
        memcpy(records, &first, sizeof(first));
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.styles[0] = (uint8_t)(ATHENA_CSS1_BORDER_STYLE_MAX + 1u);
        memcpy(records, &first, sizeof(first));
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BORDER_STYLE_CHECK(athena_css1_border_style(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        BORDER_STYLE_CHECK(athena_css1_border_style(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    BORDER_STYLE_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_STYLE, 0u) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BORDER_STYLE_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_STYLE, 1u) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_STYLE, 0u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    BORDER_STYLE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 border-style: 26 targets, 53 records, 356 commands, 3 glyphs, 4 draw calls: success\n");
    return 0;
}
