#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define RULE_CHECK(expression) \
    if (!(expression)) { printf("Multicol rule check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t rule_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint8_t rule_box(const athena_paint_frame_t* frame, uint16_t node,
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
    const char* ids[7] = {"d0","d1","d2","a0","a1","a2","a3"};
    const float rects[7][4] = {{20,20,145,50},{20,70,145,50},{185,20,145,50},
        {20,220,145,20},{20,240,145,40},{20,280,145,60},{185,220,145,80}};
    const uint16_t columns[7] = {0u,0u,1u,0u,0u,0u,1u};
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
    RULE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    RULE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    RULE_CHECK(frame.commands.count == 11u && frame.batches.count == 11u);
    for (index = 0u; index < 7u; ++index)
    {
        const uint16_t node = rule_node(&semantic, ids[index]);
        athena_multicol_item_t item;
        athena_layout_box_t box;
        RULE_CHECK(node != ATHENA_INVALID_ID16 && rule_box(&frame, node, &box) != 0u);
        RULE_CHECK(box.x == rects[index][0] && box.y == rects[index][1] &&
            box.width == rects[index][2] && box.height == rects[index][3]);
        RULE_CHECK(athena_multicol_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS &&
            item.node_index == node && item.column_index == columns[index]);
    }
    for (index = 0u; index < 2u; ++index)
    {
        athena_multicol_rule_t rule;
        const uint16_t node = rule_node(&semantic, index == 0u ? "definite" : "balanced");
        RULE_CHECK(athena_multicol_rule_at(&semantic, index, 0, &rule) == ATHENA_STATUS_SUCCESS &&
            rule.node_index == node && rule.x == (index == 0u ? 173.0f : 174.0f) &&
            rule.y == (index == 0u ? 20.0f : 220.0f) && rule.width == (index == 0u ? 4.0f : 2.0f) &&
            rule.height == (index == 0u ? 100.0f : 120.0f) &&
            rule.rgba == (index == 0u ? 0xFF0000FFu : 0x0000FFFFu) &&
            rule.style == ATHENA_MULTICOL_RULE_SOLID && rule.reserved == ATHENA_MULTICOL_RULE_ACTIVE);
    }
    {
        athena_multicol_rule_t rule;
        RULE_CHECK(athena_multicol_rule_at(&semantic, 2u, 0, &rule) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_multicol_rule_t rule;
        RULE_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_MULTICOL_RULES, 0u) == ATHENA_STATUS_SUCCESS);
        RULE_CHECK(athena_multicol_rule_at(&semantic, 0u, &extension, &rule) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_multicol_rule_t rule;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        RULE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_MULTICOL_RULES_1, &section) != 0u && section.count == 2u &&
            section.stride == sizeof(athena_multicol_rule_t));
        saved = payload[section.offset + 26u];
        payload[section.offset + 26u] ^= 2u;
        RULE_CHECK(athena_multicol_rule_at(&semantic, 0u, 0, &rule) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 26u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    RULE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    RULE_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    RULE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    RULE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    RULE_CHECK(stats.command_count == 11u && stats.batch_count == 11u && stats.draw_call_count == 11u);
    RULE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        RULE_CHECK(output != 0);
        RULE_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        RULE_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    RULE_CHECK(json != 0);
    RULE_CHECK(fprintf(json, "{\"commands\":%u,\"batches\":%u,\"draw_calls\":%u,\"rules\":[",
        stats.command_count, stats.batch_count, stats.draw_call_count) > 0);
    for (index = 0u; index < 2u; ++index)
    {
        athena_multicol_rule_t rule;
        RULE_CHECK(athena_multicol_rule_at(&semantic, index, 0, &rule) == ATHENA_STATUS_SUCCESS);
        RULE_CHECK(fprintf(json, "%s{\"x\":%.17g,\"y\":%.17g,\"width\":%.17g,\"height\":%.17g,\"rgba\":%u}",
            index != 0u ? "," : "", rule.x, rule.y, rule.width, rule.height, rule.rgba) > 0);
    }
    RULE_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    RULE_CHECK(fclose(json) == 0);
    RULE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    RULE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Multicol rules: 2 exact paint records, 7 item DOMRects, 11 draw calls: success\n");
    return 0;
}
