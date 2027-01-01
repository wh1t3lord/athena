#include "../../support/render_test.h"
#include <stdio.h>

#define BORDER_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical borders check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_PACKAGE_CAPACITY 32768u
ATHENA_STATIC_ASSERT(sizeof(athena_css3_logical_border_t) == 16u, "Logical-border record ABI changed");

static uint16_t border_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_record(const athena_semantic_image_t* semantic, const char* id, uint8_t property,
    uint16_t value, uint32_t rgba, uint8_t kind, uint8_t writing, uint8_t direction,
    uint8_t source, uint8_t flags)
{
    athena_css3_logical_border_t record;
    const uint16_t node = border_node(semantic, id);
    BORDER_CHECK(node != ATHENA_INVALID_ID16);
    BORDER_CHECK(athena_css3_logical_border(semantic, node, property, 0, &record) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(record.node_index == node && record.property == property && record.value_q4 == value &&
        record.rgba == rgba && record.kind == kind && record.writing_mode == writing &&
        record.direction == direction && record.source == source && record.flags == flags &&
        record.declaration_index != ATHENA_INVALID_ID16);
    return 0;
}

static int check_pair(const athena_semantic_image_t* semantic, const char* id,
    const uint16_t block[2], const uint16_t inline_values[2], const uint8_t block_styles[2],
    const uint8_t inline_styles[2], uint32_t block_color, uint32_t inline_color,
    uint8_t block_source, uint8_t inline_source, uint8_t writing, uint8_t direction)
{
    for (uint8_t part = 0u; part < 2u; ++part)
    {
        if (check_record(semantic, id, part, block[part], 0u, 1u, writing, direction,
            block_source, 0u) != 0 ||
            check_record(semantic, id, (uint8_t)(part + 2u), inline_values[part], 0u, 1u,
                writing, direction, inline_source, 0u) != 0 ||
            check_record(semantic, id, (uint8_t)(part + 4u), block_styles[part], 0u, 4u,
                writing, direction, block_source, 0u) != 0 ||
            check_record(semantic, id, (uint8_t)(part + 6u), inline_styles[part], 0u, 4u,
                writing, direction, inline_source, 0u) != 0 ||
            check_record(semantic, id, (uint8_t)(part + 8u), 0u, block_color, 4u,
                writing, direction, block_source, 0u) != 0 ||
            check_record(semantic, id, (uint8_t)(part + 10u), 0u, inline_color, 4u,
                writing, direction, inline_source, 0u) != 0) return 1;
    }
    return 0;
}

static int check_width(const athena_semantic_image_t* semantic, const char* id,
    const uint16_t values[4])
{
    athena_css3_border_radius_t border;
    BORDER_CHECK(athena_css3_border_radius(semantic, border_node(semantic, id), 0, &border) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(memcmp(border.border_width_q4, values, sizeof(border.border_width_q4)) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[BORDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    BORDER_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    BORDER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_BORDERS_1, &section) != 0u);
        BORDER_CHECK(section.count == 101u && section.stride == 16u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_logical_border_t current, previous;
            BORDER_CHECK(athena_css3_logical_border_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                BORDER_CHECK(athena_css3_logical_border_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                BORDER_CHECK(previous.node_index < current.node_index ||
                    (previous.node_index == current.node_index && previous.property < current.property));
            }
        }
        {
            athena_css3_logical_border_t out_of_range;
            BORDER_CHECK(athena_css3_logical_border_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    {
        const uint16_t widths[4] = {16u, 32u, 48u, 64u};
        const uint8_t styles[4] = {2u, 3u, 4u, 5u};
        const uint32_t colors[4] = {0xFF0000FFu, 0x00FF00FFu, 0x0000FFFFu, 0xFFFF00FFu};
        for (index = 0u; index < 4u; ++index)
        {
            BORDER_CHECK(check_record(&semantic, "longhands", (uint8_t)index, widths[index], 0u,
                1u, 0u, 1u, 0xFFu, 0u) == 0);
            BORDER_CHECK(check_record(&semantic, "longhands", (uint8_t)(index + 4u), styles[index], 0u,
                4u, 0u, 1u, 0xFFu, 0u) == 0);
            BORDER_CHECK(check_record(&semantic, "longhands", (uint8_t)(index + 8u), 0u, colors[index],
                4u, 0u, 1u, 0xFFu, 0u) == 0);
        }
    }
    for (index = 0u; index < 4u; ++index)
    {
        BORDER_CHECK(check_record(&semantic, "groups", (uint8_t)index,
            (uint16_t)(80u + index * 16u), 0u, 1u, 0u, 1u, (uint8_t)(7u + index / 2u), 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "groups", (uint8_t)(index + 4u),
            (uint16_t)(6u + index), 0u, 4u, 0u, 1u, (uint8_t)(9u + index / 2u), 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "groups", (uint8_t)(index + 8u), 0u,
            (uint32_t)(0x11111111u * (index + 1u)) | 0xFFu, 4u, 0u, 1u,
            (uint8_t)(11u + index / 2u), 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "full", (uint8_t)index,
            (uint16_t)(96u + index * 16u), 0u, 1u, 0u, 1u, (uint8_t)(13u + index), 0u) == 0);
    }
    {
        const uint16_t block[2] = {32u, 32u};
        const uint16_t inline_values[2] = {64u, 64u};
        const uint16_t vertical_block[2] = {48u, 48u};
        const uint16_t vertical_inline[2] = {80u, 80u};
        const uint8_t block_styles[2] = {4u, 4u};
        const uint8_t inline_styles[2] = {3u, 3u};
        const uint8_t double_styles[2] = {5u, 5u};
        BORDER_CHECK(check_pair(&semantic, "full-groups", block, inline_values, block_styles,
            inline_styles, 0x123456FFu, 0x654321FFu, 17u, 18u, 0u, 1u) == 0);
        BORDER_CHECK(check_pair(&semantic, "vertical", vertical_block, vertical_inline,
            block_styles, double_styles, 0xFF0000FFu, 0x00FF00FFu, 17u, 18u, 2u, 2u) == 0);
    }
    for (index = 0u; index < 2u; ++index)
    {
        const char* id = index == 0u ? "parent" : "child";
        const uint8_t source = index == 0u ? 17u : 17u;
        BORDER_CHECK(check_record(&semantic, id, 0u, 96u, 0u, 1u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 1u, 96u, 0u, 1u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 2u, 144u, 0u, 1u, 0u, 1u, 0xFFu, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 4u, 4u, 0u, 4u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 5u, 4u, 0u, 4u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 7u, 3u, 0u, 4u, 0u, 1u, 0xFFu, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 8u, 0u, 0x102030FFu, 4u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 9u, 0u, 0x102030FFu, 4u, 0u, 1u, source, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, id, 11u, 0u, 0x405060FFu, 4u, 0u, 1u, 0xFFu, 0u) == 0);
    }
    for (index = 0u; index < 2u; ++index)
    {
        BORDER_CHECK(check_record(&semantic, "initial", (uint8_t)index, 48u, 0u, 1u, 0u, 1u, 17u, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "initial", (uint8_t)(index + 4u), 0u, 0u, 4u, 0u, 1u, 17u, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "initial", (uint8_t)(index + 8u), 0u, 0u, 4u, 0u, 1u, 17u, 1u) == 0);
        BORDER_CHECK(check_record(&semantic, "unset", (uint8_t)(index + 2u), 48u, 0u, 1u, 0u, 1u, 8u, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "unset", (uint8_t)(index + 6u), 0u, 0u, 4u, 0u, 1u, 10u, 0u) == 0);
        BORDER_CHECK(check_record(&semantic, "unset", (uint8_t)(index + 10u), 0u, 0u, 4u, 0u, 1u, 12u, 1u) == 0);
    }
    BORDER_CHECK(check_record(&semantic, "current", 8u, 0u, 0x123456FFu, 4u, 0u, 1u, 0xFFu, 1u) == 0);
    BORDER_CHECK(check_record(&semantic, "calc", 0u, 48u, 0u, 1u, 0u, 1u, 0xFFu, 0u) == 0);
    {
        athena_css3_logical_border_t missing;
        BORDER_CHECK(athena_css3_logical_border(&semantic, border_node(&semantic, "invalid"), 0u, 0,
            &missing) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        const uint16_t physical_after[4] = {160u, 0u, 0u, 0u};
        const uint16_t logical_after[4] = {64u, 0u, 0u, 0u};
        BORDER_CHECK(check_width(&semantic, "physical-after", physical_after) == 0);
        BORDER_CHECK(check_width(&semantic, "logical-after", logical_after) == 0);
        BORDER_CHECK(check_width(&semantic, "important", logical_after) == 0);
    }
    {
        athena_package_section_t section;
        athena_css3_logical_border_t original, malformed, query;
        uint8_t* records;
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_BORDERS_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.property = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        BORDER_CHECK(athena_css3_logical_border_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BORDER_CHECK(athena_css3_logical_border_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_logical_border_t record;
        BORDER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LOGICAL_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        BORDER_CHECK(athena_css3_logical_border_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BORDER_CHECK(athena_css3_logical_border(&semantic, 1u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 logical borders: 101 records, 24 properties, shorthands, RTL and cascade: success\n");
    return 0;
}
