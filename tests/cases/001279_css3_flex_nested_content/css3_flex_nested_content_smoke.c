#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex nested content check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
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
        {"min",0,0,120,60}, {"min-item",0,0,44,60}, {"min-child",0,0,44,44},
        {"max",150,0,120,60}, {"max-item",150,0,92,60}, {"max-child",150,0,92,28},
        {"min-multi",300,0,120,60}, {"min-multi-item",300,0,70,60},
        {"min-multi-child",300,0,70,44}, {"min-multi-fixed",300,44,70,10},
        {"max-multi",450,0,120,60}, {"max-multi-item",450,0,92,60},
        {"max-multi-child",450,0,92,28}, {"max-multi-fixed",450,28,70,10},
        {"clamped",0,150,120,60}, {"clamped-item",0,150,52,60}, {"clamped-child",0,150,52,44},
        {"column",200,150,40,100}, {"column-item",200,150,40,72},
        {"column-first",200,150,40,28}, {"column-second",200,178,40,44}
    };
    const float glyph_positions[31][2] = {
        {6,6},{22,6},{38,6},{6,22},{22,22},
        {156,6},{172,6},{188,6},{204,6},{220,6},
        {306,6},{322,6},{338,6},{306,22},{322,22},
        {456,6},{472,6},{488,6},{504,6},{520,6},
        {6,156},{22,156},{38,156},{6,172},{22,172},
        {206,156},{206,184},{222,184},{238,184},{206,200},{222,200}
    };
    const char* item_ids[] = {"min-item", "max-item", "min-multi-item", "max-multi-item",
        "clamped-item", "column-item"};
    const uint8_t item_kinds[] = {5, 6, 5, 6, 6, 6};
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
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
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u && containers.count == 6u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u && items.count == 6u);
        FLEX_CHECK(containers.stride == 12u && items.stride == 18u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    for (index = 0u; index < 6u; ++index)
    {
        athena_css3_flex_item_t item;
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, item_ids[index]), 0,
            &item) == ATHENA_STATUS_SUCCESS && item.basis_kind == item_kinds[index] &&
            item.basis_length_q4 == 0 && item.basis_percentage_q4 == 0);
    }
    FLEX_CHECK(frame.layout.texts.count == 19u && frame.layout.glyphs.count == 31u);
    FLEX_CHECK(frame.commands.count == 34u && frame.batches.count == 22u);
    for (index = 0u; index < 31u; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        FLEX_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(stats.command_count == 34u && stats.batch_count == 22u && stats.draw_call_count == 22u);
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
    printf("CSS3 flex nested content: 6 containers, 6 items, 21 DOMRects and 31 glyphs: success\n");
    return 0;
}
