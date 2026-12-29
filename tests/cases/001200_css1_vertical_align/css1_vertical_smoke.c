#include "../../support/render_test.h"

#define VERTICAL_CHECK(expression) \
    if (!(expression)) { printf("CSS1 vertical check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define VERTICAL_PACKAGE_CAPACITY 20480u

typedef struct vertical_case_t
{
    const char* id;
    const char* row;
    int16_t offset;
    uint16_t kind;
    float relative;
    float line_height;
} vertical_case_t;

static const vertical_case_t cases[] = {
    {"vertical-baseline", "row-baseline", 0, 0u, 0.0f, 20.0f},
    {"vertical-sub", "row-sub", 0, 1u, 4.1875f, 24.1875f},
    {"vertical-super", "row-super", 0, 2u, -6.328125f, 26.328125f},
    {"vertical-text-top", "row-text-top", 0, 3u, 0.0f, 20.0f},
    {"vertical-text-bottom", "row-text-bottom", 0, 4u, -1.0f, 21.0f},
    {"vertical-middle", "row-middle", 0, 5u, 1.078125f, 21.078125f},
    {"vertical-top-raise", "row-top", 192, 8u, -12.0f, 32.0f},
    {"vertical-top", "row-top", 0, 6u, -12.0f, 32.0f},
    {"vertical-bottom-raise", "row-bottom", 192, 8u, -12.0f, 32.0f},
    {"vertical-bottom", "row-bottom", 0, 7u, 0.0f, 32.0f},
    {"vertical-length", "row-length", 192, 8u, -12.0f, 32.0f},
    {"vertical-negative", "row-negative", -128, 8u, 8.0f, 28.0f},
    {"vertical-em", "row-em", 128, 8u, -8.0f, 28.0f},
    {"vertical-ex", "row-ex", 128, 8u, -8.0f, 28.0f},
    {"vertical-pc", "row-pc", 256, 8u, -16.0f, 36.0f},
    {"vertical-pt", "row-pt", 21, 8u, -1.3125f, 21.3125f},
    {"vertical-percent", "row-percent", 800, 0x8008u, -10.0f, 30.0f},
    {"vertical-percent-negative", "row-percent-negative", -400, 0x8008u, 5.0f, 25.0f},
    {"vertical-parent", "row-inheritance", 64, 8u, -4.0f, 28.0f},
    {"vertical-child-default", "row-inheritance", 0, 0u, -4.0f, 28.0f},
    {"vertical-child-zero", "row-inheritance", 0, 8u, -4.0f, 28.0f},
    {"vertical-child-inherit", "row-inheritance", 64, 8u, -8.0f, 28.0f},
    {"vertical-child-length", "row-inheritance", -32, 8u, -2.0f, 28.0f},
    {"vertical-invalid", "row-invalid", 128, 8u, -8.0f, 28.0f}
};

static uint16_t vertical_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t vertical_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static uint16_t vertical_base_y(const athena_layout_image_t* layout,
    const athena_semantic_image_t* image, uint16_t row, float* y)
{
    uint16_t index;
    for (index = 0u; index < layout->texts.count; ++index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        athena_layout_glyph_t glyph;
        athena_dom_node_t source;
        if (!athena_layout_text(layout, index, &text) ||
            !athena_dom_node(image, text.node_index, &source)) return 0u;
        if (source.parent != row) continue;
        if (athena_layout_glyphs(layout, index, &glyphs) != ATHENA_STATUS_SUCCESS) return 0u;
        memcpy(&glyph, glyphs.data, sizeof(glyph));
        if (glyph.codepoint != 88u) continue;
        *y = glyph.y;
        return 1u;
    }
    return 0u;
}

static int vertical_visible(const athena_render_target_t* target,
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
    ATHENA_ALIGNAS(64) uint8_t bytes[VERTICAL_PACKAGE_CAPACITY];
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
    VERTICAL_CHECK(athena_feature_set_contains(&features,
        ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN) != 0u);
    VERTICAL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(frame.layout.texts.count == 60u && frame.layout.glyphs.count == 60u &&
        frame.commands.count == 60u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    VERTICAL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    VERTICAL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(stats.command_count == 60u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_vertical_align_t vertical;
        athena_layout_box_t box;
        athena_layout_text_t text;
        athena_layout_glyph_t glyph;
        athena_paint_command_t command;
        athena_package_section_view_t glyphs;
        const uint16_t node = vertical_node(&semantic, cases[index].id);
        const uint16_t row = vertical_node(&semantic, cases[index].row);
        float base_y = 0.0f;
        uint16_t text_index;
        uint16_t found = 0u;
        VERTICAL_CHECK(node != ATHENA_INVALID_ID16 && row != ATHENA_INVALID_ID16);
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, node, &vertical) == ATHENA_STATUS_SUCCESS);
        VERTICAL_CHECK(vertical.node_index == node && vertical.offset_q4 == cases[index].offset &&
            vertical.kind == cases[index].kind && vertical.reserved == 0u);
        VERTICAL_CHECK(vertical_box(&frame.layout, row, &box) != 0u &&
            box.height == cases[index].line_height);
        VERTICAL_CHECK(vertical_base_y(&frame.layout, &semantic, row, &base_y) != 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_dom_node_t source;
            VERTICAL_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            VERTICAL_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent != node) continue;
            ++found;
            VERTICAL_CHECK(text.glyph_count == 1u);
            VERTICAL_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) ==
                ATHENA_STATUS_SUCCESS && glyphs.count == 1u);
            memcpy(&glyph, glyphs.data, sizeof(glyph));
            VERTICAL_CHECK(glyph.y - base_y == cases[index].relative && text.y == glyph.y);
            VERTICAL_CHECK(athena_paint_command(&frame, text_index, &command) != 0u &&
                command.kind == ATHENA_PAINT_TEXT && command.x == text.x && command.y == text.y &&
                command.width == 8.0f && command.source_index == text_index);
        }
        VERTICAL_CHECK(found == 1u);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        VERTICAL_CHECK(vertical_visible(&target, &glyph) != 0);
        ++visible;
    }
    VERTICAL_CHECK(visible == 60u && athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        VERTICAL_CHECK(output != 0);
        VERTICAL_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        VERTICAL_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_vertical_align_t first;
        athena_css1_vertical_align_t original;
        athena_css1_vertical_align_t second;
        athena_css1_vertical_align_t query;
        uint8_t* records;
        VERTICAL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_VERTICAL_ALIGN, &section) != 0u && section.count == 45u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.kind = 0x4000u;
        memcpy(records, &first, sizeof(first));
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        VERTICAL_CHECK(athena_css1_vertical_align(&semantic, original.node_index, &first) ==
            ATHENA_STATUS_SUCCESS);
        VERTICAL_CHECK(athena_css1_vertical_align(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    VERTICAL_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN, 0u) ==
        ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    VERTICAL_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN, 1u) ==
        ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    VERTICAL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 vertical-align: 24 targets, 60 runs/glyphs, 60 visible glyphs, one draw call: success\n");
    return 0;
}
