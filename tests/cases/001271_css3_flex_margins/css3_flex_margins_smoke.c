#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex margins check failed at line %d\n", __LINE__); return 1; } \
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
        {"main-both",0,0,200,40}, {"main-both-item",80,0,40,20},
        {"main-start",220,0,200,40}, {"main-start-item",380,0,40,20},
        {"main-end",440,0,200,40}, {"main-end-item",440,0,40,20},
        {"main-two",0,80,200,40}, {"main-two-first",40,80,40,20}, {"main-two-second",120,80,40,20},
        {"cross-both",240,80,80,100}, {"cross-both-item",240,120,40,20},
        {"cross-start",360,80,80,100}, {"cross-start-item",360,160,40,20},
        {"cross-end",480,80,80,100}, {"cross-end-item",480,80,40,20},
        {"negative-free",0,200,40,40}, {"negative-free-item",0,200,40,20},
        {"reverse-auto",120,200,200,40}, {"reverse-auto-item",280,200,40,20},
        {"percentage-indefinite",360,200,40,40}, {"percentage-item",360,200,10,20},
        {"calc-indefinite",500,200,40,40}, {"calc-item",500,200,30,20}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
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
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u && containers.count == 11u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u && items.count == 12u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    {
        athena_css3_box_edges_t margins;
        athena_css3_flex_item_t item;
        FLEX_CHECK(athena_css3_box(&semantic, flex_node(&semantic, "main-both-item"),
            ATHENA_CSS3_BOX_MARGIN, 0, &margins) == ATHENA_STATUS_SUCCESS && margins.auto_sides == 0x0Au);
        FLEX_CHECK(athena_css3_box(&semantic, flex_node(&semantic, "cross-both-item"),
            ATHENA_CSS3_BOX_MARGIN, 0, &margins) == ATHENA_STATUS_SUCCESS && margins.auto_sides == 0x05u);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "percentage-item"), 0,
            &item) == ATHENA_STATUS_SUCCESS && item.basis_kind == ATHENA_CSS3_FLEX_BASIS_PERCENTAGE &&
            item.basis_percentage_q4 == 400);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "calc-item"), 0,
            &item) == ATHENA_STATUS_SUCCESS && item.basis_kind == ATHENA_CSS3_FLEX_BASIS_CALC &&
            item.basis_length_q4 == 320 && item.basis_percentage_q4 == 400);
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
    printf("CSS3 flex margins: 11 containers, 12 items and 23 exact DOMRects: success\n");
    return 0;
}
