#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex min-size check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 65536u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t flex_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_box(const athena_layout_image_t* layout, const athena_semantic_image_t* semantic,
    const char* id, float x, float y, float width, float height)
{
    athena_layout_box_t box;
    const uint16_t node = flex_node(semantic, id);
    uint16_t index;
    FLEX_CHECK(node != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, &box) != 0u && box.node_index == node)
        {
            FLEX_CHECK(fabsf(box.x - x) <= 0.0001f && fabsf(box.y - y) <= 0.0001f &&
                fabsf(box.width - width) <= 0.0001f && fabsf(box.height - height) <= 0.0001f);
            return 0;
        }
    return 1;
}

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height; };
    const struct expected_box expected[] = {
        {"min-text",0,0,40,60}, {"min-text-item",0,0,80,60},
        {"min-specified",100,0,40,60}, {"min-specified-item",100,0,20,60},
        {"min-max",200,0,40,60}, {"min-max-item",200,0,48,60},
        {"min-word",300,0,40,60}, {"min-word-item",300,0,40,60},
        {"min-basis-zero",400,0,40,60}, {"min-basis-zero-item",400,0,80,60},
        {"min-explicit",500,0,40,60}, {"min-explicit-item",500,0,40,60},
        {"min-column",0,120,80,30}, {"min-column-first",0,120,80,20},
        {"min-column-second",0,140,80,20},
        {"min-zero-explicit",100,80,40,60}, {"min-zero-explicit-item",100,80,40,60},
        {"min-seventy",200,80,40,60}, {"min-seventy-item",200,80,70,60}
    };
    const float glyph_positions[20][2] = {
        {0,0},{16,0},{32,0},{48,0},{64,0},
        {100,0},{116,0},{132,0},{148,0},{164,0},
        {200,0},{216,0},{232,0},{248,0},{264,0},
        {300,0},{316,0},{332,0},{300,16},{316,16}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[FLEX_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    if (argc != 3) return 1;
    FLEX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    FLEX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, items;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u);
        FLEX_CHECK(containers.count == 9u && containers.stride == 12u &&
            items.count == 10u && items.stride == 18u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    FLEX_CHECK(frame.layout.texts.count == 10u && frame.layout.glyphs.count == 40u);
    for (index = 0u; index < 20u; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        FLEX_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
        if (index == 18u)
        {
            FLEX_CHECK((glyph.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) != 0u);
        }
    }
    {
        athena_layout_text_t text;
        athena_css3_sizing_t sizing;
        athena_css3_flex_item_t item;
        FLEX_CHECK(athena_layout_text(&frame.layout, 0u, &text) != 0u && text.reserved == 1280u);
        FLEX_CHECK(athena_layout_text(&frame.layout, 3u, &text) != 0u && text.reserved == 512u);
        FLEX_CHECK(athena_layout_text(&frame.layout, 4u, &text) != 0u && text.reserved == 0u);
        FLEX_CHECK(athena_layout_text(&frame.layout, 5u, &text) != 0u && text.reserved == 512u);
        FLEX_CHECK(athena_css3_sizing(&semantic, flex_node(&semantic, "min-text-item"), 0,
            &sizing) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FLEX_CHECK(athena_css3_sizing(&semantic, flex_node(&semantic, "min-specified-item"), 0,
            &sizing) == ATHENA_STATUS_SUCCESS &&
            (sizing.flags & ATHENA_CSS3_SIZING_MIN_WIDTH_AUTO) != 0u);
        FLEX_CHECK(athena_css3_sizing(&semantic, flex_node(&semantic, "min-explicit-item"), 0,
            &sizing) == ATHENA_STATUS_SUCCESS &&
            (sizing.flags & ATHENA_CSS3_SIZING_MIN_WIDTH_AUTO) == 0u);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "min-basis-zero-item"), 0,
            &item) == ATHENA_STATUS_SUCCESS && item.basis_kind == ATHENA_CSS3_FLEX_BASIS_LENGTH &&
            item.basis_length_q4 == 0 && item.shrink_q8 == 256u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        FLEX_CHECK(output != 0);
        FLEX_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        FLEX_CHECK(fclose(output) == 0);
    }
    FLEX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 flex min-size: 9 containers, 10 items, 19 DOMRects and 40 glyphs: success\n");
    return 0;
}
