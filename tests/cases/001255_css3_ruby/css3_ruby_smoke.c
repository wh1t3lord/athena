#include "../../support/render_test.h"
#include <stdio.h>

#define RUBY_CHECK(expression) \
    if (!(expression)) { printf("CSS3 ruby check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_ruby_t) == 20u, "Ruby record ABI changed");
#define RUBY_PACKAGE_CAPACITY 65536u

typedef struct ruby_box_expectation_t
{
    const char* id;
    float x, y, width, height;
} ruby_box_expectation_t;

static uint16_t ruby_node(const athena_semantic_image_t* semantic, const char* id)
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
    const athena_semantic_image_t* semantic, const ruby_box_expectation_t* expected)
{
    const uint16_t node = ruby_node(semantic, expected->id);
    RUBY_CHECK(node != ATHENA_INVALID_ID16);
    for (uint16_t index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        RUBY_CHECK(athena_layout_box(&frame->layout, index, &box) != 0u);
        if (box.node_index == node)
        {
            if (box.x != expected->x || box.y != expected->y || box.width != expected->width ||
                box.height != expected->height)
                printf("Ruby box %s: expected %g %g %g %g, actual %g %g %g %g\n", expected->id,
                    expected->x, expected->y, expected->width, expected->height,
                    box.x, box.y, box.width, box.height);
            RUBY_CHECK(box.x == expected->x && box.y == expected->y &&
                box.width == expected->width && box.height == expected->height);
            return 0;
        }
    }
    return 1;
}

int main(int argc, char** argv)
{
    const ruby_box_expectation_t boxes[] = {
        {"over", 0.0f, 16.0f, 80.0f, 16.0f}, {"over-b", 0.0f, 16.0f, 80.0f, 16.0f},
        {"over-t", 0.0f, 0.0f, 80.0f, 16.0f}, {"under", 80.0f, 16.0f, 80.0f, 16.0f},
        {"under-b", 80.0f, 16.0f, 80.0f, 16.0f}, {"under-t", 80.0f, 32.0f, 80.0f, 16.0f},
        {"start", 160.0f, 16.0f, 32.0f, 16.0f}, {"start-b0", 160.0f, 16.0f, 16.0f, 16.0f},
        {"start-t0", 160.0f, 0.0f, 16.0f, 16.0f}, {"start-b1", 176.0f, 16.0f, 16.0f, 16.0f},
        {"start-t1", 176.0f, 0.0f, 16.0f, 16.0f}, {"center", 192.0f, 16.0f, 32.0f, 16.0f},
        {"center-b0", 192.0f, 16.0f, 16.0f, 16.0f}, {"center-t0", 192.0f, 0.0f, 16.0f, 16.0f},
        {"center-b1", 208.0f, 16.0f, 16.0f, 16.0f}, {"center-t1", 208.0f, 0.0f, 16.0f, 16.0f},
        {"between", 224.0f, 16.0f, 32.0f, 16.0f}, {"between-b0", 224.0f, 16.0f, 16.0f, 16.0f},
        {"between-t0", 224.0f, 0.0f, 16.0f, 16.0f}, {"between-b1", 240.0f, 16.0f, 16.0f, 16.0f},
        {"between-t1", 240.0f, 0.0f, 16.0f, 16.0f}, {"around", 256.0f, 16.0f, 32.0f, 16.0f},
        {"around-b0", 256.0f, 16.0f, 16.0f, 16.0f}, {"around-t0", 256.0f, 0.0f, 16.0f, 16.0f},
        {"around-b1", 272.0f, 16.0f, 16.0f, 16.0f}, {"around-t1", 272.0f, 0.0f, 16.0f, 16.0f},
        {"inter", 288.0f, 16.0f, 96.0f, 16.0f}, {"inter-b", 288.0f, 16.0f, 64.0f, 16.0f},
        {"inter-t", 352.0f, 16.0f, 32.0f, 16.0f}, {"merge", 384.0f, 16.0f, 32.0f, 16.0f},
        {"merge-b0", 384.0f, 16.0f, 16.0f, 16.0f}, {"merge-t0", 384.0f, 0.0f, 16.0f, 16.0f},
        {"merge-b1", 400.0f, 16.0f, 16.0f, 16.0f}, {"merge-t1", 400.0f, 0.0f, 16.0f, 16.0f},
        {"auto", 416.0f, 16.0f, 32.0f, 16.0f}, {"auto-b", 416.0f, 16.0f, 32.0f, 16.0f},
        {"auto-t", 416.0f, 0.0f, 32.0f, 16.0f}, {"span", 448.0f, 16.0f, 32.0f, 16.0f},
        {"span-b0", 448.0f, 16.0f, 16.0f, 16.0f}, {"span-b1", 464.0f, 16.0f, 16.0f, 16.0f},
        {"span-t", 448.0f, 0.0f, 32.0f, 16.0f}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[RUBY_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    RUBY_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    RUBY_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        RUBY_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_RUBY_1, &section) != 0u);
        RUBY_CHECK(section.count == 43u && section.stride == 20u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_ruby_t current, previous;
            RUBY_CHECK(athena_css3_ruby_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                RUBY_CHECK(athena_css3_ruby_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                RUBY_CHECK(previous.node_index < current.node_index);
            }
        }
        {
            athena_css3_ruby_t out_of_range;
            RUBY_CHECK(athena_css3_ruby_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    {
        athena_css3_ruby_t record;
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "over-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.role == ATHENA_CSS3_RUBY_TEXT && record.position == 1u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "under-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.position == 2u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "inter-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.position == 8u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "start"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.align == 0u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "center"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.align == 1u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "between"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.align == 2u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "around"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.align == 3u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "merge"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.merge == 1u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "auto"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.merge == 2u);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "span-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.span == 2u &&
            record.span_declaration != ATHENA_INVALID_ID16);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "auto-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.overhang == ATHENA_CSS3_RUBY_OVERHANG_SPACES &&
            record.overhang_declaration != ATHENA_INVALID_ID16);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "span-b0"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.role == ATHENA_CSS3_RUBY_BASE);
        RUBY_CHECK(athena_css3_ruby(&semantic, ruby_node(&semantic, "span-t"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.role == ATHENA_CSS3_RUBY_TEXT);
        RUBY_CHECK(athena_css3_ruby(&semantic, 1u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    for (index = 0u; index < sizeof(boxes) / sizeof(boxes[0]); ++index)
        RUBY_CHECK(check_box(&frame, &semantic, &boxes[index]) == 0);
    RUBY_CHECK(frame.layout.texts.count == 31u && frame.layout.glyphs.count == 51u);
    {
        athena_package_section_t section;
        athena_css3_ruby_t original, malformed, query;
        uint8_t* records;
        RUBY_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_RUBY_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.position = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        RUBY_CHECK(athena_css3_ruby_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        RUBY_CHECK(athena_css3_ruby_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_ruby_t record;
        RUBY_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_RUBY_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        RUBY_CHECK(athena_css3_ruby_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        RUBY_CHECK(athena_css3_ruby(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 ruby: 43 records, pairing, positions, alignment and spans: success\n");
    return 0;
}
