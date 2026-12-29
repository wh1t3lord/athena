#include "../../support/render_test.h"

#define BORDER_SHORTHAND_CHECK(expression) \
    if (!(expression)) { printf("CSS1 border shorthand check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_SHORTHAND_PACKAGE_CAPACITY 40960u
#define BORDER_SHORTHAND_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct border_shorthand_case_t
{
    const char* id;
    const char* container;
    uint16_t widths[4];
    uint8_t styles[4];
    uint32_t colors[4];
    float x;
    float y;
    float width;
    float height;
} border_shorthand_case_t;

#define BC(id, container, w0, w1, w2, w3, s0, s1, s2, s3, c0, c1, c2, c3, x, y, w, h) \
    {#id, #container, {w0##u, w1##u, w2##u, w3##u}, \
        {ATHENA_CSS1_BORDER_STYLE_##s0, ATHENA_CSS1_BORDER_STYLE_##s1, \
        ATHENA_CSS1_BORDER_STYLE_##s2, ATHENA_CSS1_BORDER_STYLE_##s3}, \
        {c0##u, c1##u, c2##u, c3##u}, (float)(x), (float)(y), (float)(w), (float)(h)}
#define BC_ALL(id, container, width, style, color, x, y, w, h) \
    BC(id, container, width, width, width, width, style, style, style, style, \
        color, color, color, color, x, y, w, h)
static const border_shorthand_case_t cases[] = {
    BC_ALL(shorthand-basic, case-basic, 32, SOLID, 0x112233FF, 0, 0, 124, 20),
    BC_ALL(shorthand-style-missing, case-style-missing, 48, DASHED, 0x445566FF, 0, 0, 126, 22),
    BC_ALL(shorthand-color-only, case-color-only, 48, NONE, 0xAABBCCFF, 0, 0, 120, 16),
    BC_ALL(shorthand-thick, case-thick, 80, DOTTED, 0x0000FFFF, 0, 0, 130, 26),
    BC_ALL(shorthand-width-only, case-width-only, 16, NONE, 0x000000FF, 0, 0, 120, 16),
    BC_ALL(shorthand-width-missing, case-width-missing, 48, SOLID, 0xFF0000FF, 0, 0, 126, 22),
    BC_ALL(shorthand-double, case-double, 64, DOUBLE, 0x804020FF, 0, 0, 128, 24),
    BC(shorthand-top, case-top, 32, 48, 48, 48, DASHED, NONE, NONE, NONE,
        0x010203FF, 0x000000FF, 0x000000FF, 0x000000FF, 0, 0, 120, 18),
    BC(shorthand-right, case-right, 48, 64, 48, 48, NONE, GROOVE, NONE, NONE,
        0x000000FF, 0x804020FF, 0x000000FF, 0x000000FF, 0, 0, 124, 16),
    BC(shorthand-bottom, case-bottom, 48, 48, 96, 48, NONE, NONE, RIDGE, NONE,
        0x000000FF, 0x000000FF, 0x804020FF, 0x000000FF, 0, 0, 120, 22),
    BC(shorthand-left, case-left, 48, 48, 48, 128, NONE, NONE, NONE, INSET,
        0x000000FF, 0x000000FF, 0x000000FF, 0x804020FF, 0, 0, 128, 16),
    BC(shorthand-side-reorder, case-side-reorder, 32, 48, 48, 48, DASHED, NONE, NONE, NONE,
        0x112233FF, 0x000000FF, 0x000000FF, 0x000000FF, 0, 0, 120, 18),
    BC_ALL(shorthand-full-reorder, case-full-reorder, 32, SOLID, 0xFF0000FF, 0, 0, 124, 20),
    BC(shorthand-cascade, case-cascade, 96, 32, 32, 32, DASHED, SOLID, DASHED, DASHED,
        0x112233FF, 0x112233FF, 0xAABBCCFF, 0x112233FF, 0, 0, 124, 24),
    BC_ALL(shorthand-side-full, case-side-full, 16, DOTTED, 0x010203FF, 0, 0, 122, 18),
    BC(shorthand-full-side, case-full-side, 64, 16, 16, 16, SOLID, DOTTED, DOTTED, DOTTED,
        0x112233FF, 0x010203FF, 0x010203FF, 0x010203FF, 0, 0, 122, 21),
    BC_ALL(shorthand-invalid, case-invalid, 32, SOLID, 0xFF0000FF, 0, 0, 124, 20),
    BC_ALL(shorthand-invalid-duplicate, case-invalid-duplicate, 32, SOLID, 0xFF0000FF, 0, 0, 124, 20),
    BC_ALL(shorthand-invalid-side, case-invalid-side, 32, SOLID, 0xFF0000FF, 0, 0, 124, 20),
    BC_ALL(shorthand-parent-default, case-family-default, 32, DOTTED, 0x804020FF, 0, 0, 124, 20),
    BC_ALL(shorthand-child-default, case-family-default, 48, NONE, 0x000000FF, 2, 2, 120, 16),
    BC_ALL(shorthand-parent-inherit, case-family-inherit, 32, DASHED, 0x804020FF, 0, 0, 124, 24),
    BC_ALL(shorthand-child-inherit, case-family-inherit, 32, DASHED, 0x804020FF, 2, 2, 124, 20),
    BC_ALL(shorthand-important, case-important, 16, SOLID, 0xFF0000FF, 0, 0, 122, 18),
    BC(shorthand-important-side, case-important-side, 64, 32, 32, 32, DASHED, SOLID, SOLID, SOLID,
        0x0000FFFF, 0xFF0000FF, 0xFF0000FF, 0xFF0000FF, 0, 0, 124, 22),
    BC_ALL(shorthand-current-after, case-current-after, 32, SOLID, 0xABCDEFFF, 0, 0, 124, 20),
    BC_ALL(shorthand-current-explicit, case-current-explicit, 32, SOLID, 0x123456FF, 0, 0, 124, 20),
    BC_ALL(shorthand-zero, case-zero, 0, SOLID, 0xFF0000FF, 0, 0, 120, 16),
    BC_ALL(shorthand-inline, case-inline, 32, DASHED, 0x804020FF, 8, -3, 16, 26)
};
#undef BC_ALL
#undef BC

static uint16_t border_shorthand_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t border_shorthand_box(const athena_layout_image_t* layout, uint16_t node,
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

static int border_shorthand_pixel(const athena_render_target_t* target, float x, float y,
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

static int border_shorthand_visible(const athena_render_target_t* target,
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
    ATHENA_ALIGNAS(64) uint8_t bytes[BORDER_SHORTHAND_PACKAGE_CAPACITY];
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
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t visible = 0u;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    BORDER_SHORTHAND_CHECK(athena_feature_set_contains_extension(&extensions,
        ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND) != 0u);
    BORDER_SHORTHAND_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(package.read_calls == 2u);
    BORDER_SHORTHAND_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(frame.layout.texts.count == 3u && frame.layout.glyphs.count == 3u &&
        frame.commands.count == 607u && frame.batches.count == 4u);
    {
        athena_package_feature_extensions_t requirements;
        BORDER_SHORTHAND_CHECK(athena_package_feature_extensions(&package, &requirements) ==
            ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            BORDER_SHORTHAND_CHECK(requirements.required_features[index] == 0u);
            BORDER_SHORTHAND_CHECK(requirements.optional_features[index] ==
                (index == 0u ? 3u : 0u));
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BORDER_SHORTHAND_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_test_render_allocate(&pixels, BORDER_SHORTHAND_PIXEL_BYTES, 64u));
    BORDER_SHORTHAND_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        BORDER_SHORTHAND_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(stats.command_count == 607u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_border_style_t border;
        athena_css1_border_width_t widths;
        athena_css1_border_color_t colors;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = border_shorthand_node(&semantic, cases[index].id);
        const uint16_t parent = border_shorthand_node(&semantic, cases[index].container);
        uint16_t box_index = ATHENA_INVALID_ID16;
        uint16_t expected_commands = 0u;
        uint16_t actual_commands = 0u;
        uint16_t command_index;
        uint8_t side;
        BORDER_SHORTHAND_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        BORDER_SHORTHAND_CHECK(border_shorthand_box(&frame.layout, node, &box, &box_index) != 0u &&
            border_shorthand_box(&frame.layout, parent, &container, 0) != 0u);
        BORDER_SHORTHAND_CHECK(athena_css1_border_style(&semantic, node, &border) == ATHENA_STATUS_SUCCESS);
        BORDER_SHORTHAND_CHECK(athena_css1_border_width(&semantic, node, &widths) == ATHENA_STATUS_SUCCESS);
        BORDER_SHORTHAND_CHECK(athena_css1_border_color(&semantic, node, &colors) == ATHENA_STATUS_SUCCESS);
        for (side = 0u; side < 4u; ++side)
        {
            uint16_t rect_index;
            BORDER_SHORTHAND_CHECK(border.styles[side] == cases[index].styles[side] &&
                widths.values_q4[side] == cases[index].widths[side] &&
                colors.colors[side] == cases[index].colors[side]);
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
                    BORDER_SHORTHAND_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
                    if (command.box_index == box_index && command.source_index == box_index &&
                        command.kind == ATHENA_PAINT_RECT && command.x == fragment.x &&
                        command.y == fragment.y && command.width == fragment.width &&
                        command.height == fragment.height && command.color == fragment.color) ++found;
                }
                BORDER_SHORTHAND_CHECK(found == 1u);
                BORDER_SHORTHAND_CHECK(border_shorthand_pixel(&target, fragment.x + fragment.width * 0.5f,
                    fragment.y + fragment.height * 0.5f, fragment.color) != 0);
                BORDER_SHORTHAND_CHECK(rect_index < 1024u);
            }
        }
        BORDER_SHORTHAND_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            BORDER_SHORTHAND_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index == box_index && command.source_index == box_index &&
                command.kind == ATHENA_PAINT_RECT) ++actual_commands;
        }
        BORDER_SHORTHAND_CHECK(actual_commands == expected_commands);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        BORDER_SHORTHAND_CHECK(border_shorthand_visible(&target, &glyph) != 0);
        ++visible;
    }
    BORDER_SHORTHAND_CHECK(visible == 3u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    {
        athena_layout_glyph_t inline_glyphs[3];
        memcpy(inline_glyphs, frame.layout.glyphs.data, sizeof(inline_glyphs));
        BORDER_SHORTHAND_CHECK(inline_glyphs[0].x == 0.0f && inline_glyphs[1].x == 12.0f &&
            inline_glyphs[2].x == 24.0f);
        BORDER_SHORTHAND_CHECK(inline_glyphs[0].y == inline_glyphs[1].y &&
            inline_glyphs[1].y == inline_glyphs[2].y);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BORDER_SHORTHAND_CHECK(output != 0);
        BORDER_SHORTHAND_CHECK(fwrite(pixels.data, 1u, BORDER_SHORTHAND_PIXEL_BYTES, output) == BORDER_SHORTHAND_PIXEL_BYTES);
        BORDER_SHORTHAND_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    BORDER_SHORTHAND_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND, 0u) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BORDER_SHORTHAND_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND, 1u) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND, 0u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    BORDER_SHORTHAND_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 border-shorthand: 29 targets, 59 records, 607 commands, 3 glyphs, 4 draw calls: success\n");
    return 0;
}
