#include "../../support/render_test.h"
#include <stdio.h>

#define RADIUS_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical radius check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define RADIUS_PACKAGE_CAPACITY 32768u
ATHENA_STATIC_ASSERT(sizeof(athena_css3_logical_radius_t) == 16u, "Logical-radius record ABI changed");

static uint16_t radius_node(const athena_semantic_image_t* semantic, const char* id)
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
    int16_t horizontal, int16_t vertical, int16_t horizontal_percent, int16_t vertical_percent,
    uint8_t flags, uint8_t writing, uint8_t direction)
{
    athena_css3_logical_radius_t record;
    const uint16_t node = radius_node(semantic, id);
    RADIUS_CHECK(node != ATHENA_INVALID_ID16);
    RADIUS_CHECK(athena_css3_logical_radius(semantic, node, property, 0, &record) == ATHENA_STATUS_SUCCESS);
    RADIUS_CHECK(record.node_index == node && record.property == property &&
        record.horizontal_q4 == horizontal && record.vertical_q4 == vertical &&
        record.horizontal_percentage_q4 == horizontal_percent &&
        record.vertical_percentage_q4 == vertical_percent && record.flags == flags &&
        record.writing_mode == writing && record.direction == direction &&
        record.declaration_index != ATHENA_INVALID_ID16);
    return 0;
}

static int check_physical(const athena_semantic_image_t* semantic, const char* id,
    const float horizontal[4], const float vertical[4])
{
    athena_css3_border_radius_t record;
    RADIUS_CHECK(athena_css3_border_radius(semantic, radius_node(semantic, id), 0, &record) ==
        ATHENA_STATUS_SUCCESS);
    RADIUS_CHECK(memcmp(record.horizontal, horizontal, sizeof(record.horizontal)) == 0 &&
        memcmp(record.vertical, vertical, sizeof(record.vertical)) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[RADIUS_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    RADIUS_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    RADIUS_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        RADIUS_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_RADII_1, &section) != 0u);
        RADIUS_CHECK(section.count == 16u && section.stride == 16u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_logical_radius_t current, previous;
            RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                RADIUS_CHECK(previous.node_index < current.node_index ||
                    (previous.node_index == current.node_index && previous.property < current.property));
            }
        }
        {
            athena_css3_logical_radius_t out_of_range;
            RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    RADIUS_CHECK(check_record(&semantic, "horizontal", 0u, 64, 64, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "horizontal", 1u, 96, 128, 0, 0, 4u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "horizontal", 2u, 0, 0, 160, 160, 3u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "horizontal", 3u, 64, 80, 0, 0, 4u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "vertical", 0u, 64, 96, 0, 0, 4u, 2u, 2u) == 0);
    RADIUS_CHECK(check_record(&semantic, "vertical", 1u, 128, 128, 0, 0, 0u, 2u, 2u) == 0);
    RADIUS_CHECK(check_record(&semantic, "vertical", 2u, 0, 0, 160, 320, 7u, 2u, 2u) == 0);
    RADIUS_CHECK(check_record(&semantic, "vertical", 3u, 80, 80, 0, 0, 0u, 2u, 2u) == 0);
    RADIUS_CHECK(check_record(&semantic, "parent", 0u, 128, 192, 0, 0, 4u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "child", 0u, 128, 192, 0, 0, 4u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "child", 1u, 0, 0, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "child", 2u, 0, 0, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "child", 3u, 80, 80, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "physical-after", 0u, 64, 64, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "logical-after", 0u, 64, 64, 0, 0, 0u, 0u, 1u) == 0);
    RADIUS_CHECK(check_record(&semantic, "important", 0u, 64, 64, 0, 0, 0u, 0u, 1u) == 0);
    {
        athena_css3_logical_radius_t missing;
        RADIUS_CHECK(athena_css3_logical_radius(&semantic, radius_node(&semantic, "invalid"), 0u, 0,
            &missing) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        const float horizontal[4] = {4.0f, 6.0f, 4.0f, 5.199999809265137f};
        const float vertical[4] = {4.0f, 8.0f, 5.0f, 3.5999999046325684f};
        RADIUS_CHECK(check_physical(&semantic, "horizontal", horizontal, vertical) == 0);
    }
    {
        const float horizontal[4] = {8.0f, 5.0f, 3.5999999046325684f, 4.0f};
        const float vertical[4] = {8.0f, 5.0f, 10.399999618530273f, 6.0f};
        RADIUS_CHECK(check_physical(&semantic, "vertical", horizontal, vertical) == 0);
    }
    {
        const float physical[4] = {12.0f, 0.0f, 0.0f, 0.0f};
        const float logical[4] = {4.0f, 0.0f, 0.0f, 0.0f};
        RADIUS_CHECK(check_physical(&semantic, "physical-after", logical, logical) == 0);
        RADIUS_CHECK(check_physical(&semantic, "logical-after", physical, physical) == 0);
        RADIUS_CHECK(check_physical(&semantic, "important", logical, logical) == 0);
    }
    {
        athena_package_section_t section;
        athena_css3_logical_radius_t original, malformed, query;
        uint8_t* records;
        RADIUS_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_RADII_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.flags = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_logical_radius_t record;
        RADIUS_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LOGICAL_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        RADIUS_CHECK(athena_css3_logical_radius_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        RADIUS_CHECK(athena_css3_logical_radius(&semantic, 1u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 logical radius: 16 records, four corners, percentages, cascade and physical mapping: success\n");
    return 0;
}
