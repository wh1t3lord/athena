#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex baselines check failed at line %d\n", __LINE__); return 1; } \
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
        {"first-set",0,0,220,60}, {"first-lines",0,8,10,20}, {"first-single",10,0,20,20},
        {"last-set",240,0,220,60}, {"last-lines",240,38,10,20}, {"last-single",250,40,20,20},
        {"override-set",240,100,220,60}, {"override-lines",240,100,10,20},
        {"override-single",250,140,20,20},
        {"inherited-set",0,200,220,60}, {"inherited-lines",0,238,10,20},
        {"inherited-single",10,240,20,20},
        {"empty-set",240,300,220,60}, {"empty-box",240,346,0,10}, {"empty-single",240,340,20,20}
    };
    const float glyph_positions[13][2] = {
        {0,8},{0,18},{10,0},{240,38},{240,48},{250,40},
        {240,100},{240,110},{250,140},{0,238},{0,248},{10,240},{240,340}
    };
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
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u && containers.count == 5u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u && items.count == 10u);
        FLEX_CHECK(containers.stride == 12u && items.stride == 18u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    FLEX_CHECK(frame.layout.texts.count == 13u && frame.layout.glyphs.count == 13u);
    for (index = 0u; index < 13u; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        FLEX_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
    }
    {
        athena_css3_flex_container_t container;
        athena_css3_flex_item_t item;
        FLEX_CHECK(athena_css3_flex_container(&semantic, flex_node(&semantic, "last-set"), 0,
            &container) == ATHENA_STATUS_SUCCESS &&
            (container.flags & ATHENA_CSS3_FLEX_CONTAINER_LAST_BASELINE) != 0u &&
            container.align_items == ATHENA_CSS3_FLEX_ALIGN_BASELINE);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "override-lines"), 0,
            &item) == ATHENA_STATUS_SUCCESS &&
            (item.flags & ATHENA_CSS3_FLEX_ITEM_LAST_BASELINE) == 0u &&
            item.align_self == ATHENA_CSS3_FLEX_SELF_BASELINE);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "inherited-lines"), 0,
            &item) == ATHENA_STATUS_SUCCESS &&
            (item.flags & ATHENA_CSS3_FLEX_ITEM_INHERIT) != 0u);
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
    printf("CSS3 flex baselines: 5 containers, 10 items, 15 DOMRects and 13 glyphs: success\n");
    return 0;
}
