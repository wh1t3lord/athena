#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define WILL_CHECK(expression) \
    if (!(expression)) { printf("Will Change check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t will_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint8_t will_text(const athena_semantic_image_t* semantic, uint16_t id,
    const char* expected)
{
    athena_text_view_t text;
    const size_t size = strlen(expected);
    return (uint8_t)(athena_semantic_string(semantic, id, &text) != 0u &&
        text.size == size && memcmp(text.data, expected, size) == 0);
}

int main(int argc, char** argv)
{
    const char* ids[10] = {"auto","transform","opacity","scroll","contents","multiple","custom",
        "initial","parent-hint","inherit"};
    const uint16_t flags[10] = {0u,0x21u,0x22u,4u,8u,0x23u,0x10u,0u,0x21u,0x61u};
    const uint16_t counts[10] = {0u,1u,1u,1u,1u,2u,2u,0u,1u,1u};
    const char* property_ids[10] = {"transform","opacity","scroll","contents","multiple","multiple",
        "custom","custom","parent-hint","inherit"};
    const char* names[10] = {"transform","opacity","scroll-position","contents","transform","opacity",
        "left","background-color","transform","transform"};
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
    WILL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    WILL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    WILL_CHECK(frame.commands.count == 9u && frame.batches.count == 9u);
    for (index = 0u; index < 10u; ++index)
    {
        const uint16_t node = will_node(&semantic, ids[index]);
        athena_will_change_t record;
        WILL_CHECK(node != ATHENA_INVALID_ID16);
        WILL_CHECK(athena_will_change_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.flags == flags[index] && record.property_count == counts[index]);
        WILL_CHECK(athena_will_change(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.node_index == node && record.flags == flags[index]);
    }
    for (index = 0u; index < 10u; ++index)
    {
        athena_will_change_property_t property;
        WILL_CHECK(athena_will_change_property_at(&semantic, index, 0, &property) == ATHENA_STATUS_SUCCESS &&
            property.node_index == will_node(&semantic, property_ids[index]) &&
            will_text(&semantic, property.name_id, names[index]));
    }
    {
        athena_will_change_t record;
        WILL_CHECK(athena_will_change_at(&semantic, 10u, 0, &record) == ATHENA_STATUS_INVALID_ARGUMENT);
        WILL_CHECK(athena_will_change_property_at(&semantic, 10u, 0,
            (athena_will_change_property_t*)&record) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_will_change_t record;
        WILL_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_WILL_CHANGE_1, 0u) == ATHENA_STATUS_SUCCESS);
        WILL_CHECK(athena_will_change(&semantic, will_node(&semantic, "transform"), &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_will_change_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        WILL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_WILL_CHANGE_1, &section) != 0u && section.count == 10u &&
            section.stride == sizeof(athena_will_change_t));
        saved = payload[section.offset + 10u];
        payload[section.offset + 10u] ^= 1u;
        WILL_CHECK(athena_will_change_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 10u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    WILL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    WILL_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    WILL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    WILL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    WILL_CHECK(stats.command_count == 9u && stats.batch_count == 9u && stats.draw_call_count == 9u);
    WILL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        WILL_CHECK(output != 0);
        WILL_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        WILL_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    WILL_CHECK(json != 0);
    WILL_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"records\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count) > 0);
    for (index = 0u; index < 10u; ++index)
    {
        athena_will_change_t record;
        WILL_CHECK(athena_will_change_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        WILL_CHECK(fprintf(json, "%s{\"node\":%u,\"first\":%u,\"count\":%u,\"flags\":%u}",
            index != 0u ? "," : "", record.node_index, record.first_property,
            record.property_count, record.flags) > 0);
    }
    WILL_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    WILL_CHECK(fclose(json) == 0);
    WILL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    WILL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Will Change: 10 records/property names, exact hints and pixels: success\n");
    return 0;
}
