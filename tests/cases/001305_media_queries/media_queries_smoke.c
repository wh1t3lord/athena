#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define MEDIA_CHECK(expression) \
    if (!(expression)) { printf("Media query check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t media_node(const athena_semantic_image_t* semantic, const char* id)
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
    const char* ids[15] = {"wide", "narrow", "portrait", "landscape", "ratio", "ratio-other",
        "retina", "standard", "not", "or", "only", "unknown", "nested", "height", "not-ratio"};
    const uint32_t colors[15] = {0x008000FFu,0x111111FFu,0x111111FFu,0x008000FFu,0xFF0000FFu,
        0x111111FFu,0x111111FFu,0x800080FFu,0xFF8000FFu,0x111111FFu,0xABCDEFFFu,
        0x111111FFu,0x111111FFu,0x00FF00FFu,0x222222FFu};
    const uint16_t groups[16] = {0u, 2u, 4u, 6u, 8u, 10u, 12u, 14u, 16u, 18u,
        21u, 23u, 25u, 27u, 29u, 31u};
    const uint16_t dimensions[12][2] = {{320,568},{360,800},{375,812},{390,844},{414,896},
        {768,1024},{1024,768},{1280,720},{1366,768},{1440,900},{1920,1080},{2560,1440}};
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
    FILE* json;
    uint16_t group;
    uint8_t environment;
    if (argc != 4) return 1;
    MEDIA_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    MEDIA_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (group = 0u; group < 17u; ++group)
    {
        athena_media_query_t record;
        MEDIA_CHECK(athena_media_query_at(&semantic, group, 0, &record) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_media_query_t first;
        athena_media_query_t second;
        MEDIA_CHECK(athena_media_query_at(&semantic, 9u, 0, &first) == ATHENA_STATUS_SUCCESS &&
            athena_media_query_at(&semantic, 10u, 0, &second) == ATHENA_STATUS_SUCCESS &&
            first.group_index == 18u && second.group_index == 18u &&
            first.media_type == ATHENA_MEDIA_TYPE_SCREEN && second.media_type == ATHENA_MEDIA_TYPE_PRINT);
        MEDIA_CHECK(athena_media_query_at(&semantic, 0u, 0, &first) == ATHENA_STATUS_SUCCESS &&
            first.min_width == 600u && first.max_width == 1000u && first.baked_width == 640u &&
            first.baked_height == 480u && first.baked_resolution_q8 == 256u &&
            (first.result & ATHENA_MEDIA_RESULT_MATCH) != 0u);
    }
    for (group = 0u; group < 15u; ++group)
    {
        const uint16_t node = media_node(&semantic, ids[group]);
        uint16_t command_index;
        uint8_t found = 0u;
        MEDIA_CHECK(node != ATHENA_INVALID_ID16);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            athena_layout_box_t box;
            MEDIA_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            MEDIA_CHECK(athena_layout_box(&frame.layout, command.box_index, &box) != 0u);
            if (box.node_index != node) continue;
            MEDIA_CHECK(command.color == colors[group]);
            found = 1u;
            break;
        }
        MEDIA_CHECK(found != 0u);
    }
    MEDIA_CHECK(frame.commands.count == 15u && frame.batches.count == 15u);
    json = fopen(argv[2], "wb");
    MEDIA_CHECK(json != 0);
    MEDIA_CHECK(fwrite("{\"environments\":[", 1u, 17u, json) == 17u);
    for (environment = 0u; environment < 14u; ++environment)
    {
        athena_media_environment_t current;
        current.width = environment < 12u ? dimensions[environment][0] : 640u;
        current.height = environment < 12u ? dimensions[environment][1] : 480u;
        current.resolution_q8 = environment == 13u ? 800u : 256u;
        current.media_type = environment == 13u ? ATHENA_MEDIA_TYPE_PRINT : ATHENA_MEDIA_TYPE_SCREEN;
        MEDIA_CHECK(fprintf(json, "%s{\"width\":%u,\"height\":%u,\"media_type\":%u,\"resolution_q8\":%u,\"matches\":[",
            environment != 0u ? "," : "", current.width, current.height,
            environment == 13u ? 2u : 1u, current.resolution_q8) > 0);
        for (group = 0u; group < 16u; ++group)
        {
            uint8_t matches = 0u;
            MEDIA_CHECK(athena_media_query_evaluate(&semantic, groups[group], &current, 0, &matches) == ATHENA_STATUS_SUCCESS);
            MEDIA_CHECK(fprintf(json, "%s%u", group != 0u ? "," : "", matches != 0u ? 1u : 0u) > 0);
        }
        MEDIA_CHECK(fwrite("]}", 1u, 2u, json) == 2u);
    }
    MEDIA_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    MEDIA_CHECK(fclose(json) == 0);
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        uint8_t matches = 0u;
        athena_media_environment_t current = {640u, 480u, 256u, ATHENA_MEDIA_TYPE_SCREEN};
        MEDIA_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_MEDIA_QUERIES_3, 0u) == ATHENA_STATUS_SUCCESS);
        MEDIA_CHECK(athena_media_query_evaluate(&semantic, 0u, &current, &extension,
            &matches) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_media_query_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        MEDIA_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_MEDIA_QUERY_3, &section) != 0u && section.count == 17u &&
            section.stride == sizeof(athena_media_query_t));
        saved = payload[section.offset + 30u];
        payload[section.offset + 30u] ^= 1u;
        MEDIA_CHECK(athena_media_query_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 30u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    MEDIA_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    MEDIA_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    MEDIA_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    MEDIA_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    MEDIA_CHECK(stats.command_count == 15u && stats.batch_count == 15u && stats.draw_call_count == 15u);
    MEDIA_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        MEDIA_CHECK(output != 0);
        MEDIA_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        MEDIA_CHECK(fclose(output) == 0);
    }
    MEDIA_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    MEDIA_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Media Queries: 16 groups, 17 branches, 14 environments, exact baked colors: success\n");
    return 0;
}
