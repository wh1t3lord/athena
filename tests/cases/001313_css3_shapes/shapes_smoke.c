#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define SHAPE_CHECK(expression) \
    if (!(expression)) { printf("Shapes check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t shape_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint8_t shape_box(const athena_paint_frame_t* frame, uint16_t node,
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
    SHAPE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    SHAPE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    SHAPE_CHECK(frame.commands.count == 6u && frame.batches.count == 6u);
    {
        athena_dom_node_t wrapper, float_node, after;
        uint16_t float_index, after_index;
        SHAPE_CHECK(athena_dom_node(&semantic, shape_node(&semantic, "shaped"), &wrapper) != 0u);
        SHAPE_CHECK(athena_dom_node(&semantic, wrapper.first_child, &float_node) != 0u);
        SHAPE_CHECK(athena_dom_node(&semantic, float_node.next_sibling, &after) != 0u);
        float_index = wrapper.first_child;
        after_index = float_node.next_sibling;
        for (index = 0u; index < 4u; ++index)
        {
            athena_shape_t record;
            SHAPE_CHECK(athena_shape_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
                record.node_index == float_index && record.kind == index && record.margin_q4 == 160u &&
                record.threshold_q8 == 64u && record.inset_q4[0] == 0u &&
                record.inset_q4[1] == (index == ATHENA_SHAPE_HISTORICAL ? 0u : 160u) &&
                record.inset_q4[2] == 0u && record.inset_q4[3] == 0u);
            SHAPE_CHECK(athena_shape(&semantic, float_index, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
                record.node_index == float_index && record.kind == index);
            if (index == ATHENA_SHAPE_HISTORICAL)
            {
                SHAPE_CHECK(record.flags == ATHENA_SHAPE_HISTORICAL_FLAG);
            }
            else if (index == ATHENA_SHAPE_IMAGE_THRESHOLD)
            {
                SHAPE_CHECK(record.flags == (ATHENA_SHAPE_EXCLUSION_ACTIVE | ATHENA_SHAPE_THRESHOLD_PRESENT));
            }
            else
            {
                SHAPE_CHECK(record.flags == ATHENA_SHAPE_EXCLUSION_ACTIVE);
            }
        }
        {
            athena_layout_box_t box;
            SHAPE_CHECK(shape_box(&frame, after_index, &box) != 0u && box.x == 240.0f &&
                box.y == 20.0f && box.width == 40.0f && box.height == 30.0f);
        }
    }
    {
        athena_dom_node_t wrapper, float_node;
        athena_layout_box_t box;
        SHAPE_CHECK(athena_dom_node(&semantic, shape_node(&semantic, "plain"), &wrapper) != 0u);
        SHAPE_CHECK(athena_dom_node(&semantic, wrapper.first_child, &float_node) != 0u);
        SHAPE_CHECK(shape_box(&frame, float_node.next_sibling, &box) != 0u && box.x == 60.0f &&
            box.y == 20.0f && box.width == 40.0f && box.height == 30.0f);
    }
    {
        athena_dom_node_t wrapper, float_node;
        athena_layout_box_t box;
        athena_shape_t record;
        SHAPE_CHECK(athena_dom_node(&semantic, shape_node(&semantic, "inset"), &wrapper) != 0u);
        SHAPE_CHECK(athena_dom_node(&semantic, wrapper.first_child, &float_node) != 0u);
        SHAPE_CHECK(athena_shape_at(&semantic, 4u, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == wrapper.first_child && record.kind == ATHENA_SHAPE_OUTSIDE &&
            record.flags == ATHENA_SHAPE_EXCLUSION_ACTIVE && record.inset_q4[1] == 160u &&
            record.margin_q4 == 0u && record.threshold_q8 == 0u);
        SHAPE_CHECK(athena_shape(&semantic, wrapper.first_child, ATHENA_SHAPE_OUTSIDE, 0,
            &record) == ATHENA_STATUS_SUCCESS && record.inset_q4[1] == 160u);
        SHAPE_CHECK(shape_box(&frame, float_node.next_sibling, &box) != 0u && box.x == 390.0f &&
            box.y == 20.0f && box.width == 40.0f && box.height == 30.0f);
    }
    {
        athena_shape_t record;
        SHAPE_CHECK(athena_shape_at(&semantic, 5u, 0, &record) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_shape_t record;
        SHAPE_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_SHAPES_1, 0u) == ATHENA_STATUS_SUCCESS);
        SHAPE_CHECK(athena_shape_at(&semantic, 0u, &extension, &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_shape_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        SHAPE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SHAPE_1, &section) != 0u && section.count == 5u &&
            section.stride == sizeof(athena_shape_t));
        saved = payload[section.offset + 20u];
        payload[section.offset + 20u] ^= 1u;
        SHAPE_CHECK(athena_shape_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 20u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    SHAPE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SHAPE_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    SHAPE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SHAPE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SHAPE_CHECK(stats.command_count == 6u && stats.batch_count == 6u && stats.draw_call_count == 6u);
    SHAPE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        SHAPE_CHECK(output != 0);
        SHAPE_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        SHAPE_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    SHAPE_CHECK(json != 0);
    SHAPE_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"records\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count) > 0);
    for (index = 0u; index < 5u; ++index)
    {
        athena_shape_t record;
        SHAPE_CHECK(athena_shape_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        SHAPE_CHECK(fprintf(json, "%s{\"node\":%u,\"kind\":%u,\"flags\":%u}",
            index != 0u ? "," : "", record.node_index, record.kind, record.flags) > 0);
    }
    SHAPE_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    SHAPE_CHECK(fclose(json) == 0);
    SHAPE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SHAPE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Shapes: 5 records, exact inset/margin exclusions and historical support: success\n");
    return 0;
}
