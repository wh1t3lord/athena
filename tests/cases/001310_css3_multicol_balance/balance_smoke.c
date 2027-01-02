#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define BALANCE_CHECK(expression) \
    if (!(expression)) { printf("Multicol balance check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t balance_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint8_t balance_box(const athena_paint_frame_t* frame, uint16_t node,
    athena_layout_box_t* result)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (!athena_layout_box(&frame->layout, index, &box)) return 0u;
        if (box.node_index == node)
        {
            *result = box;
            return 1u;
        }
    }
    return 0u;
}

int main(int argc, char** argv)
{
    const char* ids[7] = {"a0","a1","a2","a3","b0","b1","b2"};
    const float rects[7][4] = {{20,20,150,20},{20,40,150,40},{20,80,150,60},{180,20,150,80},
        {20,220,150,50},{180,220,150,20},{180,240,150,30}};
    const uint16_t columns[7] = {0u,0u,0u,1u,0u,1u,1u};
    ATHENA_ALIGNAS(64) uint8_t bytes[8192];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    FILE* json;
    uint16_t index;
    if (argc != 4) return 1;
    BALANCE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    BALANCE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BALANCE_CHECK(frame.commands.count == 9u && frame.batches.count == 9u);
    for (index = 0u; index < 2u; ++index)
    {
        athena_multicol_t record;
        athena_layout_box_t box;
        const uint16_t node = balance_node(&semantic, index == 0u ? "balanced-a" : "balanced-b");
        BALANCE_CHECK(node != ATHENA_INVALID_ID16 && balance_box(&frame, node, &box) != 0u);
        BALANCE_CHECK(athena_multicol_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.column_count == 2u && record.column_width_q4 == 0u &&
            record.column_gap_q4 == 160u && record.column_fill == 1u && record.flags == 3u);
        BALANCE_CHECK(box.x == 20.0f && box.y == (index == 0u ? 20.0f : 220.0f) &&
            box.width == 310.0f && box.height == (index == 0u ? 120.0f : 50.0f));
    }
    for (index = 0u; index < 7u; ++index)
    {
        const uint16_t node = balance_node(&semantic, ids[index]);
        athena_multicol_item_t item;
        athena_layout_box_t box;
        BALANCE_CHECK(node != ATHENA_INVALID_ID16 && balance_box(&frame, node, &box) != 0u);
        BALANCE_CHECK(box.x == rects[index][0] && box.y == rects[index][1] &&
            box.width == rects[index][2] && box.height == rects[index][3]);
        BALANCE_CHECK(athena_multicol_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS &&
            item.node_index == node && item.column_index == columns[index] && item.flags == 0u);
        BALANCE_CHECK(athena_multicol_item(&semantic, node, 0, &item) == ATHENA_STATUS_SUCCESS &&
            item.column_index == columns[index]);
    }
    config.clear_color = 0xFFFFFFFFu;
    BALANCE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BALANCE_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    BALANCE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BALANCE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BALANCE_CHECK(stats.command_count == 9u && stats.batch_count == 9u && stats.draw_call_count == 9u);
    BALANCE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        BALANCE_CHECK(output != 0);
        BALANCE_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        BALANCE_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    BALANCE_CHECK(json != 0);
    BALANCE_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"containers\":%u,\"items\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count, 2u) > 0);
    for (index = 0u; index < 7u; ++index)
    {
        athena_multicol_item_t item;
        BALANCE_CHECK(athena_multicol_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS);
        BALANCE_CHECK(fprintf(json, "%s{\"node\":%u,\"column\":%u,\"flags\":%u}",
            index != 0u ? "," : "", item.node_index, item.column_index, item.flags) > 0);
    }
    BALANCE_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    BALANCE_CHECK(fclose(json) == 0);
    BALANCE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BALANCE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Multicol balance: 2 auto-height containers, 7 exact DOMRects: success\n");
    return 0;
}
