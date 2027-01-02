#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define REGION_CHECK(expression) \
    if (!(expression)) { printf("Regions check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t region_node(const athena_semantic_image_t* semantic, const char* id)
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
    ATHENA_ALIGNAS(64) uint8_t bytes[4096];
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
    REGION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    REGION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    REGION_CHECK(frame.commands.count == 3u && frame.batches.count == 3u);
    for (index = 0u; index < 3u; ++index)
    {
        athena_region_flow_t record;
        const uint16_t node = region_node(&semantic, index == 0u ? "source" :
            index == 1u ? "target" : "overflow");
        athena_layout_box_t box;
        uint16_t box_index;
        uint8_t found = 0u;
        REGION_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            if (!athena_layout_box(&frame.layout, box_index, &box)) return 1;
            if (box.node_index != node) continue;
            REGION_CHECK(box.x == (index == 0u ? 20.0f : index == 1u ? 100.0f : 180.0f) &&
                box.y == 20.0f && box.width == 40.0f && box.height == 30.0f);
            found = 1u;
            break;
        }
        REGION_CHECK(found != 0u);
        REGION_CHECK(athena_region_flow_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.kind == index);
        REGION_CHECK(athena_region_flow(&semantic, node, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.kind == index &&
            ((index != 2u && record.flow_name_id != ATHENA_INVALID_ID16 &&
              record.flags == 0u) ||
             (index == 2u && record.flow_name_id == ATHENA_INVALID_ID16 &&
              record.flags == ATHENA_REGION_FLOW_BREAK)));
        if (index != 2u)
        {
            athena_text_view_t name;
            REGION_CHECK(athena_semantic_string(&semantic, record.flow_name_id, &name) != 0u &&
                name.size == 7u && memcmp(name.data, "content", 7u) == 0);
        }
    }
    {
        athena_region_flow_t record;
        REGION_CHECK(athena_region_flow_at(&semantic, 3u, 0, &record) == ATHENA_STATUS_INVALID_ARGUMENT);
        REGION_CHECK(athena_region_flow(&semantic, region_node(&semantic, "source"),
            ATHENA_REGION_OVERFLOW, 0, &record) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_region_flow_t record;
        REGION_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_REGIONS_3, 0u) == ATHENA_STATUS_SUCCESS);
        REGION_CHECK(athena_region_flow_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_region_flow_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        REGION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_REGION_FLOW_3, &section) != 0u && section.count == 3u &&
            section.stride == sizeof(athena_region_flow_t));
        saved = payload[section.offset + 10u];
        payload[section.offset + 10u] ^= 1u;
        REGION_CHECK(athena_region_flow_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 10u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    REGION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    REGION_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    REGION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    REGION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    REGION_CHECK(stats.command_count == 3u && stats.batch_count == 3u && stats.draw_call_count == 3u);
    REGION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        REGION_CHECK(output != 0);
        REGION_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        REGION_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    REGION_CHECK(json != 0);
    REGION_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"records\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count) > 0);
    for (index = 0u; index < 3u; ++index)
    {
        athena_region_flow_t record;
        REGION_CHECK(athena_region_flow_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        REGION_CHECK(fprintf(json, "%s{\"node\":%u,\"kind\":%u,\"flags\":%u}",
            index != 0u ? "," : "", record.node_index, record.kind, record.flags) > 0);
    }
    REGION_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    REGION_CHECK(fclose(json) == 0);
    REGION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    REGION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Regions: 3 historical flow records, no reflow claim, exact pixels: success\n");
    return 0;
}
