#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define VARIABLE_CHECK(expression) \
    if (!(expression)) { printf("Variables check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t variable_node(const athena_semantic_image_t* semantic, const char* id)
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

static uint8_t variable_text(const athena_semantic_image_t* semantic, uint16_t id,
    const char* expected)
{
    athena_text_view_t text;
    const size_t size = strlen(expected);
    return (uint8_t)(athena_semantic_string(semantic, id, &text) != 0u &&
        text.size == size && memcmp(text.data, expected, size) == 0);
}

static uint8_t variable_box(const athena_paint_frame_t* frame, uint16_t node,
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
    const char* ids[15] = {"direct","fallback","nested","cycle","missing","length","important",
        "case","inherit","initial","spaces","inherited-color","unset","dimension-fallback","inline"};
    const uint32_t colors[15] = {0x008000FFu,0x0000FFFFu,0xFF0000FFu,0xFFFF00FFu,0u,
        0x111111FFu,0x008000FFu,0xFF00FFFFu,0xABCDEFFFu,0x00FFFFFFu,0x008000FFu,
        0xFF0000FFu,0x0000FFFFu,0x111111FFu,0x800080FFu};
    const char* use_ids[17] = {"direct","fallback","nested","cycle","missing","length","length",
        "important","case","inherit","initial","spaces","inherited-color","unset",
        "dimension-fallback","dimension-fallback","inline"};
    const char* properties[17] = {"background-color","background-color","background-color",
        "background-color","background-color","width","height","background-color","background-color",
        "background-color","background-color","background-color","color","background-color","width",
        "height","background-color"};
    const char* values[17] = {"#008000","#0000ff","#ff0000","#ffff00","unset","48px","32px",
        "#008000","#ff00ff","#abcdef","#00ffff","#008000","unset","#0000ff","64px","24px","#800080"};
    const uint16_t use_flags[17] = {0x11u,0x18u,0x10u,0x1Cu,0x12u,0x10u,0x10u,0x10u,0x10u,
        0x11u,0x18u,0x11u,0x12u,0x11u,0x18u,0x18u,0x10u};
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
    VARIABLE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    VARIABLE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    VARIABLE_CHECK(frame.commands.count == 14u && frame.batches.count == 14u);
    for (index = 0u; index < 15u; ++index)
    {
        const uint16_t node = variable_node(&semantic, ids[index]);
        athena_layout_box_t box;
        uint16_t command_index;
        uint8_t found = 0u;
        VARIABLE_CHECK(node != ATHENA_INVALID_ID16 && variable_box(&frame, node, &box) != 0u);
        if (index == 5u) VARIABLE_CHECK(box.width == 48.0f && box.height == 32.0f);
        else if (index == 13u) VARIABLE_CHECK(box.width == 64.0f && box.height == 24.0f);
        else VARIABLE_CHECK(box.width == 40.0f && box.height == 30.0f);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            athena_layout_box_t command_box;
            VARIABLE_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            VARIABLE_CHECK(athena_layout_box(&frame.layout, command.box_index, &command_box) != 0u);
            if (command_box.node_index != node) continue;
            VARIABLE_CHECK(command.color == colors[index]);
            found = 1u;
            break;
        }
        VARIABLE_CHECK(found == (index != 4u ? 1u : 0u));
    }
    for (index = 0u; index < 17u; ++index)
    {
        athena_variable_use_t usage;
        VARIABLE_CHECK(athena_variable_use_at(&semantic, index, 0, &usage) == ATHENA_STATUS_SUCCESS);
        VARIABLE_CHECK(usage.node_index == variable_node(&semantic, use_ids[index]) &&
            usage.flags == use_flags[index]);
        VARIABLE_CHECK(variable_text(&semantic, usage.name_id, properties[index]));
        VARIABLE_CHECK(variable_text(&semantic, usage.value_id, values[index]));
    }
    {
        athena_variable_use_t usage;
        VARIABLE_CHECK(athena_variable_use_at(&semantic, 17u, 0, &usage) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    for (index = 0u; index < 29u; ++index)
    {
        athena_variable_t record;
        VARIABLE_CHECK(athena_variable_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_variable_t record;
        uint16_t name_id = 0u;
        VARIABLE_CHECK(athena_semantic_string_find(&semantic, athena_text_view_make("--paint", 7u),
            &name_id) != 0u);
        VARIABLE_CHECK(athena_variable(&semantic, variable_node(&semantic, "direct"), name_id, 0,
            &record) == ATHENA_STATUS_SUCCESS && variable_text(&semantic, record.value_id, "#008000") &&
            record.flags == ATHENA_VARIABLE_INHERITED);
        VARIABLE_CHECK(athena_semantic_string_find(&semantic, athena_text_view_make("--a", 3u),
            &name_id) != 0u);
        VARIABLE_CHECK(athena_variable(&semantic, variable_node(&semantic, "cycle"), name_id, 0,
            &record) == ATHENA_STATUS_SUCCESS && variable_text(&semantic, record.value_id, "unset") &&
            record.flags == (ATHENA_VARIABLE_INVALID | ATHENA_VARIABLE_CYCLE));
        VARIABLE_CHECK(athena_semantic_string_find(&semantic, athena_text_view_make("--alias", 7u),
            &name_id) != 0u);
        VARIABLE_CHECK(athena_variable(&semantic, variable_node(&semantic, "nested"), name_id, 0,
            &record) == ATHENA_STATUS_SUCCESS && variable_text(&semantic, record.value_id, "#ff0000"));
        VARIABLE_CHECK(athena_semantic_string_find(&semantic, athena_text_view_make("--paint", 7u),
            &name_id) != 0u);
        VARIABLE_CHECK(athena_variable(&semantic, variable_node(&semantic, "initial"), name_id, 0,
            &record) == ATHENA_STATUS_SUCCESS && record.flags == ATHENA_VARIABLE_INVALID);
    }
    {
        athena_text_view_t name, fallback;
        uint8_t has_fallback = 0u;
        VARIABLE_CHECK(athena_variable_parse(athena_text_view_make(
            " var(--missing, var(--paint, #0000ff)) ", 39u), &name, &fallback,
            &has_fallback) == ATHENA_STATUS_SUCCESS && has_fallback != 0u &&
            name.size == 9u && memcmp(name.data, "--missing", 9u) == 0 &&
            fallback.size == 21u && memcmp(fallback.data, "var(--paint, #0000ff)", 21u) == 0);
        VARIABLE_CHECK(athena_variable_parse(athena_text_view_make("var(--a,)", 9u),
            &name, &fallback, &has_fallback) == ATHENA_STATUS_SUCCESS && has_fallback != 0u &&
            fallback.size == 0u);
        VARIABLE_CHECK(athena_variable_parse(athena_text_view_make("var(--a) trailing", 17u),
            &name, &fallback, &has_fallback) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_variable_t record;
        athena_variable_use_t usage;
        VARIABLE_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_VARIABLES_1, 0u) == ATHENA_STATUS_SUCCESS);
        VARIABLE_CHECK(athena_variable_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        VARIABLE_CHECK(athena_variable_use_at(&semantic, 0u, &extension,
            &usage) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_variable_t record;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        VARIABLE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_VARIABLES_1, &section) != 0u && section.count == 29u &&
            section.stride == sizeof(athena_variable_t));
        saved = payload[section.offset + 10u];
        payload[section.offset + 10u] ^= 1u;
        VARIABLE_CHECK(athena_variable_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 10u] = saved;
    }
    config.clear_color = 0xFFFFFFFFu;
    VARIABLE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    VARIABLE_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    VARIABLE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    VARIABLE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    VARIABLE_CHECK(stats.command_count == 14u && stats.batch_count == 14u && stats.draw_call_count == 14u);
    VARIABLE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[3], "wb");
        VARIABLE_CHECK(output != 0);
        VARIABLE_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        VARIABLE_CHECK(fclose(output) == 0);
    }
    json = fopen(argv[2], "wb");
    VARIABLE_CHECK(json != 0);
    VARIABLE_CHECK(fwrite("{\"uses\":[", 1u, 9u, json) == 9u);
    for (index = 0u; index < 17u; ++index)
    {
        athena_variable_use_t usage;
        athena_text_view_t property, value;
        VARIABLE_CHECK(athena_variable_use_at(&semantic, index, 0, &usage) == ATHENA_STATUS_SUCCESS);
        VARIABLE_CHECK(athena_semantic_string(&semantic, usage.name_id, &property) != 0u &&
            athena_semantic_string(&semantic, usage.value_id, &value) != 0u);
        VARIABLE_CHECK(fprintf(json, "%s{\"node\":%u,\"property\":\"%.*s\",\"value\":\"%.*s\",\"flags\":%u}",
            index != 0u ? "," : "", usage.node_index, (int)property.size, property.data,
            (int)value.size, value.data, usage.flags) > 0);
    }
    VARIABLE_CHECK(fwrite("]}\n", 1u, 3u, json) == 3u);
    VARIABLE_CHECK(fclose(json) == 0);
    VARIABLE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    VARIABLE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Variables: 29 custom records, 17 resolved uses, exact colors and geometry: success\n");
    return 0;
}
