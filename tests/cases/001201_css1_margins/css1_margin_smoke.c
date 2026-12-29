#include "../../support/render_test.h"

#define MARGIN_CHECK(expression) \
    if (!(expression)) { printf("CSS1 margin check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define MARGIN_PACKAGE_CAPACITY 20480u
#define MARGIN_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct margin_case_t
{
    const char* id;
    const char* container;
    int16_t values[4];
    uint8_t flags;
    float x;
    float y;
    float width;
    float height;
} margin_case_t;

#define MC(id, container, t, r, b, l, f, x, y, w, h) \
    {#id, #container, {t, r, b, l}, f##u, (float)(x), (float)(y), (float)(w), (float)(h)}
static const margin_case_t cases[] = {
    MC(margin-zero, case-zero, 0, 0, 0, 0, 0, 1, 1, 80, 20),
    MC(margin-longhands, case-longhands, 192, 256, 128, 320, 0, 21, 13, 80, 20),
    MC(margin-negative, case-negative, -128, -64, -192, -256, 0, -15, -7, 80, 20),
    MC(margin-em, case-em, 128, 128, 128, 128, 0, 9, 9, 80, 20),
    MC(margin-ex, case-ex, 128, 128, 128, 128, 0, 9, 9, 80, 20),
    MC(margin-pt, case-pt, 21, 21, 21, 21, 0, 2.3125, 2.3125, 80, 20),
    MC(margin-pc, case-pc, 256, 256, 256, 256, 0, 17, 17, 80, 20),
    MC(margin-percent, case-percent, 80, 160, -80, 40, 0x0F, 6, 11, 80, 20),
    MC(margin-auto-both, case-auto-both, 0, 0, 0, 0, 0xA0, 61, 1, 80, 20),
    MC(margin-auto-left, case-auto-left, 0, 160, 0, 0, 0x80, 111, 1, 80, 20),
    MC(margin-short1, case-short1, 192, 192, 192, 192, 0, 13, 13, 80, 20),
    MC(margin-short2, case-short2, 128, 256, 128, 256, 0, 17, 9, 80, 20),
    MC(margin-short3, case-short3, 64, 192, 320, 192, 0, 13, 5, 80, 20),
    MC(margin-short4, case-short4, 64, 128, 192, 256, 0, 17, 5, 80, 20),
    MC(margin-override, case-override, 320, 192, 192, 192, 0, 13, 21, 80, 20),
    MC(margin-invalid, case-invalid, 128, 128, 128, 128, 0, 9, 9, 80, 20),
    MC(margin-parent-default, case-family-default, 192, 160, 192, 160, 0x0A, 21, 13, 82, 42),
    MC(margin-child-default, case-family-default, 0, 0, 0, 0, 0, 22, 34, 40, 20),
    MC(margin-parent-inherit, case-family-inherit, 192, 160, 192, 160, 0x0A, 21, 13, 82, 66),
    MC(margin-child-inherit, case-family-inherit, 192, 160, 192, 160, 0x0A, 30, 46, 40, 20),
    MC(collapse-positive-a, case-collapse-positive, 0, 0, 384, 0, 0, 1, 1, 80, 20),
    MC(collapse-positive-b, case-collapse-positive, 192, 0, 0, 0, 0, 1, 45, 80, 20),
    MC(collapse-negative-a, case-collapse-negative, 0, 0, -128, 0, 0, 1, 1, 80, 20),
    MC(collapse-negative-b, case-collapse-negative, -64, 0, 0, 0, 0, 1, 13, 80, 20),
    MC(collapse-mixed-a, case-collapse-mixed, 0, 0, 256, 0, 0, 1, 1, 80, 20),
    MC(collapse-mixed-b, case-collapse-mixed, -64, 0, 0, 0, 0, 1, 33, 80, 20),
    MC(margin-inline, case-inline, 320, 128, 320, 192, 0, 21, 1, 8, 20)
};
#undef MC

static uint16_t margin_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t margin_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int margin_visible(const athena_render_target_t* target,
    const athena_layout_glyph_t* glyph)
{
    const int16_t left = (int16_t)(glyph->x + 0.5f);
    const int16_t top = (int16_t)(glyph->y + 0.5f);
    uint16_t row;
    if (top < 0) return 0;
    for (row = 0u; row < 14u; ++row)
    {
        int16_t column;
        for (column = 0; column < 10; ++column)
        {
            const int16_t x = left + column;
            const uint8_t* pixel;
            if (x < 0 || x >= 640) continue;
            pixel = target->pixels + (size_t)(top + (int16_t)row) * target->stride_bytes +
                (size_t)x * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[MARGIN_PACKAGE_CAPACITY];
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
    MARGIN_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_MARGIN) != 0u);
    MARGIN_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(frame.layout.texts.count == 29u && frame.layout.glyphs.count == 29u &&
        frame.commands.count == 29u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    MARGIN_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_test_render_allocate(&pixels, MARGIN_PIXEL_BYTES, 64u));
    MARGIN_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        MARGIN_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(stats.command_count == 29u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_margin_t margin;
        athena_layout_box_t box;
        athena_layout_box_t container;
        const uint16_t node = margin_node(&semantic, cases[index].id);
        const uint16_t parent = margin_node(&semantic, cases[index].container);
        uint8_t side;
        MARGIN_CHECK(node != ATHENA_INVALID_ID16 && parent != ATHENA_INVALID_ID16);
        MARGIN_CHECK(margin_box(&frame.layout, node, &box) != 0u &&
            margin_box(&frame.layout, parent, &container) != 0u);
        MARGIN_CHECK(athena_css1_margin(&semantic, node, &margin) == ATHENA_STATUS_SUCCESS);
        MARGIN_CHECK(margin.node_index == node && margin.flags == cases[index].flags &&
            margin.reserved == 0u);
        for (side = 0u; side < 4u; ++side)
            MARGIN_CHECK(margin.values_q4[side] == cases[index].values[side]);
        MARGIN_CHECK(box.x - container.x == cases[index].x && box.y - container.y == cases[index].y &&
            box.width == cases[index].width && box.height == cases[index].height);
    }
    {
        athena_layout_box_t box;
        MARGIN_CHECK(margin_box(&frame.layout, margin_node(&semantic, "margin-auto-both"), &box) &&
            box.margin[1] == 60.0f && box.margin[3] == 60.0f);
        MARGIN_CHECK(margin_box(&frame.layout, margin_node(&semantic, "margin-auto-left"), &box) &&
            box.margin[1] == 10.0f && box.margin[3] == 110.0f);
        MARGIN_CHECK(margin_box(&frame.layout, margin_node(&semantic, "margin-child-inherit"), &box) &&
            box.margin[0] == 12.0f && box.margin[1] == 8.0f && box.margin[2] == 12.0f &&
            box.margin[3] == 8.0f);
        MARGIN_CHECK(margin_box(&frame.layout, margin_node(&semantic, "margin-inline"), &box) &&
            box.margin[0] == 0.0f && box.margin[2] == 0.0f && box.margin[1] == 8.0f &&
            box.margin[3] == 12.0f);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        athena_layout_text_t text;
        athena_paint_command_t command;
        athena_dom_node_t source;
        int shown;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        MARGIN_CHECK(athena_layout_text(&frame.layout, glyph.text_index, &text) != 0u &&
            text.x == glyph.x && text.y == glyph.y && text.glyph_count == 1u);
        shown = margin_visible(&target, &glyph);
        if (shown != 0) ++visible;
        else
        {
            MARGIN_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u &&
                source.parent == margin_node(&semantic, "margin-negative"));
        }
        MARGIN_CHECK(athena_paint_command(&frame, glyph.text_index, &command) != 0u &&
            command.kind == ATHENA_PAINT_TEXT && command.x == glyph.x && command.y == glyph.y &&
            command.width == 8.0f && command.source_index == glyph.text_index);
    }
    MARGIN_CHECK(visible == 28u && athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        MARGIN_CHECK(output != 0);
        MARGIN_CHECK(fwrite(pixels.data, 1u, MARGIN_PIXEL_BYTES, output) == MARGIN_PIXEL_BYTES);
        MARGIN_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_margin_t first;
        athena_css1_margin_t original;
        athena_css1_margin_t second;
        athena_css1_margin_t query;
        uint8_t* records;
        MARGIN_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_MARGIN, &section) != 0u && section.count == 52u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        MARGIN_CHECK(athena_css1_margin(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 0x11u;
        memcpy(records, &first, sizeof(first));
        MARGIN_CHECK(athena_css1_margin(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        MARGIN_CHECK(athena_css1_margin(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        MARGIN_CHECK(athena_css1_margin(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        MARGIN_CHECK(athena_css1_margin(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        MARGIN_CHECK(athena_css1_margin(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    MARGIN_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_MARGIN, 0u) ==
        ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    MARGIN_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_MARGIN, 1u) ==
        ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    MARGIN_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 margins: 27 targets, 52 records, 29 runs/glyphs, one draw call: success\n");
    return 0;
}
