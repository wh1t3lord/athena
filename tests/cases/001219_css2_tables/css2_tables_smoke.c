#include "../../support/render_test.h"

#define TABLES_CHECK(expression) \
    if (!(expression)) { printf("CSS2 tables check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define TABLES_PACKAGE_CAPACITY 20480u
#define TABLES_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define TABLES_TARGET_COUNT 42u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_table_t) == 32u, "CSS2 table stride changed");

static const char* const target_ids[TABLES_TARGET_COUNT] = {
    "separate", "cap-bottom", "colgroup", "col", "footer", "row-footer", "empty", "footer-cell",
    "header", "row-header", "span-col", "header-cell", "body", "row-body", "span-row", "cell-b",
    "row-body-next", "cell-c", "cell-d", "collapsed", "cap-left", "collapsed-body", "collapsed-row-a",
    "c1a", "c1b", "collapsed-row-b", "c2a", "c2b", "fixed-right", "cap-right", "fixed-body",
    "fixed-row-a", "f1a", "f1b", "fixed-row-b", "f2a", "f2b", "top-auto", "cap-top", "top-body",
    "top-row", "top-cell"
};
static const uint8_t expected_display[TABLES_TARGET_COUNT] = {
    2u, 10u, 7u, 8u, 5u, 6u, 9u, 9u, 4u, 6u, 9u, 9u, 3u, 6u, 9u, 9u, 6u, 9u, 9u,
    1u, 10u, 3u, 6u, 9u, 9u, 6u, 9u, 9u, 2u, 10u, 3u, 6u, 9u, 9u, 6u, 9u, 9u,
    2u, 10u, 3u, 6u, 9u
};

static uint16_t tables_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t tables_box(const athena_paint_frame_t* frame, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(&frame->layout, index, &box) && box.node_index == node) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[TABLES_PACKAGE_CAPACITY];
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
    athena_config_t session;
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    TABLES_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_TABLE) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS) printf("CSS2 tables open status: %d\n", (int)open_status);
        TABLES_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    }
    TABLES_CHECK(package.read_calls == 2u);
    TABLES_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(semantic.nodes.count == 77u && semantic.rules.count == 24u &&
        frame.layout.boxes.count == 43u && frame.layout.texts.count == 20u &&
        frame.layout.glyphs.count == 20u && frame.commands.count == 132u &&
        frame.batches.count == 40u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        TABLES_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            TABLES_CHECK(requirements.required_features[index] == 0u);
            TABLES_CHECK(requirements.optional_features[index] == (index == 0u ? 16384u : 0u));
        }
    }
    {
        athena_package_section_t section;
        TABLES_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TABLE, &section) != 0u);
        TABLES_CHECK(section.count == TABLES_TARGET_COUNT && section.stride == 32u && section.version == 1u);
    }
    for (index = 0u; index < TABLES_TARGET_COUNT; ++index)
    {
        const uint16_t node = tables_node(&semantic, target_ids[index]);
        athena_css2_table_t value;
        TABLES_CHECK(node != ATHENA_INVALID_ID16);
        {
            const athena_status_t table_status = athena_css2_table(&semantic, node, &value);
            if (table_status != ATHENA_STATUS_SUCCESS)
                printf("CSS2 table %s node=%u status=%d\n", target_ids[index], (unsigned)node, (int)table_status);
            TABLES_CHECK(table_status == ATHENA_STATUS_SUCCESS);
        }
        {
            const uint8_t bordered = (uint8_t)(expected_display[index] == ATHENA_CSS2_TABLE_INLINE ||
                expected_display[index] == ATHENA_CSS2_TABLE_BLOCK ||
                expected_display[index] == ATHENA_CSS2_TABLE_CELL ||
                expected_display[index] == ATHENA_CSS2_TABLE_CAPTION);
            if (value.node_index != node || value.display != expected_display[index] ||
                value.flags != 0u || value.reserved != 0u ||
                value.border_width_q4 != (bordered != 0u ? 16u : 0u) ||
                value.border_color != (bordered != 0u ? 0x010203FFu : 0u) ||
                value.rowspan == 0u || value.colspan == 0u)
                printf("CSS2 table %s display=%u border=%u/%08X spans=%u/%u flags=%u reserved=%u\n",
                    target_ids[index], (unsigned)value.display, (unsigned)value.border_width_q4,
                    (unsigned)value.border_color, (unsigned)value.rowspan, (unsigned)value.colspan,
                    (unsigned)value.flags, (unsigned)value.reserved);
            TABLES_CHECK(value.node_index == node && value.display == expected_display[index] &&
                value.flags == 0u && value.reserved == 0u &&
                value.border_width_q4 == (bordered != 0u ? 16u : 0u) &&
                value.border_color == (bordered != 0u ? 0x010203FFu : 0u) &&
                value.rowspan != 0u && value.colspan != 0u);
        }
        if (index == 0u)
        {
            TABLES_CHECK(value.border_collapse == ATHENA_CSS2_TABLE_SEPARATE &&
                value.caption_side == ATHENA_CSS2_CAPTION_BOTTOM && value.empty_cells == ATHENA_CSS2_EMPTY_HIDE &&
                value.table_layout == ATHENA_CSS2_LAYOUT_AUTO && value.spacing_x_q4 == 64 && value.spacing_y_q4 == 32);
        }
        else if (index == 1u || index == 20u || index == 29u || index == 38u)
        {
            const uint8_t expected_side[4] = {1u, 2u, 3u, 0u};
            TABLES_CHECK(value.display == ATHENA_CSS2_TABLE_CAPTION &&
                value.caption_side == expected_side[index == 1u ? 0u : index == 20u ? 1u : index == 29u ? 2u : 3u]);
        }
        else if (index == 10u)
        {
            TABLES_CHECK(value.row == 2u && value.column == 1u && value.colspan == 2u && value.rowspan == 1u);
        }
        else if (index == 14u)
        {
            TABLES_CHECK(value.row == 3u && value.column == 1u && value.rowspan == 2u && value.colspan == 1u);
        }
        else if (index == 16u)
        {
            TABLES_CHECK(value.row == 4u && value.column == 0u && value.rowspan == 1u);
        }
        else if (index == 17u)
        {
            TABLES_CHECK(value.row == 4u && value.column == 2u && value.rowspan == 1u);
        }
        else if (index == 18u)
        {
            TABLES_CHECK(value.row == 4u && value.column == 3u && value.rowspan == 1u);
        }
        else if (index == 19u || index == 28u)
        {
            TABLES_CHECK(value.border_collapse == ATHENA_CSS2_TABLE_COLLAPSE ||
                value.border_collapse == ATHENA_CSS2_TABLE_SEPARATE);
            if (index == 19u)
            {
                TABLES_CHECK(value.display == ATHENA_CSS2_TABLE_INLINE &&
                    value.caption_side == ATHENA_CSS2_CAPTION_LEFT && value.table_layout == ATHENA_CSS2_LAYOUT_FIXED);
            }
            else
            {
                TABLES_CHECK(value.caption_side == ATHENA_CSS2_CAPTION_RIGHT &&
                    value.table_layout == ATHENA_CSS2_LAYOUT_FIXED && value.spacing_x_q4 == 80 && value.spacing_y_q4 == 16);
            }
        }
        else if (index == 37u)
        {
            TABLES_CHECK(value.caption_side == ATHENA_CSS2_CAPTION_TOP && value.table_layout == ATHENA_CSS2_LAYOUT_AUTO);
        }
    }
    {
        const char* const ids[] = {"separate", "collapsed", "fixed-right", "top-auto"};
        const float expected[4][4] = {
            {0.0f, 0.0f, 48.0f, 100.0f}, {0.0f, 100.0f, 310.0f, 38.0f},
            {0.0f, 138.0f, 210.0f, 41.0f}, {0.0f, 179.0f, 200.0f, 36.0f}
        };
        for (index = 0u; index < 4u; ++index)
        {
            athena_layout_box_t box;
            TABLES_CHECK(athena_layout_box(&frame.layout, tables_box(&frame,
                tables_node(&semantic, ids[index])), &box) != 0u);
            TABLES_CHECK(box.x == expected[index][0] && box.y == expected[index][1] &&
                box.width == expected[index][2] && box.height == expected[index][3]);
        }
    }
    {
        const char* const ids[] = {"cap-bottom", "cap-left", "cap-right", "cap-top"};
        const float expected[4][4] = {
            {1.0f, 84.0f, 46.0f, 16.0f}, {1.0f, 101.0f, 10.0f, 38.0f},
            {201.0f, 139.0f, 10.0f, 41.0f}, {1.0f, 180.0f, 198.0f, 16.0f}
        };
        for (index = 0u; index < 4u; ++index)
        {
            athena_layout_box_t box;
            TABLES_CHECK(athena_layout_box(&frame.layout, tables_box(&frame,
                tables_node(&semantic, ids[index])), &box) != 0u);
            TABLES_CHECK(box.x == expected[index][0] && box.y == expected[index][1] &&
                box.width == expected[index][2] && box.height == expected[index][3]);
        }
    }
    {
        const char* const ids[] = {"span-col", "span-row", "c1a", "f1a"};
        const float expected[4][4] = {
            {5.0f, 3.0f, 24.0f, 18.0f}, {5.0f, 23.0f, 10.0f, 38.0f},
            {11.0f, 100.0f, 149.0f, 18.0f}, {6.0f, 139.0f, 91.5f, 18.0f}
        };
        for (index = 0u; index < 4u; ++index)
        {
            athena_layout_box_t box;
            TABLES_CHECK(athena_layout_box(&frame.layout, tables_box(&frame,
                tables_node(&semantic, ids[index])), &box) != 0u);
            if (box.x != expected[index][0] || box.y != expected[index][1] ||
                box.width != expected[index][2] || box.height != expected[index][3])
                printf("CSS2 table box %s: %g %g %g %g\n", ids[index], box.x, box.y, box.width, box.height);
            TABLES_CHECK(box.x == expected[index][0] && box.y == expected[index][1] &&
                box.width == expected[index][2] && box.height == expected[index][3]);
        }
    }
    {
        const uint16_t empty_box = tables_box(&frame, tables_node(&semantic, "empty"));
        TABLES_CHECK(empty_box != ATHENA_INVALID_ID16);
        for (index = 0u; index < frame.commands.count; ++index)
        {
            athena_paint_command_t command;
            TABLES_CHECK(athena_paint_command(&frame, index, &command) != 0u);
            TABLES_CHECK(command.box_index != empty_box && command.color != 0x333435FFu);
        }
    }
    {
        athena_package_section_t section;
        athena_css2_table_t first;
        athena_css2_table_t original;
        athena_css2_table_t second;
        athena_css2_table_t query;
        uint8_t* records;
        TABLES_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TABLE, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.spacing_x_q4 = -1;
        memcpy(records, &first, sizeof(first));
        TABLES_CHECK(athena_css2_table(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        TABLES_CHECK(athena_css2_table(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TABLES_CHECK(athena_css2_table(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TABLES_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_test_render_allocate(&pixels, TABLES_PIXEL_BYTES, 64u));
    TABLES_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        TABLES_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(stats.command_count == 132u && stats.batch_count == 40u && stats.draw_call_count == 40u);
    TABLES_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        TABLES_CHECK(output != 0);
        TABLES_CHECK(fwrite(pixels.data, 1u, TABLES_PIXEL_BYTES, output) == TABLES_PIXEL_BYTES);
        TABLES_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    TABLES_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_TABLE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    TABLES_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_TABLE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TABLES_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 tables: display modes, spans, collapse/spacing, captions, empty-cells and fixed layout: success\n");
    return 0;
}
