#include "../../support/render_test.h"
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex items check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 65536u
ATHENA_STATIC_ASSERT(sizeof(athena_css3_flex_item_t) == 18u, "Flex item record ABI changed");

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
    struct expected {
        const char* id;
        int16_t order;
        uint16_t grow, shrink;
        int16_t length, percentage;
        uint8_t align, kind, flags, declaration;
    };
    const struct expected values[] = {
        {"default",0,0,256,0,0,0,0,0,0}, {"grow",0,640,256,0,0,0,0,0,1},
        {"shrink",0,0,128,0,0,0,0,0,1}, {"basis-length",0,0,256,640,0,0,1,0,1},
        {"basis-percent",0,0,256,0,400,0,2,0,1}, {"basis-calc",0,0,256,320,160,0,4,0,1},
        {"basis-content",0,0,256,0,0,0,3,0,1}, {"align-start",0,0,256,0,0,1,0,0,1},
        {"align-end",0,0,256,0,0,2,0,0,1}, {"align-center",0,0,256,0,0,3,0,0,1},
        {"align-baseline",0,0,256,0,0,4,0,0,1}, {"align-stretch",0,0,256,0,0,5,0,0,1},
        {"order-value",-2,0,256,0,0,0,0,0,1}, {"flex-single",0,512,256,0,0,0,2,1,1},
        {"flex-pair",0,512,128,0,0,0,2,1,1}, {"flex-full",0,512,128,480,0,0,1,1,1},
        {"flex-basis-first",0,512,256,640,0,0,1,1,1}, {"flex-none",0,0,0,0,0,0,0,1,1},
        {"flex-auto",0,256,256,0,0,0,0,1,1}, {"flex-content",0,256,256,0,0,0,3,1,1},
        {"flex-zeroes",0,0,0,0,0,0,1,1,1}, {"flex-inherit-parent",0,512,128,0,400,0,2,1,1},
        {"flex-inherit-child",0,512,128,0,400,0,2,3,1}, {"longhand-inherit-parent",0,768,64,480,0,2,1,0,1},
        {"longhand-inherit-child",0,768,64,480,0,2,1,2,1}, {"longhand-initial",0,0,256,0,0,0,0,4,1},
        {"longhand-unset",0,0,256,0,0,0,0,8,1}, {"invalid-values",0,384,128,320,0,3,1,0,1},
        {"order-inherit-parent",3,0,256,0,0,0,0,0,1}, {"order-inherit-child",3,0,256,0,0,0,0,2,1},
        {"order-initial",0,0,256,0,0,0,0,4,1}, {"cascade",0,768,256,0,0,3,2,0,1},
        {"flow-parent",0,0,256,0,0,0,0,0,0}, {"flow-inherit",0,0,256,0,0,0,0,0,0},
        {"flow-initial",0,0,256,0,0,0,0,0,0}, {"flow-unset",0,0,256,0,0,0,0,0,0},
        {"flow-cascade",0,0,256,0,0,0,0,0,0}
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
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &section) != 0u);
        FLEX_CHECK(section.count == 37u && section.stride == 18u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_flex_item_t current, previous;
            FLEX_CHECK(athena_css3_flex_item_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                FLEX_CHECK(athena_css3_flex_item_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                FLEX_CHECK(previous.node_index < current.node_index);
            }
        }
        {
            athena_css3_flex_item_t out_of_range;
            FLEX_CHECK(athena_css3_flex_item_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (index = 0u; index < sizeof(values) / sizeof(values[0]); ++index)
    {
        athena_css3_flex_item_t record;
        const uint16_t node = flex_node(&semantic, values[index].id);
        FLEX_CHECK(node != ATHENA_INVALID_ID16);
        FLEX_CHECK(athena_css3_flex_item(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        FLEX_CHECK(record.node_index == node && record.order == values[index].order &&
            record.grow_q8 == values[index].grow && record.shrink_q8 == values[index].shrink &&
            record.basis_length_q4 == values[index].length &&
            record.basis_percentage_q4 == values[index].percentage &&
            record.align_self == values[index].align && record.basis_kind == values[index].kind &&
            record.flags == values[index].flags && record.reserved == 0u &&
            (values[index].declaration != 0u ? record.declaration_index != ATHENA_INVALID_ID16 :
                record.declaration_index == ATHENA_INVALID_ID16));
    }
    {
        const char* ids[] = {"flow-parent", "flow-inherit", "flow-initial", "flow-unset", "flow-cascade"};
        const uint8_t directions[] = {2u, 2u, 0u, 0u, 2u};
        const uint8_t wraps[] = {1u, 1u, 0u, 0u, 1u};
        for (index = 0u; index < 5u; ++index)
        {
            athena_css3_flex_container_t record;
            FLEX_CHECK(athena_css3_flex_container(&semantic, flex_node(&semantic, ids[index]), 0,
                &record) == ATHENA_STATUS_SUCCESS);
            FLEX_CHECK(record.direction == directions[index] && record.wrap == wraps[index]);
        }
    }
    {
        athena_css3_flex_item_t record;
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "items"), 0, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        athena_package_section_t section;
        athena_css3_flex_item_t original, malformed, query;
        uint8_t* records;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.basis_kind = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_item_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.declaration_index = 0u;
        malformed.flags = ATHENA_CSS3_FLEX_ITEM_INHERIT | ATHENA_CSS3_FLEX_ITEM_INITIAL;
        memcpy(records, &malformed, sizeof(malformed));
        FLEX_CHECK(athena_css3_flex_item_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        FLEX_CHECK(athena_css3_flex_item_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_flex_item_t record;
        FLEX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_FLEXBOX_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        FLEX_CHECK(athena_css3_flex_item_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FLEX_CHECK(athena_css3_flex_item(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 flex items: 37 sorted records, shorthands, order and flex-flow: success\n");
    return 0;
}
