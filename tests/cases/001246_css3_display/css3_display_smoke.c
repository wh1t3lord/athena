#include "../../support/render_test.h"

#define DISPLAY_CHECK(expression) \
    if (!(expression)) { printf("CSS3 display check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define DISPLAY_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 1600u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_display_t) == 12u, "Display3 record stride changed");

typedef struct display_expectation_t
{
    const char* id;
    uint8_t outer;
    uint8_t inner;
    uint8_t flags;
    uint8_t visibility;
    int16_t order;
    uint8_t internal;
} display_expectation_t;

static const display_expectation_t expectations[] = {
    {"outer-block", 0u, 0u, 0u, 0u, 0, 0u},
    {"outer-inline", 1u, 0u, 0u, 0u, 0, 0u},
    {"run-in", 2u, 0u, 0u, 0u, 0, 0u},
    {"flow-root", 0u, 1u, 0u, 0u, 0, 0u},
    {"inline-root", 1u, 1u, 0u, 0u, 0, 0u},
    {"legacy-inline-block", 1u, 1u, 0u, 0u, 0, 0u},
    {"table", 0u, 2u, 0u, 0u, 0, 0u},
    {"inline-table", 1u, 2u, 0u, 0u, 0, 0u},
    {"flex", 0u, 3u, 0u, 0u, 0, 0u},
    {"inline-flex", 1u, 3u, 0u, 0u, 0, 0u},
    {"grid", 0u, 4u, 0u, 0u, 0, 0u},
    {"inline-grid", 1u, 4u, 0u, 0u, 0, 0u},
    {"ruby", 0u, 5u, 0u, 0u, 0, 0u},
    {"list-item", 0u, 0u, 1u, 0u, 0, 0u},
    {"list-full", 1u, 1u, 1u, 0u, 0, 0u},
    {"contents", 0u, 0u, 4u, 0u, 0, 0u},
    {"contents-child", 1u, 0u, 0u, 0u, 0, 0u},
    {"none", 0u, 0u, 2u, 0u, 0, 0u},
    {"none-child", 1u, 0u, 0u, 0u, 0, 0u},
    {"hidden-parent", 0u, 0u, 0u, 1u, 0, 0u},
    {"visible-child", 1u, 0u, 0u, 0u, 0, 0u},
    {"inherited-child", 1u, 0u, 0u, 1u, 0, 0u},
    {"collapse", 0u, 0u, 0u, 2u, 0, 0u},
    {"visibility-initial", 0u, 0u, 0u, 0u, 0, 0u},
    {"visibility-unset", 0u, 0u, 0u, 1u, 0, 0u},
    {"order-min", 0u, 0u, 0u, 0u, (-32767 - 1), 0u},
    {"order-max", 0u, 0u, 0u, 0u, 32767, 0u},
    {"order-inherit", 0u, 0u, 0u, 0u, -17, 0u},
    {"initial-display", 1u, 0u, 0u, 0u, 0, 0u},
    {"unset-display", 1u, 0u, 0u, 0u, 0, 0u},
    {"inherit-display", 0u, 1u, 0u, 0u, 0, 0u},
    {"priority", 1u, 0u, 0u, 0u, 0, 0u},
    {"important", 0u, 0u, 0u, 0u, 0, 0u},
    {"invalid", 0u, 0u, 0u, 0u, 7, 0u},
    {"invalid-low", 0u, 0u, 0u, 0u, 5, 0u},
    {"invalid-high", 0u, 0u, 0u, 0u, -5, 0u},
    {"invalid-list", 1u, 0u, 0u, 0u, 0, 0u},
    {"invalid-suppression", 1u, 0u, 0u, 0u, 0, 0u},
    {"invalid-internal", 1u, 0u, 0u, 0u, 0, 0u},
    {"table-row-group", 0u, 0u, 8u, 0u, 0, 1u},
    {"table-header-group", 0u, 0u, 8u, 0u, 0, 2u},
    {"table-footer-group", 0u, 0u, 8u, 0u, 0, 3u},
    {"table-row", 0u, 0u, 8u, 0u, 0, 4u},
    {"table-column-group", 0u, 0u, 8u, 0u, 0, 5u},
    {"table-column", 0u, 0u, 8u, 0u, 0, 6u},
    {"table-cell", 0u, 0u, 8u, 0u, 0, 7u},
    {"table-caption", 0u, 0u, 8u, 0u, 0, 8u},
    {"ruby-base", 0u, 0u, 8u, 0u, 0, 9u},
    {"ruby-text", 0u, 0u, 8u, 0u, 0, 10u},
    {"ruby-base-container", 0u, 0u, 8u, 0u, 0, 11u},
    {"ruby-text-container", 0u, 0u, 8u, 0u, 0, 12u}
};

static uint16_t display_id(const athena_semantic_image_t* semantic, const char* id)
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

static uint16_t display_box(const athena_layout_image_t* layout, uint16_t node)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint8_t display_box_commands(const athena_paint_frame_t* frame, uint16_t box_index)
{
    if (box_index == ATHENA_INVALID_ID16) return 0u;
    for (uint16_t index = 0u; index < frame->commands.count; ++index)
    {
        athena_paint_command_t command;
        if (athena_paint_command(frame, index, &command) && command.box_index == box_index) return 1u;
    }
    return 0u;
}

static uint8_t display_text_commands(const athena_paint_frame_t* frame,
    const athena_semantic_image_t* semantic, uint16_t owner)
{
    for (uint16_t text_index = 0u; text_index < frame->layout.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_dom_node_t node;
        if (!athena_layout_text(&frame->layout, text_index, &text) ||
            !athena_dom_node(semantic, text.node_index, &node) || node.parent != owner) continue;
        for (uint16_t command_index = 0u; command_index < frame->commands.count; ++command_index)
        {
            athena_paint_command_t command;
            if (athena_paint_command(frame, command_index, &command) &&
                command.source_index == text_index) return 1u;
        }
    }
    return 0u;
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
    DISPLAY_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_DISPLAY_3));
    DISPLAY_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    DISPLAY_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        DISPLAY_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_DISPLAY_3, &section));
        DISPLAY_CHECK(section.count == 61u && section.stride == 12u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_display_t record, lookup;
            DISPLAY_CHECK(athena_css3_display_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            DISPLAY_CHECK(athena_css3_display(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            DISPLAY_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
            if (index != 0u)
            {
                athena_css3_display_t previous;
                DISPLAY_CHECK(athena_css3_display_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                DISPLAY_CHECK(previous.node_index < record.node_index);
            }
        }
        {
            athena_css3_display_t out_of_range;
            DISPLAY_CHECK(athena_css3_display_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const display_expectation_t expected = expectations[index];
        const uint16_t node = display_id(&semantic, expected.id);
        athena_css3_display_t record;
        DISPLAY_CHECK(node != ATHENA_INVALID_ID16);
        DISPLAY_CHECK(athena_css3_display(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        DISPLAY_CHECK(record.outer == expected.outer && record.inner == expected.inner &&
            record.flags == expected.flags && record.visibility == expected.visibility &&
            record.order == expected.order && record.internal == expected.internal && record.reserved == 0u);
    }
    {
        const uint16_t contents = display_id(&semantic, "contents");
        const uint16_t contents_child = display_id(&semantic, "contents-child");
        const uint16_t none = display_id(&semantic, "none");
        const uint16_t none_child = display_id(&semantic, "none-child");
        const uint16_t hidden = display_id(&semantic, "hidden-parent");
        const uint16_t visible = display_id(&semantic, "visible-child");
        const uint16_t inherited = display_id(&semantic, "inherited-child");
        DISPLAY_CHECK(display_box(&frame.layout, contents) == ATHENA_INVALID_ID16);
        DISPLAY_CHECK(display_box(&frame.layout, contents_child) != ATHENA_INVALID_ID16);
        DISPLAY_CHECK(display_box(&frame.layout, none) == ATHENA_INVALID_ID16);
        DISPLAY_CHECK(display_box(&frame.layout, none_child) == ATHENA_INVALID_ID16);
        DISPLAY_CHECK(display_text_commands(&frame, &semantic, contents_child) != 0u);
        DISPLAY_CHECK(display_text_commands(&frame, &semantic, none_child) == 0u);
        DISPLAY_CHECK(!display_box_commands(&frame, display_box(&frame.layout, hidden)));
        DISPLAY_CHECK(display_text_commands(&frame, &semantic, visible) != 0u);
        DISPLAY_CHECK(display_text_commands(&frame, &semantic, inherited) == 0u);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_display_t record;
        DISPLAY_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_DISPLAY_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DISPLAY_CHECK(athena_css3_display(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_display_t original, malformed, query;
        uint8_t* records;
        DISPLAY_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_DISPLAY_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.flags = 0x80u;
        memcpy(records, &malformed, sizeof(malformed));
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.flags = ATHENA_CSS3_DISPLAY_NONE;
        malformed.outer = ATHENA_CSS3_OUTER_INLINE;
        memcpy(records, &malformed, sizeof(malformed));
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.internal = ATHENA_CSS3_INTERNAL_ROW;
        memcpy(records, &malformed, sizeof(malformed));
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.reserved = 1u;
        memcpy(records, &malformed, sizeof(malformed));
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    DISPLAY_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_test_render_allocate(&pixels, DISPLAY_PIXEL_BYTES, 64u));
    DISPLAY_CHECK(athena_render_target_init(&target, 640u, 1600u, pixels.data,
        DISPLAY_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(stats.command_count == 82u && stats.batch_count == 80u && stats.draw_call_count == 80u);
    {
        athena_layout_box_t box;
        const uint16_t box_index = display_box(&frame.layout, display_id(&semantic, "hidden-parent"));
        DISPLAY_CHECK(athena_layout_box(&frame.layout, box_index, &box));
        DISPLAY_CHECK(athena_test_render_pixel(&target, (uint16_t)(box.x + box.width - 2.0f),
            (uint16_t)(box.y + 2.0f), 0xFFFFFFFFu));
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        DISPLAY_CHECK(output != 0);
        DISPLAY_CHECK(fwrite(pixels.data, 1u, DISPLAY_PIXEL_BYTES, output) == DISPLAY_PIXEL_BYTES);
        DISPLAY_CHECK(fclose(output) == 0);
    }
    DISPLAY_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 display: outer/inner, suppression, visibility, order and pixels: success\n");
    return 0;
}
