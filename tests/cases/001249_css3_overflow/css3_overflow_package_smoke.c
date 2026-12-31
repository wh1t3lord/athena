#include "../../support/render_test.h"

#define PACKAGE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 overflow package check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PACKAGE_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct overflow_expected_t
{
    const char* id;
    uint8_t x;
    uint8_t y;
    uint8_t origin;
    uint8_t flags;
    int16_t margin;
    uint8_t text_start;
    uint8_t text_end;
} overflow_expected_t;

static const overflow_expected_t overflow_expected[] = {
    {"clip-basic", 4u, 4u, 0u, 0u, 0, 0u, 0u},
    {"clip-border", 4u, 4u, 1u, 0u, 80, 0u, 0u},
    {"clip-content", 4u, 4u, 2u, 0u, -32, 0u, 0u},
    {"axes", 4u, 0u, 0u, 0u, 0, 0u, 0u},
    {"logical", 0u, 4u, 0u, 0u, 0, 0u, 0u},
    {"scroll", 3u, 3u, 1u, 7u, 320, 0u, 0u},
    {"parent", 1u, 1u, 2u, 3u, 48, 1u, 1u},
    {"inherit", 1u, 1u, 2u, 3u, 48, 1u, 1u},
    {"text", 1u, 1u, 0u, 0u, 0, 1u, 1u},
    {"initial", 0u, 0u, 0u, 0u, 0, 0u, 0u},
    {"unset", 0u, 0u, 0u, 0u, 0, 0u, 0u},
    {"invalid", 1u, 1u, 1u, 2u, 0, 0u, 0u}
};

static uint16_t overflow_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int overflow_box(const athena_layout_image_t* layout, uint16_t node,
    float x, float y, float width, float height)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node)
        {
            const float dx = box.x - x, dy = box.y - y;
            const float dw = box.width - width, dh = box.height - height;
            return (dx < 0.001f && dx > -0.001f && dy < 0.001f && dy > -0.001f &&
                dw < 0.001f && dw > -0.001f && dh < 0.001f && dh > -0.001f);
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc < 2 || argc > 3) return 1;
    PACKAGE_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_OVERFLOW_3));
    PACKAGE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    PACKAGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        PACKAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_OVERFLOW_3, &section));
        PACKAGE_CHECK(section.count == 21u && section.stride == 14u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_overflow_t record, lookup;
            PACKAGE_CHECK(athena_css3_overflow_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            PACKAGE_CHECK(athena_css3_overflow(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            PACKAGE_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
        }
    }
    for (uint16_t index = 0u; index < sizeof(overflow_expected) / sizeof(overflow_expected[0]); ++index)
    {
        const overflow_expected_t* expected = overflow_expected + index;
        athena_css3_overflow_t record;
        const uint16_t node = overflow_id(&semantic, expected->id);
        PACKAGE_CHECK(node != ATHENA_INVALID_ID16);
        PACKAGE_CHECK(athena_css3_overflow(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        PACKAGE_CHECK(record.overflow_x == expected->x && record.overflow_y == expected->y &&
            record.clip_origin == expected->origin && record.flags == expected->flags &&
            record.clip_margin_q4 == expected->margin &&
            record.text_overflow_start == expected->text_start &&
            record.text_overflow_end == expected->text_end && record.reserved == 0u);
    }
    PACKAGE_CHECK(overflow_box(&frame.layout, overflow_id(&semantic, "scroll-child"),
        10.0f, 190.0f, 70.0f, 30.0f));
    {
        uint16_t ellipsis = 0u;
        for (uint16_t index = 0u; index < frame.commands.count; ++index)
        {
            athena_paint_command_t command;
            athena_layout_text_t text;
            athena_dom_node_t owner;
            memcpy(&command, frame.commands.data + (size_t)index * sizeof(command), sizeof(command));
            if (command.kind != ATHENA_PAINT_TEXT ||
                !athena_layout_text(&frame.layout, command.source_index, &text) ||
                !athena_dom_node(&semantic, text.node_index, &owner) ||
                owner.parent != overflow_id(&semantic, "text")) continue;
            PACKAGE_CHECK(command.flags == ATHENA_PAINT_COMMAND_TEXT_ELLIPSIS && command.reserved == 7u);
            ++ellipsis;
        }
        PACKAGE_CHECK(ellipsis == 1u);
    }
    {
        const uint16_t axes_node = overflow_id(&semantic, "axes");
        const uint16_t logical_node = overflow_id(&semantic, "logical");
        uint8_t axes_found = 0u, logical_found = 0u;
        for (uint16_t index = 0u; index < frame.clips.count; ++index)
        {
            athena_paint_clip_t clip;
            athena_layout_box_t box;
            PACKAGE_CHECK(athena_paint_clip(&frame, index, &clip));
            PACKAGE_CHECK(athena_layout_box(&frame.layout, clip.box_index, &box));
            if (box.node_index == axes_node)
            {
                PACKAGE_CHECK((clip.reserved & ATHENA_CSS3_OVERFLOW_CLIP_BOTH) ==
                    ATHENA_CSS3_OVERFLOW_CLIP_HORIZONTAL);
                axes_found = 1u;
            }
            if (box.node_index == logical_node)
            {
                PACKAGE_CHECK((clip.reserved & ATHENA_CSS3_OVERFLOW_CLIP_BOTH) ==
                    ATHENA_CSS3_OVERFLOW_CLIP_VERTICAL);
                logical_found = 1u;
            }
        }
        PACKAGE_CHECK(axes_found != 0u && logical_found != 0u);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_overflow_t record;
        PACKAGE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_OVERFLOW_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        PACKAGE_CHECK(athena_css3_overflow_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        PACKAGE_CHECK(athena_css3_overflow(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PACKAGE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(athena_test_render_allocate(&pixels, PACKAGE_BYTES, 64u));
    PACKAGE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PACKAGE_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS &&
        stats.command_count != 0u && stats.draw_call_count != 0u);
    PACKAGE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        PACKAGE_CHECK(output != 0);
        PACKAGE_CHECK(fwrite(pixels.data, 1u, PACKAGE_BYTES, output) == PACKAGE_BYTES);
        PACKAGE_CHECK(fclose(output) == 0);
    }
    PACKAGE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 overflow: package records, clip axes, ellipsis and two reads: success\n");
    return 0;
}
