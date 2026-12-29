#include "../../support/render_test.h"

#define PADDING_CHECK(expression) \
    if (!(expression)) { printf("CSS1 padding check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PADDING_PACKAGE_CAPACITY 16384u
#define PADDING_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct padding_case_t
{
    const char* id;
    const char* container;
    int16_t values[4];
    uint8_t flags;
    float x;
    float y;
    float width;
    float height;
} padding_case_t;

#define PC(id, container, t, r, b, l, f, x, y, w, h) \
    {#id, #container, {t, r, b, l}, f##u, (float)(x), (float)(y), (float)(w), (float)(h)}
static const padding_case_t cases[] = {
    PC(padding-zero, case-zero, 0, 0, 0, 0, 0, 0, 0, 80, 20),
    PC(padding-longhands, case-longhands, 192, 256, 128, 320, 0, 0, 0, 116, 40),
    PC(padding-em, case-em, 128, 128, 128, 128, 0, 0, 0, 96, 36),
    PC(padding-ex, case-ex, 128, 128, 128, 128, 0, 0, 0, 96, 36),
    PC(padding-pt, case-pt, 21, 21, 21, 21, 0, 0, 0, 82.625, 22.625),
    PC(padding-pc, case-pc, 256, 256, 256, 256, 0, 0, 0, 112, 52),
    PC(padding-percent, case-percent, 80, 160, 80, 40, 0x0F, 0, 0, 105, 40),
    PC(padding-short1, case-short1, 192, 192, 192, 192, 0, 0, 0, 104, 44),
    PC(padding-short2, case-short2, 128, 256, 128, 256, 0, 0, 0, 112, 36),
    PC(padding-short3, case-short3, 64, 192, 320, 192, 0, 0, 0, 104, 44),
    PC(padding-short4, case-short4, 64, 128, 192, 256, 0, 0, 0, 104, 36),
    PC(padding-override, case-override, 320, 192, 192, 192, 0, 0, 0, 104, 52),
    PC(padding-invalid-negative, case-invalid-negative, 128, 128, 128, 128, 0, 0, 0, 96, 36),
    PC(padding-invalid-auto, case-invalid-auto, 128, 128, 128, 128, 0, 0, 0, 96, 36),
    PC(padding-parent-default, case-family-default, 192, 160, 192, 160, 0x0A, 0, 0, 120, 64),
    PC(padding-child-default, case-family-default, 0, 0, 0, 0, 0, 20, 32, 40, 20),
    PC(padding-parent-inherit, case-family-inherit, 192, 160, 192, 160, 0x0A, 0, 0, 120, 88),
    PC(padding-child-inherit, case-family-inherit, 192, 160, 192, 160, 0x0A, 20, 32, 56, 44),
    PC(padding-auto-width, case-auto-width, 192, 192, 192, 192, 0, 0, 0, 200, 44),
    PC(padding-inline, case-inline, 192, 320, 64, 128, 0, 8, -12, 36, 36)
};
#undef PC

static uint16_t padding_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t padding_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int padding_visible(const athena_render_target_t* target,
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
    ATHENA_ALIGNAS(64) uint8_t bytes[PADDING_PACKAGE_CAPACITY];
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
    PADDING_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_PADDING) != 0u);
    PADDING_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(frame.layout.texts.count == 22u && frame.layout.glyphs.count == 22u &&
        frame.commands.count == 22u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PADDING_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_test_render_allocate(&pixels, PADDING_PIXEL_BYTES, 64u));
    PADDING_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        PADDING_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(stats.command_count == 22u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_padding_t padding;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = padding_node(&semantic, cases[index].id);
        const uint16_t parent = padding_node(&semantic, cases[index].container);
        uint8_t side;
        PADDING_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        PADDING_CHECK(padding_box(&frame.layout, node, &box) != 0u &&
            padding_box(&frame.layout, parent, &container) != 0u);
        PADDING_CHECK(athena_css1_padding(&semantic, node, &padding) == ATHENA_STATUS_SUCCESS);
        PADDING_CHECK(padding.node_index == node && padding.flags == cases[index].flags &&
            padding.reserved == 0u);
        for (side = 0u; side < 4u; ++side)
            PADDING_CHECK(padding.values_q4[side] == cases[index].values[side]);
        PADDING_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
    }
    {
        athena_layout_box_t box;
        PADDING_CHECK(padding_box(&frame.layout, padding_node(&semantic, "padding-child-inherit"), &box) &&
            box.padding[0] == 12.0f && box.padding[1] == 8.0f && box.padding[2] == 12.0f &&
            box.padding[3] == 8.0f);
        PADDING_CHECK(padding_box(&frame.layout, padding_node(&semantic, "padding-inline"), &box) &&
            box.padding[0] == 12.0f && box.padding[1] == 20.0f && box.padding[2] == 4.0f &&
            box.padding[3] == 8.0f);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        athena_layout_text_t text;
        athena_paint_command_t command;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        PADDING_CHECK(padding_visible(&target, &glyph) != 0);
        PADDING_CHECK(athena_layout_text(&frame.layout, glyph.text_index, &text) != 0u &&
            text.x == glyph.x && text.y == glyph.y && text.glyph_count == 1u);
        PADDING_CHECK(athena_paint_command(&frame, glyph.text_index, &command) != 0u &&
            command.kind == ATHENA_PAINT_TEXT && command.x == glyph.x && command.y == glyph.y &&
            command.width == 8.0f && command.source_index == glyph.text_index);
        ++visible;
    }
    PADDING_CHECK(visible == 22u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    {
        athena_layout_glyph_t glyphs[3];
        memcpy(glyphs, frame.layout.glyphs.data + (size_t)(frame.layout.glyphs.count - 3u) *
            sizeof(athena_layout_glyph_t), sizeof(glyphs));
        PADDING_CHECK(glyphs[0].x == 0.0f && glyphs[1].x == 16.0f && glyphs[2].x == 44.0f);
        PADDING_CHECK(glyphs[0].y == glyphs[1].y && glyphs[1].y == glyphs[2].y);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        PADDING_CHECK(output != 0);
        PADDING_CHECK(fwrite(pixels.data, 1u, PADDING_PIXEL_BYTES, output) == PADDING_PIXEL_BYTES);
        PADDING_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_padding_t first;
        athena_css1_padding_t original;
        athena_css1_padding_t second;
        athena_css1_padding_t query;
        uint8_t* records;
        PADDING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_PADDING, &section) != 0u && section.count == 41u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        PADDING_CHECK(athena_css1_padding(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 0x10u;
        memcpy(records, &first, sizeof(first));
        PADDING_CHECK(athena_css1_padding(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.values_q4[0] = -1;
        memcpy(records, &first, sizeof(first));
        PADDING_CHECK(athena_css1_padding(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        PADDING_CHECK(athena_css1_padding(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        PADDING_CHECK(athena_css1_padding(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        PADDING_CHECK(athena_css1_padding(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        PADDING_CHECK(athena_css1_padding(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    PADDING_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_PADDING, 0u) ==
        ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    PADDING_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_PADDING, 1u) ==
        ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PADDING_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 padding: 20 targets, 41 records, 22 runs/glyphs, one draw call: success\n");
    return 0;
}
