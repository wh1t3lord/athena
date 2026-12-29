#include "../../support/render_test.h"

#define BORDER_CHECK(expression) \
    if (!(expression)) { printf("CSS1 border check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_PACKAGE_CAPACITY 20480u
#define BORDER_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct border_case_t
{
    const char* id;
    const char* container;
    uint16_t values[4];
    uint8_t solid;
    float x;
    float y;
    float width;
    float height;
} border_case_t;

#define BC(id, container, t, r, b, l, s, x, y, w, h) \
    {#id, #container, {t, r, b, l}, s##u, (float)(x), (float)(y), (float)(w), (float)(h)}
static const border_case_t cases[] = {
    BC(border-zero, case-zero, 0, 0, 0, 0, 0x0F, 0, 0, 80, 20),
    BC(border-longhands, case-longhands, 16, 32, 48, 64, 0x0F, 0, 0, 86, 24),
    BC(border-thin, case-thin, 16, 16, 16, 16, 0x0F, 0, 0, 82, 22),
    BC(border-medium, case-medium, 48, 48, 48, 48, 0x0F, 0, 0, 86, 26),
    BC(border-thick, case-thick, 80, 80, 80, 80, 0x0F, 0, 0, 90, 30),
    BC(border-em, case-em, 128, 128, 128, 128, 0x0F, 0, 0, 96, 36),
    BC(border-ex, case-ex, 128, 128, 128, 128, 0x0F, 0, 0, 96, 36),
    BC(border-pt, case-pt, 21, 21, 21, 21, 0x0F, 0, 0, 82, 22),
    BC(border-pc, case-pc, 256, 256, 256, 256, 0x0F, 0, 0, 112, 52),
    BC(border-short1, case-short1, 32, 32, 32, 32, 0x0F, 0, 0, 84, 24),
    BC(border-short2, case-short2, 16, 32, 16, 32, 0x0F, 0, 0, 84, 22),
    BC(border-short3, case-short3, 16, 32, 48, 32, 0x0F, 0, 0, 84, 24),
    BC(border-short4, case-short4, 16, 32, 48, 64, 0x0F, 0, 0, 86, 24),
    BC(border-override, case-override, 96, 32, 32, 32, 0x0F, 0, 0, 84, 28),
    BC(border-invalid-negative, case-invalid-negative, 32, 32, 32, 32, 0x0F, 0, 0, 84, 24),
    BC(border-invalid-percent, case-invalid-percent, 32, 32, 32, 32, 0x0F, 0, 0, 84, 24),
    BC(border-invalid-auto, case-invalid-auto, 32, 32, 32, 32, 0x0F, 0, 0, 84, 24),
    BC(border-parent-default, case-family-default, 32, 32, 32, 32, 0x0F, 0, 0, 84, 30),
    BC(border-child-default, case-family-default, 48, 48, 48, 48, 0x0F, 2, 2, 46, 26),
    BC(border-parent-inherit, case-family-inherit, 32, 32, 32, 32, 0x0F, 0, 0, 84, 28),
    BC(border-child-inherit, case-family-inherit, 32, 32, 32, 32, 0x0F, 2, 2, 44, 24),
    BC(border-auto-width, case-auto-width, 32, 32, 32, 32, 0x0F, 0, 0, 200, 24),
    BC(border-content, case-content, 64, 64, 64, 64, 0x0F, 0, 0, 92, 32),
    BC(border-inline, case-inline, 32, 64, 96, 128, 0x0F, 8, -3, 24, 30)
};
#undef BC

static uint16_t border_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t border_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int border_pixel(const athena_render_target_t* target, int16_t x, int16_t y,
    uint32_t expected)
{
    const uint8_t* pixel;
    if (x < 0 || y < 0 || x >= 640 || y >= 900) return 0;
    pixel = target->pixels + (size_t)y * target->stride_bytes + (size_t)x * 4u;
    return pixel[0] == ((expected >> 24) & 0xFFu) && pixel[1] == ((expected >> 16) & 0xFFu) &&
        pixel[2] == ((expected >> 8) & 0xFFu) && pixel[3] == (expected & 0xFFu);
}

static int border_visible(const athena_render_target_t* target,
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
    ATHENA_ALIGNAS(64) uint8_t bytes[BORDER_PACKAGE_CAPACITY];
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
    BORDER_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BORDER_WIDTH) != 0u);
    BORDER_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(frame.layout.texts.count == 4u && frame.layout.glyphs.count == 4u &&
        frame.commands.count == 96u && frame.batches.count == 4u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BORDER_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_test_render_allocate(&pixels, BORDER_PIXEL_BYTES, 64u));
    BORDER_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        BORDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(stats.command_count == 96u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_border_width_t border;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = border_node(&semantic, cases[index].id);
        const uint16_t parent = border_node(&semantic, cases[index].container);
        uint16_t box_index = ATHENA_INVALID_ID16;
        uint16_t command_index;
        uint16_t found = 0u;
        uint8_t side;
        BORDER_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        BORDER_CHECK(border_box(&frame.layout, node, &box) != 0u &&
            border_box(&frame.layout, parent, &container) != 0u);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t candidate;
            BORDER_CHECK(athena_layout_box(&frame.layout, box_index, &candidate) != 0u);
            if (candidate.node_index == node) break;
        }
        BORDER_CHECK(box_index < frame.layout.boxes.count);
        BORDER_CHECK(athena_css1_border_width(&semantic, node, &border) == ATHENA_STATUS_SUCCESS);
        BORDER_CHECK(border.node_index == node && border.solid_flags == cases[index].solid &&
            border.reserved == 0u);
        for (side = 0u; side < 4u; ++side)
            BORDER_CHECK(border.values_q4[side] == cases[index].values[side]);
        BORDER_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            BORDER_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index == box_index && command.kind == ATHENA_PAINT_RECT &&
                command.source_index == box_index) ++found;
        }
        BORDER_CHECK(found == (cases[index].values[0] == 0u ? 0u : 4u));
        if (cases[index].values[0] == 0u)
        {
            BORDER_CHECK(border_pixel(&target, (int16_t)(box.x + 1.0f),
                (int16_t)(box.y + 1.0f), 0xFFFFFFFFu));
            continue;
        }
        BORDER_CHECK(border_pixel(&target, (int16_t)(box.x + box.width * 0.5f),
            (int16_t)box.y, 0x000000FFu));
        BORDER_CHECK(border_pixel(&target, (int16_t)(box.x + box.width * 0.5f),
            (int16_t)(box.y + box.height - 1.0f), 0x000000FFu));
        BORDER_CHECK(border_pixel(&target, (int16_t)box.x,
            (int16_t)(box.y + box.height * 0.5f), 0x000000FFu));
        BORDER_CHECK(border_pixel(&target, (int16_t)(box.x + box.width - 1.0f),
            (int16_t)(box.y + box.height * 0.5f), 0x000000FFu));
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        athena_layout_text_t text;
        athena_paint_command_t command;
        uint16_t command_index;
        uint16_t matched = 0u;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        BORDER_CHECK(border_visible(&target, &glyph) != 0);
        BORDER_CHECK(athena_layout_text(&frame.layout, glyph.text_index, &text) != 0u &&
            text.x == glyph.x && text.y == glyph.y && text.glyph_count == 1u);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            BORDER_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.kind == ATHENA_PAINT_TEXT && command.source_index == glyph.text_index &&
                command.x == glyph.x && command.y == glyph.y && command.width == 8.0f) matched = 1u;
        }
        BORDER_CHECK(matched != 0u);
        ++visible;
    }
    BORDER_CHECK(visible == 4u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    {
        athena_layout_glyph_t content;
        athena_layout_glyph_t inline_glyphs[3];
        memcpy(&content, frame.layout.glyphs.data, sizeof(content));
        memcpy(inline_glyphs, frame.layout.glyphs.data + (size_t)(frame.layout.glyphs.count - 3u) *
            sizeof(athena_layout_glyph_t), sizeof(inline_glyphs));
        BORDER_CHECK(content.x == 6.0f && content.y > 0.0f);
        BORDER_CHECK(inline_glyphs[0].x == 0.0f && inline_glyphs[1].x == 18.0f &&
            inline_glyphs[2].x == 32.0f);
        BORDER_CHECK(inline_glyphs[0].y == inline_glyphs[1].y &&
            inline_glyphs[1].y == inline_glyphs[2].y);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BORDER_CHECK(output != 0);
        BORDER_CHECK(fwrite(pixels.data, 1u, BORDER_PIXEL_BYTES, output) == BORDER_PIXEL_BYTES);
        BORDER_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_border_width_t first;
        athena_css1_border_width_t original;
        athena_css1_border_width_t second;
        athena_css1_border_width_t query;
        uint8_t* records;
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_BORDER_WIDTH, &section) != 0u && section.count == 49u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        BORDER_CHECK(athena_css1_border_width(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.solid_flags = 0x10u;
        memcpy(records, &first, sizeof(first));
        BORDER_CHECK(athena_css1_border_width(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        BORDER_CHECK(athena_css1_border_width(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        BORDER_CHECK(athena_css1_border_width(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BORDER_CHECK(athena_css1_border_width(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        BORDER_CHECK(athena_css1_border_width(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    BORDER_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_WIDTH, 0u) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BORDER_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_WIDTH, 1u) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 border-width: 24 targets, 49 records, 96 commands, 4 glyphs, 4 draw calls: success\n");
    return 0;
}
