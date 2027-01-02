#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define CONTAIN_CHECK(expression) \
    if (!(expression)) { printf("Containment check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t contain_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint16_t contain_box(const athena_paint_frame_t* frame, uint16_t node,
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
    const char* ids[9] = {"none","strict","content","size","inline-size","paint","layout",
        "layout-ref","style-only"};
    const uint16_t flags[9] = {0u,15u,11u,4u,16u,2u,1u,0u,8u};
    const float parent[9][4] = {{20,20,120,40},{200,20,120,0},{380,20,120,40},
        {20,160,128,8},{200,160,0,30},{380,160,120,60},{20,360,120,40},
        {200,320,120,40},{380,320,120,40}};
    const float child[9][4] = {{20,20,60,40},{200,20,60,40},{380,20,60,40},
        {24,164,60,40},{200,160,80,30},{490,210,60,40},{20,360,60,40},
        {200,320,60,40},{380,320,60,40}};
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
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
        {
            printf("Containment package open failed: %u\n", (unsigned)open_status);
            return 1;
        }
    }
    CONTAIN_CHECK(package.read_calls == 2u);
    CONTAIN_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    CONTAIN_CHECK(frame.commands.count == 20u && frame.batches.count == 16u && frame.clips.count == 14u);
    for (index = 0u; index < 9u; ++index)
    {
        const uint16_t node = contain_node(&semantic, ids[index]);
        athena_containment_t record;
        athena_layout_box_t box, descendant;
        const uint16_t box_index = contain_box(&frame, node, &box);
        CONTAIN_CHECK(node != ATHENA_INVALID_ID16 && box_index != ATHENA_INVALID_ID16);
        CONTAIN_CHECK(athena_containment_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.flags == flags[index] && record.effective_flags == flags[index]);
        CONTAIN_CHECK(athena_containment(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.flags == flags[index]);
        CONTAIN_CHECK(box.x == parent[index][0] && box.y == parent[index][1] &&
            box.width == parent[index][2] && box.height == parent[index][3]);
        CONTAIN_CHECK(athena_layout_box(&frame.layout, (uint16_t)(box_index + 1u), &descendant) != 0u &&
            descendant.parent == box_index && descendant.x == child[index][0] &&
            descendant.y == child[index][1] && descendant.width == child[index][2] &&
            descendant.height == child[index][3]);
    }
    {
        athena_containment_t record;
        CONTAIN_CHECK(athena_containment_at(&semantic, 9u, 0, &record) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_containment_t record;
        CONTAIN_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_CONTAINMENT, 0u) == ATHENA_STATUS_SUCCESS);
        CONTAIN_CHECK(athena_containment(&semantic, contain_node(&semantic, "paint"), &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_containment_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        CONTAIN_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONTAINMENT, &section) != 0u && section.count == 9u &&
            section.stride == sizeof(athena_containment_t));
        saved = payload[section.offset + 4u];
        payload[section.offset + 4u] |= 0x80u;
        CONTAIN_CHECK(athena_containment_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 4u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    CONTAIN_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    CONTAIN_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    CONTAIN_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CONTAIN_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CONTAIN_CHECK(stats.command_count == 20u && stats.batch_count == 16u);
    CONTAIN_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        CONTAIN_CHECK(output != 0);
        CONTAIN_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        CONTAIN_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    CONTAIN_CHECK(json != 0);
    CONTAIN_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"records\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count) > 0);
    for (index = 0u; index < 9u; ++index)
    {
        athena_containment_t record;
        CONTAIN_CHECK(athena_containment_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        CONTAIN_CHECK(fprintf(json, "%s{\"node\":%u,\"flags\":%u,\"effective_flags\":%u}",
            index != 0u ? "," : "", record.node_index, record.flags, record.effective_flags) > 0);
    }
    CONTAIN_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    CONTAIN_CHECK(fclose(json) == 0);
    CONTAIN_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CONTAIN_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Containment: 9 records, exact parent/child geometry, %u draw calls: success\n",
        stats.draw_call_count);
    return 0;
}
