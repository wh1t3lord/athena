#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid auto margins check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t grid_node(const athena_semantic_image_t* semantic, const char* id)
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

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height, top, right, bottom, left; };
    const struct expected_box expected[] = {
        {"horizontal",0,0,160,60,0,0,0,0}, {"horizontal-a",30,0,10,8,0,0,0,30},
        {"horizontal-b",55,0,10,8,0,15,0,15}, {"horizontal-c",0,30,10,8,0,30,0,0},
        {"horizontal-d",80,30,0,8,0,0,0,40}, {"vertical",240,0,80,120,0,0,0,0},
        {"vertical-a",240,22,10,8,22,0,0,0}, {"vertical-b",240,41,10,8,11,0,11,0},
        {"vertical-c",240,60,50,8,0,0,0,0}, {"span",400,0,140,60,0,0,0,0},
        {"span-a",435,0,10,8,0,35,0,35}, {"span-b",440,52,10,8,22,0,0,0},
        {"negative",0,160,80,60,0,0,0,0}, {"negative-a",0,160,50,8,0,0,0,0}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
    GRID_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    GRID_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, tracks, items, alignment, item_alignment;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 4u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 14u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 10u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &alignment) != 0u && alignment.count == 4u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1, &item_alignment) != 0u &&
            item_alignment.count == 10u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        const uint16_t node = grid_node(&semantic, expected[index].id);
        uint16_t box_index;
        GRID_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            if (athena_layout_box(&frame.layout, box_index, &box) == 0u || box.node_index != node)
                continue;
            GRID_CHECK(fabsf(box.x - expected[index].x) <= 0.0001f &&
                fabsf(box.y - expected[index].y) <= 0.0001f &&
                fabsf(box.width - expected[index].width) <= 0.0001f &&
                fabsf(box.height - expected[index].height) <= 0.0001f &&
                fabsf(box.margin[0] - expected[index].top) <= 0.0001f &&
                fabsf(box.margin[1] - expected[index].right) <= 0.0001f &&
                fabsf(box.margin[2] - expected[index].bottom) <= 0.0001f &&
                fabsf(box.margin[3] - expected[index].left) <= 0.0001f);
            break;
        }
        GRID_CHECK(box_index < frame.layout.boxes.count);
    }
    {
        athena_css3_grid_item_alignment_t alignment;
        GRID_CHECK(athena_css3_grid_item_alignment(&semantic, grid_node(&semantic, "horizontal-c"),
            0, &alignment) == ATHENA_STATUS_SUCCESS && alignment.justify_self ==
            ATHENA_CSS3_GRID_ALIGNMENT_CENTER && alignment.align_self == ATHENA_CSS3_GRID_ALIGNMENT_AUTO);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 9u && frame.batches.count == 9u &&
        stats.command_count == 9u && stats.batch_count == 9u && stats.draw_call_count == 9u);
    GRID_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        GRID_CHECK(output != 0);
        GRID_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        GRID_CHECK(fclose(output) == 0);
    }
    GRID_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS Grid auto margins: 4 containers, 14 tracks, 10 items and 14 exact DOMRects: success\n");
    return 0;
}
