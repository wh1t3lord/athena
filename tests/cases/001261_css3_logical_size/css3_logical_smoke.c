#include "../../support/render_test.h"
#include <stdio.h>

#define LOGICAL_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_logical_size_t) == 12u, "Logical-size record ABI changed");
#define LOGICAL_PACKAGE_CAPACITY 32768u

typedef struct logical_expectation_t
{
    const char* id;
    uint8_t property;
    int16_t value;
    int16_t percentage;
    uint8_t kind;
    uint8_t writing;
} logical_expectation_t;

typedef struct logical_box_expectation_t
{
    const char* id;
    float x, y, width, height;
} logical_box_expectation_t;

static uint16_t logical_node(const athena_semantic_image_t* semantic, const char* id)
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

static int check_box(const athena_paint_frame_t* frame,
    const athena_semantic_image_t* semantic, const logical_box_expectation_t* expected)
{
    const uint16_t node = logical_node(semantic, expected->id);
    LOGICAL_CHECK(node != ATHENA_INVALID_ID16);
    for (uint16_t index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        LOGICAL_CHECK(athena_layout_box(&frame->layout, index, &box) != 0u);
        if (box.node_index == node)
        {
            if (box.x != expected->x || box.y != expected->y || box.width != expected->width ||
                box.height != expected->height)
                printf("Logical box %s: expected %g %g %g %g, actual %g %g %g %g\n", expected->id,
                    expected->x, expected->y, expected->width, expected->height,
                    box.x, box.y, box.width, box.height);
            LOGICAL_CHECK(box.x == expected->x && box.y == expected->y &&
                box.width == expected->width && box.height == expected->height);
            return 0;
        }
    }
    return 1;
}

int main(int argc, char** argv)
{
    const logical_expectation_t expected[] = {
        {"horizontal", 0, 512, 0, 1, 0}, {"horizontal", 1, 1024, 0, 1, 0},
        {"minmax", 0, 640, 0, 1, 0}, {"minmax", 1, 1280, 0, 1, 0},
        {"minmax", 2, 384, 0, 1, 0}, {"minmax", 3, 1536, 0, 1, 0},
        {"minmax", 4, 512, 0, 1, 0}, {"minmax", 5, 1792, 0, 1, 0},
        {"important", 0, 256, 0, 1, 0}, {"important", 1, 512, 0, 1, 0},
        {"vertical", 0, 384, 0, 1, 2}, {"vertical", 1, 768, 0, 1, 2},
        {"percentage", 0, 256, 0, 3, 0}, {"percentage", 1, 0, 400, 2, 0},
        {"zero", 0, 16, 0, 1, 0}, {"zero", 1, 0, 0, 2, 0},
        {"parent", 0, 320, 0, 1, 0}, {"parent", 1, 1152, 0, 1, 0},
        {"parent", 3, 960, 0, 1, 0}, {"parent", 4, 448, 0, 1, 0},
        {"child", 0, 320, 0, 1, 0}, {"child", 1, 1152, 0, 1, 0},
        {"child", 3, 960, 0, 1, 0}, {"child", 4, 448, 0, 1, 0},
        {"cascade", 0, 256, 0, 1, 0}, {"cascade", 1, 768, 0, 1, 0}
    };
    const logical_box_expectation_t boxes[] = {
        {"horizontal", 0.0f, 0.0f, 64.0f, 32.0f},
        {"minmax", 0.0f, 32.0f, 96.0f, 32.0f},
        {"important", 0.0f, 64.0f, 32.0f, 16.0f},
        {"vertical", 0.0f, 116.0f, 24.0f, 48.0f},
        {"cascade", 0.0f, 100.0f, 80.0f, 16.0f}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[LOGICAL_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    LOGICAL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    LOGICAL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        LOGICAL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_SIZES_1, &section) != 0u);
        LOGICAL_CHECK(section.count == 26u && section.stride == 12u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_logical_size_t current, previous;
            LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, index, 0, &current) ==
                ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                LOGICAL_CHECK(previous.node_index < current.node_index ||
                    (previous.node_index == current.node_index && previous.property < current.property));
            }
        }
        {
            athena_css3_logical_size_t out_of_range;
            LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        athena_css3_logical_size_t record;
        const logical_expectation_t* item = expected + index;
        const uint16_t node = logical_node(&semantic, item->id);
        LOGICAL_CHECK(node != ATHENA_INVALID_ID16);
        LOGICAL_CHECK(athena_css3_logical_size(&semantic, node, item->property, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        LOGICAL_CHECK(record.node_index == node && record.property == item->property &&
            record.value_q4 == item->value && record.percentage_q4 == item->percentage &&
            record.kind == item->kind && record.writing_mode == item->writing &&
            record.declaration_index != ATHENA_INVALID_ID16 && record.reserved == 0u);
    }
    {
        athena_css3_logical_size_t record;
        LOGICAL_CHECK(athena_css3_logical_size(&semantic, logical_node(&semantic, "invalid"),
            ATHENA_CSS3_LOGICAL_BLOCK_SIZE, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        LOGICAL_CHECK(athena_css3_logical_size(&semantic, 1u, 0xFFu, 0, &record) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    for (index = 0u; index < sizeof(boxes) / sizeof(boxes[0]); ++index)
        LOGICAL_CHECK(check_box(&frame, &semantic, boxes + index) == 0);
    LOGICAL_CHECK(frame.layout.texts.count == 0u && frame.layout.glyphs.count == 0u &&
        frame.commands.count == 4u);
    {
        athena_package_section_t section;
        athena_css3_logical_size_t original, malformed, query;
        uint8_t* records;
        LOGICAL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_LOGICAL_SIZES_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.property = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, 0u, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_logical_size_t record;
        LOGICAL_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LOGICAL_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        LOGICAL_CHECK(athena_css3_logical_size_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        LOGICAL_CHECK(athena_css3_logical_size(&semantic, 1u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 logical sizes: 26 records, six properties, Writing Modes and cascade: success\n");
    return 0;
}
