#include "../../support/render_test.h"
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flexbox check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 65536u
ATHENA_STATIC_ASSERT(sizeof(athena_css3_flex_container_t) == 12u, "Flex container record ABI changed");

static uint16_t flex_node(const athena_semantic_image_t* semantic, const char* id)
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

int main(int argc, char** argv)
{
    struct expected { const char* id; uint8_t display, direction, wrap, justify, items, content, flags; };
    const struct expected values[] = {
        {"row",1,0,0,0,0,0,0}, {"row-reverse",1,1,0,0,0,0,0},
        {"column",1,2,0,0,0,0,0}, {"column-reverse",1,3,0,0,0,0,0},
        {"wrap",1,0,1,0,0,0,0}, {"wrap-reverse",1,0,2,0,0,0,0},
        {"justify-start",1,0,0,0,0,0,0}, {"justify-end",1,0,0,1,0,0,0},
        {"justify-center",1,0,0,2,0,0,0}, {"justify-between",1,0,0,3,0,0,0},
        {"justify-around",1,0,0,4,0,0,0}, {"justify-evenly",1,0,0,5,0,0,0},
        {"items-stretch",1,0,0,0,0,0,0}, {"items-start",1,0,0,0,1,0,0},
        {"items-end",1,0,0,0,2,0,0}, {"items-center",1,0,0,0,3,0,0},
        {"items-baseline",1,0,0,0,4,0,0}, {"content-stretch",1,0,1,0,0,0,0},
        {"content-start",1,0,1,0,0,1,0}, {"content-end",1,0,1,0,0,2,0},
        {"content-center",1,0,1,0,0,3,0}, {"content-between",1,0,1,0,0,4,0},
        {"content-around",1,0,1,0,0,5,0}, {"content-evenly",1,0,1,0,0,6,0},
        {"inline",2,0,0,0,0,0,1},
        {"inherit-parent",1,2,1,2,2,4,0}, {"inherit-values",1,2,1,2,2,4,0},
        {"initial-values",1,0,0,0,0,0,0}, {"unset-values",1,0,0,0,0,0,0},
        {"cascade",1,2,1,5,4,5,0}, {"display-inherit-parent",1,0,0,0,0,0,0},
        {"display-inherit",1,0,0,0,0,0,2}, {"invalid-values",1,1,1,2,3,3,0},
        {"normal-values",1,0,0,0,0,0,0}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[FLEX_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    FLEX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    FLEX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &section) != 0u);
        FLEX_CHECK(section.count == 34u && section.stride == 12u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_flex_container_t current, previous;
            FLEX_CHECK(athena_css3_flex_container_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                FLEX_CHECK(athena_css3_flex_container_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                FLEX_CHECK(previous.node_index < current.node_index);
            }
        }
        {
            athena_css3_flex_container_t out_of_range;
            FLEX_CHECK(athena_css3_flex_container_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (index = 0u; index < sizeof(values) / sizeof(values[0]); ++index)
    {
        athena_css3_flex_container_t record;
        const uint16_t node = flex_node(&semantic, values[index].id);
        FLEX_CHECK(node != ATHENA_INVALID_ID16);
        FLEX_CHECK(athena_css3_flex_container(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        FLEX_CHECK(record.node_index == node && record.declaration_index != ATHENA_INVALID_ID16 &&
            record.display == values[index].display && record.direction == values[index].direction &&
            record.wrap == values[index].wrap && record.justify_content == values[index].justify &&
            record.align_items == values[index].items && record.align_content == values[index].content &&
            record.flags == values[index].flags && record.reserved == 0u);
    }
    {
        athena_css3_flex_container_t record;
        FLEX_CHECK(athena_css3_flex_container(&semantic, flex_node(&semantic, "display-initial"), 0,
            &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        athena_package_section_t section;
        athena_css3_flex_container_t original, malformed, query;
        uint8_t* records;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.direction = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.flags = 0x80u;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.flags = ATHENA_CSS3_FLEX_CONTAINER_INHERIT | ATHENA_CSS3_FLEX_CONTAINER_INITIAL;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.declaration_index = ATHENA_INVALID_ID16;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_flex_container_t record;
        FLEX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_FLEXBOX_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        FLEX_CHECK(athena_css3_flex_container_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FLEX_CHECK(athena_css3_flex_container(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 flexbox: 34 sorted container records, values and cascade: success\n");
    return 0;
}
