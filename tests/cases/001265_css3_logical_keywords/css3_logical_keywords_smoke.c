#include "../../support/render_test.h"
#include <stdio.h>

#define KEYWORD_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical keywords check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define KEYWORD_PACKAGE_CAPACITY 32768u
ATHENA_STATIC_ASSERT(sizeof(athena_css3_logical_keyword_t) == 12u, "Logical-keyword record ABI changed");

static uint16_t keyword_node(const athena_semantic_image_t* semantic, const char* id)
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
    uint8_t physical, uint8_t writing, uint8_t direction)
{
    athena_css3_logical_keyword_t record;
    const uint16_t node = keyword_node(semantic, id);
    KEYWORD_CHECK(node != ATHENA_INVALID_ID16);
    KEYWORD_CHECK(athena_css3_logical_keyword(semantic, node, property, 0, &record) == ATHENA_STATUS_SUCCESS);
    if (!(record.node_index == node && record.property == property && record.kind == 1u &&
        record.specified_value == property && record.physical_value == physical &&
        record.writing_mode == writing && record.direction == direction && record.flags == 0u &&
        record.reserved == 0u && record.declaration_index != ATHENA_INVALID_ID16))
    {
        printf("CSS3 logical keyword mismatch %s property %u: physical=%u writing=%u direction=%u\n",
            id, (unsigned int)property, (unsigned int)record.physical_value,
            (unsigned int)record.writing_mode, (unsigned int)record.direction);
        return 1;
    }
    return 0;
}

static int check_caption(const athena_semantic_image_t* semantic, const char* id, uint8_t side)
{
    athena_css2_table_t record;
    KEYWORD_CHECK(athena_css2_table(semantic, keyword_node(semantic, id), &record) == ATHENA_STATUS_SUCCESS);
    KEYWORD_CHECK(record.caption_side == side);
    return 0;
}

int main(int argc, char** argv)
{
    struct expected { const char* id; uint8_t property; uint8_t physical; uint8_t writing; uint8_t direction; };
    const struct expected values[] = {
        {"float-start", 0u, 1u, 0u, 1u}, {"float-start", 2u, 1u, 0u, 1u}, {"float-start", 4u, 0u, 0u, 1u},
        {"float-end", 1u, 2u, 0u, 1u}, {"float-end", 3u, 2u, 0u, 1u}, {"float-end", 5u, 2u, 0u, 1u},
        {"rtl", 0u, 1u, 0u, 1u}, {"rtl", 3u, 2u, 0u, 1u}, {"rtl", 4u, 2u, 0u, 2u},
        {"vertical", 0u, 1u, 0u, 1u}, {"vertical", 3u, 2u, 0u, 1u}, {"vertical", 5u, 2u, 2u, 1u},
        {"vertical-rtl", 1u, 2u, 0u, 1u}, {"vertical-rtl", 2u, 1u, 0u, 1u}, {"vertical-rtl", 5u, 0u, 1u, 2u},
        {"physical-after", 0u, 1u, 0u, 1u}, {"physical-after", 2u, 1u, 0u, 1u}, {"physical-after", 4u, 0u, 0u, 1u},
        {"logical-after", 0u, 1u, 0u, 1u}, {"logical-after", 2u, 1u, 0u, 1u}, {"logical-after", 4u, 0u, 0u, 1u},
        {"important", 0u, 1u, 0u, 1u}, {"important", 2u, 1u, 0u, 1u}, {"important", 4u, 0u, 0u, 1u},
        {"caption-start-value", 6u, 2u, 0u, 1u}, {"caption-end-value", 7u, 3u, 0u, 1u},
        {"caption-vertical-value", 6u, 2u, 0u, 1u}, {"caption-vertical-rtl-value", 7u, 3u, 0u, 1u}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[KEYWORD_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    KEYWORD_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    KEYWORD_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        KEYWORD_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_KEYWORDS_1, &section) != 0u);
        KEYWORD_CHECK(section.count == 28u && section.stride == 12u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_logical_keyword_t current, previous;
            KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                KEYWORD_CHECK(previous.node_index < current.node_index ||
                    (previous.node_index == current.node_index && previous.property < current.property));
            }
        }
        {
            athena_css3_logical_keyword_t out_of_range;
            KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (index = 0u; index < sizeof(values) / sizeof(values[0]); ++index)
        KEYWORD_CHECK(check_record(&semantic, values[index].id, values[index].property,
            values[index].physical, values[index].writing, values[index].direction) == 0);
    KEYWORD_CHECK(check_caption(&semantic, "caption-start-value", 2u) == 0);
    KEYWORD_CHECK(check_caption(&semantic, "caption-end-value", 3u) == 0);
    KEYWORD_CHECK(check_caption(&semantic, "caption-vertical-value", 2u) == 0);
    KEYWORD_CHECK(check_caption(&semantic, "caption-vertical-rtl-value", 3u) == 0);
    for (index = 0u; index < frame.layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        KEYWORD_CHECK(athena_layout_box(&frame.layout, index, &box) != 0u);
        if (box.node_index == keyword_node(&semantic, "float-start") ||
            box.node_index == keyword_node(&semantic, "logical-after") ||
            box.node_index == keyword_node(&semantic, "important")) KEYWORD_CHECK(box.x == 0.0f);
        if (box.node_index == keyword_node(&semantic, "float-end") ||
            box.node_index == keyword_node(&semantic, "physical-after")) KEYWORD_CHECK(box.x == 600.0f);
    }
    {
        athena_package_section_t section;
        athena_css3_logical_keyword_t original, malformed, query;
        uint8_t* records;
        KEYWORD_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_KEYWORDS_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.property = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_logical_keyword_t record;
        KEYWORD_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LOGICAL_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        KEYWORD_CHECK(athena_css3_logical_keyword_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        KEYWORD_CHECK(athena_css3_logical_keyword(&semantic, 1u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 logical keywords: 28 records, containing-block mapping and cascade: success\n");
    return 0;
}
