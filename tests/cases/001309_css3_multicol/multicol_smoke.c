#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define MULTICOL_CHECK(expression) \
    if (!(expression)) { printf("Multicol check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t multicol_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint16_t multicol_box(const athena_paint_frame_t* frame, uint16_t node,
    athena_layout_box_t* result)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (!athena_layout_box(&frame->layout, index, &box)) return ATHENA_INVALID_ID16;
        if (box.node_index == node)
        {
            *result = box;
            return index;
        }
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    const char* ids[15] = {"a0","a1","a2","a3","a4","a5","b0","b1","b2","b3","b4",
        "c0","c1","c2","c3"};
    const float rects[15][4] = {{20,20,100,60},{20,80,100,60},{130,20,100,60},{130,80,100,60},
        {240,20,100,60},{240,80,100,60},{20,220,150,60},{180,220,150,60},{20,280,310,20},
        {20,300,150,60},{20,360,150,60},{380,20,155,60},{380,80,155,60},
        {545,20,155,60},{545,80,155,60}};
    const uint16_t columns[15] = {0u,0u,1u,1u,2u,2u,0u,1u,0u,0u,0u,0u,0u,1u,1u};
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
    MULTICOL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    MULTICOL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    MULTICOL_CHECK(frame.commands.count == 18u && frame.batches.count == 18u);
    {
        const char* containers[3] = {"tracks","spanning","shorthand"};
        const uint16_t counts[3] = {3u,2u,2u};
        const uint16_t widths[3] = {0u,0u,1600u};
        const uint16_t flags[3] = {11u,11u,9u};
        for (index = 0u; index < 3u; ++index)
        {
            const uint16_t node = multicol_node(&semantic, containers[index]);
            athena_multicol_t record;
            MULTICOL_CHECK(node != ATHENA_INVALID_ID16);
            MULTICOL_CHECK(athena_multicol_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
                record.node_index == node && record.column_count == counts[index] &&
                record.column_width_q4 == widths[index] && record.column_gap_q4 == 160u &&
                record.column_fill == 0u && record.flags == flags[index]);
            MULTICOL_CHECK(athena_multicol(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS &&
                record.node_index == node && record.column_count == counts[index]);
        }
    }
    for (index = 0u; index < 15u; ++index)
    {
        const uint16_t node = multicol_node(&semantic, ids[index]);
        athena_multicol_item_t item;
        athena_layout_box_t box;
        MULTICOL_CHECK(node != ATHENA_INVALID_ID16 && multicol_box(&frame, node, &box) != ATHENA_INVALID_ID16);
        MULTICOL_CHECK(box.x == rects[index][0] && box.y == rects[index][1] &&
            box.width == rects[index][2] && box.height == rects[index][3]);
        MULTICOL_CHECK(athena_multicol_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS &&
            item.node_index == node && item.column_index == columns[index] &&
            item.flags == (index == 8u ? ATHENA_MULTICOL_SPAN_ALL : 0u));
        MULTICOL_CHECK(athena_multicol_item(&semantic, node, 0, &item) == ATHENA_STATUS_SUCCESS &&
            item.node_index == node && item.column_index == columns[index]);
    }
    {
        athena_multicol_t record;
        athena_multicol_item_t item;
        MULTICOL_CHECK(athena_multicol_at(&semantic, 3u, 0, &record) == ATHENA_STATUS_INVALID_ARGUMENT);
        MULTICOL_CHECK(athena_multicol_item_at(&semantic, 15u, 0, &item) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_multicol_t record;
        MULTICOL_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_MULTICOL_1, 0u) == ATHENA_STATUS_SUCCESS);
        MULTICOL_CHECK(athena_multicol(&semantic, multicol_node(&semantic, "tracks"), &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_multicol_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        MULTICOL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_MULTICOL_1, &section) != 0u && section.count == 3u &&
            section.stride == sizeof(athena_multicol_t));
        saved = payload[section.offset + 14u];
        payload[section.offset + 14u] ^= 1u;
        MULTICOL_CHECK(athena_multicol_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 14u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    MULTICOL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    MULTICOL_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    MULTICOL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    MULTICOL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    MULTICOL_CHECK(stats.command_count == 18u && stats.batch_count == 18u && stats.draw_call_count == 18u);
    MULTICOL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        MULTICOL_CHECK(output != 0);
        MULTICOL_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        MULTICOL_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    MULTICOL_CHECK(json != 0);
    MULTICOL_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"containers\":%u,\"items\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count, 3u) > 0);
    for (index = 0u; index < 15u; ++index)
    {
        athena_multicol_item_t item;
        MULTICOL_CHECK(athena_multicol_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS);
        MULTICOL_CHECK(fprintf(json, "%s{\"node\":%u,\"column\":%u,\"flags\":%u}",
            index != 0u ? "," : "", item.node_index, item.column_index, item.flags) > 0);
    }
    MULTICOL_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    MULTICOL_CHECK(fclose(json) == 0);
    MULTICOL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    MULTICOL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Multicol: 3 containers, 15 exact item DOMRects, 18 draw calls: success\n");
    return 0;
}
