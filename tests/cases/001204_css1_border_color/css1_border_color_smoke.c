#include "../../support/render_test.h"

#define BORDER_COLOR_CHECK(expression) \
    if (!(expression)) { printf("CSS1 border color check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_COLOR_PACKAGE_CAPACITY 20480u
#define BORDER_COLOR_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct border_color_case_t
{
    const char* id;
    const char* container;
    uint32_t colors[4];
    float x;
    float y;
    float width;
    float height;
} border_color_case_t;

#define CC(id, container, t, r, b, l, x, y, w, h) \
    {#id, #container, {t##u, r##u, b##u, l##u}, \
        (float)(x), (float)(y), (float)(w), (float)(h)}
static const border_color_case_t cases[] = {
    CC(color-initial, case-initial, 0x112233FF, 0x112233FF, 0x112233FF, 0x112233FF, 0, 0, 84, 24),
    CC(color-longhands, case-longhands, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0x010203FF, 0, 0, 84, 24),
    CC(color-short1, case-short1, 0xAABBCCFF, 0xAABBCCFF, 0xAABBCCFF, 0xAABBCCFF, 0, 0, 84, 24),
    CC(color-short2, case-short2, 0x112233FF, 0x445566FF, 0x112233FF, 0x445566FF, 0, 0, 84, 24),
    CC(color-short3, case-short3, 0x112233FF, 0x445566FF, 0x778899FF, 0x445566FF, 0, 0, 84, 24),
    CC(color-short4, case-short4, 0x112233FF, 0x445566FF, 0x778899FF, 0xAABBCCFF, 0, 0, 84, 24),
    CC(color-named, case-named, 0xFF0000FF, 0xFF0000FF, 0xFF0000FF, 0xFF0000FF, 0, 0, 84, 24),
    CC(color-hex, case-hex, 0x00FF00FF, 0x00FF00FF, 0x00FF00FF, 0x00FF00FF, 0, 0, 84, 24),
    CC(color-rgb, case-rgb, 0x010203FF, 0x010203FF, 0x010203FF, 0x010203FF, 0, 0, 84, 24),
    CC(color-rgb-percent, case-rgb-percent, 0xFF8000FF, 0xFF8000FF, 0xFF8000FF, 0xFF8000FF, 0, 0, 84, 24),
    CC(color-clamp, case-clamp, 0xFF00FFFF, 0xFF00FFFF, 0xFF00FFFF, 0xFF00FFFF, 0, 0, 84, 24),
    CC(color-current, case-current, 0xABCDEFFF, 0xABCDEFFF, 0xABCDEFFF, 0xABCDEFFF, 0, 0, 84, 24),
    CC(color-override, case-override, 0xAABBCCFF, 0x112233FF, 0x112233FF, 0x112233FF, 0, 0, 84, 24),
    CC(color-invalid, case-invalid, 0x112233FF, 0x112233FF, 0x112233FF, 0x112233FF, 0, 0, 84, 24),
    CC(color-parent-default, case-family-default, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 0, 0, 84, 28),
    CC(color-child-default, case-family-default, 0x654321FF, 0x654321FF, 0x654321FF, 0x654321FF, 2, 2, 44, 24),
    CC(color-parent-inherit, case-family-inherit, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 0, 0, 84, 28),
    CC(color-child-inherit, case-family-inherit, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 0x789ABCFF, 2, 2, 44, 24),
    CC(color-transparent, case-transparent, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0, 0, 84, 24),
    CC(color-inline, case-inline, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0x112233FF, 8, -3, 24, 30)
};
#undef CC

static uint16_t border_color_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t border_color_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int border_color_pixel(const athena_render_target_t* target, int16_t x, int16_t y,
    uint32_t expected)
{
    const uint8_t* pixel;
    if (x < 0 || y < 0 || x >= 640 || y >= 900) return 0;
    pixel = target->pixels + (size_t)y * target->stride_bytes + (size_t)x * 4u;
    return pixel[0] == ((expected >> 24) & 0xFFu) && pixel[1] == ((expected >> 16) & 0xFFu) &&
        pixel[2] == ((expected >> 8) & 0xFFu) && pixel[3] == (expected & 0xFFu);
}

static int border_color_visible(const athena_render_target_t* target,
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
    ATHENA_ALIGNAS(64) uint8_t bytes[BORDER_COLOR_PACKAGE_CAPACITY];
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
    BORDER_COLOR_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BORDER_COLOR) != 0u);
    BORDER_COLOR_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(frame.layout.texts.count == 3u && frame.layout.glyphs.count == 3u &&
        frame.commands.count == 83u && frame.batches.count == 4u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BORDER_COLOR_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_test_render_allocate(&pixels, BORDER_COLOR_PIXEL_BYTES, 64u));
    BORDER_COLOR_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        BORDER_COLOR_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(stats.command_count == 83u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_border_color_t border;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = border_color_node(&semantic, cases[index].id);
        const uint16_t parent = border_color_node(&semantic, cases[index].container);
        uint16_t box_index = ATHENA_INVALID_ID16;
        uint16_t command_index;
        uint16_t found = 0u;
        uint8_t side;
        BORDER_COLOR_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        BORDER_COLOR_CHECK(border_color_box(&frame.layout, node, &box) != 0u &&
            border_color_box(&frame.layout, parent, &container) != 0u);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t candidate;
            BORDER_COLOR_CHECK(athena_layout_box(&frame.layout, box_index, &candidate) != 0u);
            if (candidate.node_index == node) break;
        }
        BORDER_COLOR_CHECK(box_index < frame.layout.boxes.count);
        BORDER_COLOR_CHECK(athena_css1_border_color(&semantic, node, &border) == ATHENA_STATUS_SUCCESS);
        BORDER_COLOR_CHECK(border.node_index == node && border.reserved == 0u);
        for (side = 0u; side < 4u; ++side)
            BORDER_COLOR_CHECK(border.colors[side] == cases[index].colors[side]);
        BORDER_COLOR_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            BORDER_COLOR_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index == box_index && command.kind == ATHENA_PAINT_RECT &&
                command.source_index == box_index) ++found;
        }
        BORDER_COLOR_CHECK(found == 4u);
        BORDER_COLOR_CHECK(border_color_pixel(&target, (int16_t)(box.x + box.width * 0.5f),
            (int16_t)(box.y + 0.5f), cases[index].colors[0] == 0u ? 0xFFFFFFFFu : cases[index].colors[0]));
        BORDER_COLOR_CHECK(border_color_pixel(&target, (int16_t)(box.x + box.width - 0.5f),
            (int16_t)(box.y + box.height * 0.5f), cases[index].colors[1] == 0u ? 0xFFFFFFFFu : cases[index].colors[1]));
        BORDER_COLOR_CHECK(border_color_pixel(&target, (int16_t)(box.x + box.width * 0.5f),
            (int16_t)(box.y + box.height - 0.5f), cases[index].colors[2] == 0u ? 0xFFFFFFFFu : cases[index].colors[2]));
        BORDER_COLOR_CHECK(border_color_pixel(&target, (int16_t)(box.x + 0.5f),
            (int16_t)(box.y + box.height * 0.5f), cases[index].colors[3] == 0u ? 0xFFFFFFFFu : cases[index].colors[3]));
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        athena_layout_text_t text;
        athena_paint_command_t command;
        uint16_t command_index;
        uint16_t matched = 0u;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        BORDER_COLOR_CHECK(border_color_visible(&target, &glyph) != 0);
        BORDER_COLOR_CHECK(athena_layout_text(&frame.layout, glyph.text_index, &text) != 0u &&
            text.x == glyph.x && text.y == glyph.y && text.glyph_count == 1u);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            BORDER_COLOR_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.kind == ATHENA_PAINT_TEXT && command.source_index == glyph.text_index &&
                command.x == glyph.x && command.y == glyph.y && command.width == 8.0f) matched = 1u;
        }
        BORDER_COLOR_CHECK(matched != 0u);
        ++visible;
    }
    BORDER_COLOR_CHECK(visible == 3u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    {
        athena_layout_glyph_t inline_glyphs[3];
        memcpy(inline_glyphs, frame.layout.glyphs.data, sizeof(inline_glyphs));
        BORDER_COLOR_CHECK(inline_glyphs[0].x == 0.0f && inline_glyphs[1].x == 18.0f &&
            inline_glyphs[2].x == 32.0f);
        BORDER_COLOR_CHECK(inline_glyphs[0].y == inline_glyphs[1].y &&
            inline_glyphs[1].y == inline_glyphs[2].y);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BORDER_COLOR_CHECK(output != 0);
        BORDER_COLOR_CHECK(fwrite(pixels.data, 1u, BORDER_COLOR_PIXEL_BYTES, output) == BORDER_COLOR_PIXEL_BYTES);
        BORDER_COLOR_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_border_color_t first;
        athena_css1_border_color_t original;
        athena_css1_border_color_t second;
        athena_css1_border_color_t query;
        uint8_t* records;
        BORDER_COLOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_BORDER_COLOR, &section) != 0u && section.count == 41u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        BORDER_COLOR_CHECK(athena_css1_border_color(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        BORDER_COLOR_CHECK(athena_css1_border_color(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        BORDER_COLOR_CHECK(athena_css1_border_color(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BORDER_COLOR_CHECK(athena_css1_border_color(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        BORDER_COLOR_CHECK(athena_css1_border_color(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    BORDER_COLOR_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_COLOR, 0u) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BORDER_COLOR_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BORDER_COLOR, 1u) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_COLOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 border-color: 20 targets, 41 records, 83 commands, 3 glyphs, 4 draw calls: success\n");
    return 0;
}
