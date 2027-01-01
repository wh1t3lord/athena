#include "../../support/render_test.h"
#include <stdio.h>

#define EDGE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical edges check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_logical_edge_t) == 14u, "Logical-edge record ABI changed");
#define EDGE_PACKAGE_CAPACITY 32768u

static uint16_t edge_node(const athena_semantic_image_t* semantic, const char* id)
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
    int16_t value, int16_t percentage, uint8_t kind, uint8_t writing, uint8_t direction, uint8_t source)
{
    athena_css3_logical_edge_t record;
    const uint16_t node = edge_node(semantic, id);
    EDGE_CHECK(node != ATHENA_INVALID_ID16);
    EDGE_CHECK(athena_css3_logical_edge(semantic, node, property, 0, &record) == ATHENA_STATUS_SUCCESS);
    EDGE_CHECK(record.node_index == node && record.property == property && record.value_q4 == value &&
        record.percentage_q4 == percentage && record.kind == kind && record.writing_mode == writing &&
        record.direction == direction && record.source == source && record.reserved == 0u &&
        record.declaration_index != ATHENA_INVALID_ID16);
    return 0;
}

static int check_group(const athena_semantic_image_t* semantic, const char* id,
    const int16_t* values, uint8_t writing, uint8_t direction, uint8_t source)
{
    for (uint8_t property = 0u; property < 8u; ++property)
    {
        uint8_t actual_source = source;
        if (source != ATHENA_CSS3_LOGICAL_EDGE_LONGHAND && source != ATHENA_CSS3_LOGICAL_EDGE_INSET_ALL)
            actual_source = (uint8_t)(source + property / 2u);
        if (check_record(semantic, id, property, values[property], 0, 1u, writing, direction,
            actual_source) != 0) return 1;
    }
    return 0;
}

static int check_insets(const athena_semantic_image_t* semantic, const char* id,
    const int16_t* values, uint8_t writing, uint8_t source)
{
    for (uint8_t property = 8u; property < 12u; ++property)
    {
        const uint8_t actual_source = source == ATHENA_CSS3_LOGICAL_EDGE_INSET_BLOCK ?
            (property < 10u ? ATHENA_CSS3_LOGICAL_EDGE_INSET_BLOCK : ATHENA_CSS3_LOGICAL_EDGE_INSET_INLINE) : source;
        if (check_record(semantic, id, property, values[property - 8u], 0, 1u, writing,
            ATHENA_CSS2_DIRECTION_LTR, actual_source) != 0) return 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    const int16_t horizontal[] = {128, 192, 64, 96, 32, 64, 48, 80};
    const int16_t vertical[] = {96, 160, 32, 64, 48, 80, 16, 112};
    const int16_t rtl[] = {32, 128, 48, 144, 64, 96, 32, 80};
    const int16_t longhands[] = {16, 32, 48, 64, 80, 96, 112, 128};
    const int16_t positioned[] = {160, 320, 480, 640};
    const int16_t inset_longhands[] = {16, 32, 48, 64};
    const int16_t inset_shorthands[] = {80, 96, 112, 128};
    const int16_t inset_vertical[] = {16, 32, 48, 64};
    ATHENA_ALIGNAS(64) uint8_t bytes[EDGE_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    EDGE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    EDGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        EDGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_EDGES_1, &section) != 0u);
        EDGE_CHECK(section.count == 66u && section.stride == 14u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_logical_edge_t current, previous;
            EDGE_CHECK(athena_css3_logical_edge_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                EDGE_CHECK(athena_css3_logical_edge_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                EDGE_CHECK(previous.node_index < current.node_index ||
                    (previous.node_index == current.node_index && previous.property < current.property));
            }
        }
        {
            athena_css3_logical_edge_t out_of_range;
            EDGE_CHECK(athena_css3_logical_edge_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    EDGE_CHECK(check_group(&semantic, "horizontal", horizontal, 0u, ATHENA_CSS2_DIRECTION_LTR,
        ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_group(&semantic, "vertical", vertical, 2u, ATHENA_CSS2_DIRECTION_LTR,
        ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_group(&semantic, "rtl", rtl, 1u, ATHENA_CSS2_DIRECTION_RTL,
        ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_group(&semantic, "longhands", longhands, 0u, ATHENA_CSS2_DIRECTION_LTR,
        ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_insets(&semantic, "positioned", positioned, 0u, ATHENA_CSS3_LOGICAL_EDGE_INSET_ALL) == 0);
    EDGE_CHECK(check_insets(&semantic, "inset-longhands", inset_longhands, 0u, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_insets(&semantic, "inset-shorthands", inset_shorthands, 0u, ATHENA_CSS3_LOGICAL_EDGE_INSET_BLOCK) == 0);
    EDGE_CHECK(check_insets(&semantic, "inset-vertical", inset_vertical, 2u, ATHENA_CSS3_LOGICAL_EDGE_INSET_ALL) == 0);
    EDGE_CHECK(check_record(&semantic, "auto", 0, 0, 0, 0, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_record(&semantic, "auto", 2, 0, 0, 0, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_record(&semantic, "auto", 8, 0, 0, 0, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_record(&semantic, "auto", 10, 0, 0, 0, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_record(&semantic, "percent", 2, 0, 16, 2, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "percent", 3, 0, 48, 2, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "percent", 6, 0, 32, 2, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "percent", 7, 0, 64, 2, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "parent", 0, 112, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_record(&semantic, "parent", 1, 144, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_record(&semantic, "parent", 6, 32, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "parent", 7, 64, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "child", 0, 112, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_record(&semantic, "child", 1, 144, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_MARGIN_BLOCK) == 0);
    EDGE_CHECK(check_record(&semantic, "child", 6, 32, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "child", 7, 64, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_PADDING_INLINE) == 0);
    EDGE_CHECK(check_record(&semantic, "cascade", 2, 192, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    EDGE_CHECK(check_record(&semantic, "important", 2, 192, 0, 1, 0, ATHENA_CSS2_DIRECTION_LTR, ATHENA_CSS3_LOGICAL_EDGE_LONGHAND) == 0);
    for (index = 0u; index < frame.layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        EDGE_CHECK(athena_layout_box(&frame.layout, index, &box) != 0u);
        if (box.node_index == edge_node(&semantic, "horizontal"))
        {
            EDGE_CHECK(box.x == 4.0f && box.y == 8.0f && box.width == 72.0f && box.height == 38.0f &&
                box.margin[0] == 8.0f && box.margin[1] == 6.0f &&
                box.margin[2] == 12.0f && box.margin[3] == 4.0f);
        }
        if (box.node_index == edge_node(&semantic, "cascade"))
        {
            EDGE_CHECK(box.margin[3] == 20.0f);
        }
        if (box.node_index == edge_node(&semantic, "important"))
        {
            EDGE_CHECK(box.margin[3] == 12.0f);
        }
    }
    {
        athena_package_section_t section;
        athena_css3_logical_edge_t original, malformed, query;
        uint8_t* records;
        EDGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_EDGES_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.property = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        EDGE_CHECK(athena_css3_logical_edge_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        EDGE_CHECK(athena_css3_logical_edge_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_logical_edge_t record;
        EDGE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LOGICAL_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        EDGE_CHECK(athena_css3_logical_edge_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        EDGE_CHECK(athena_css3_logical_edge(&semantic, 1u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 logical edges: 66 records, 19 properties, shorthands, RTL and cascade: success\n");
    return 0;
}
