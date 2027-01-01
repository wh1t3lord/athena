#include "../../support/render_test.h"
#include <stdio.h>

#define WRITING_CHECK(expression) \
    if (!(expression)) { printf("CSS3 writing check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_writing_mode_t) == 16u, "Writing3 record ABI changed");

typedef struct writing_expectation_t
{
    const char* id;
    uint8_t mode, orientation, combine, glyph, direction, bidi;
} writing_expectation_t;

typedef struct writing_box_expectation_t
{
    const char* id;
    float x, y, width, height;
} writing_box_expectation_t;

static const writing_expectation_t expectations[] = {
    {"lr", 2u, 0u, 0u, 0u, 1u, 3u},
    {"rl", 1u, 1u, 1u, 0u, 1u, 2u},
    {"lr0", 2u, 0u, 0u, 0u, 1u, 0u},
    {"lr1", 2u, 2u, 0u, 0u, 1u, 1u},
    {"lr2", 2u, 1u, 0u, 0u, 1u, 0u},
    {"rl0", 1u, 0u, 1u, 1u, 1u, 0u},
    {"rl1", 1u, 2u, 0u, 0u, 2u, 4u},
    {"rl2", 1u, 1u, 0u, 2u, 1u, 5u}
};
static const writing_box_expectation_t boxes[] = {
    {"lr", 0.0f, 0.0f, 48.0f, 96.0f}, {"lr0", 0.0f, 0.0f, 16.0f, 32.0f},
    {"lr1", 16.0f, 0.0f, 16.0f, 32.0f}, {"lr2", 32.0f, 0.0f, 16.0f, 32.0f},
    {"rl", 48.0f, 0.0f, 48.0f, 96.0f}, {"rl0", 80.0f, 0.0f, 16.0f, 32.0f},
    {"rl1", 64.0f, 0.0f, 16.0f, 32.0f}, {"rl2", 48.0f, 0.0f, 16.0f, 32.0f}
};
static const float glyph_positions[12][2] = {
    {0.0f, 0.0f}, {0.0f, 8.0f}, {16.0f, 0.0f}, {16.0f, 8.0f},
    {32.0f, 0.0f}, {32.0f, 16.0f}, {96.0f, 0.0f}, {96.0f, 0.0f},
    {80.0f, 96.0f}, {80.0f, 88.0f}, {64.0f, 0.0f}, {64.0f, 8.0f}
};
static const uint16_t glyph_flags[12] = {
    0x0028u, 0x0028u, 0x0028u, 0x0028u, 0x0018u, 0x0018u,
    0x0058u, 0x0058u, 0x0028u, 0x0028u, 0x0028u, 0x0028u
};

static uint16_t writing_node(const athena_semantic_image_t* semantic, const char* id)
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
    static const char expected[] = "011223004567";
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 2) return 1;
    WRITING_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    WRITING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        WRITING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_WRITING_3, &section) != 0u);
        WRITING_CHECK(section.count == 13u && section.stride == 16u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_writing_mode_t current, previous;
            WRITING_CHECK(athena_css3_writing_mode_at(&semantic, index, 0, &current) ==
                ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                WRITING_CHECK(athena_css3_writing_mode_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                WRITING_CHECK(previous.node_index < current.node_index);
            }
        }
        {
            athena_css3_writing_mode_t out_of_range;
            WRITING_CHECK(athena_css3_writing_mode_at(&semantic, section.count, 0, &out_of_range) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const writing_expectation_t* expected_record = &expectations[index];
        const uint16_t node = writing_node(&semantic, expected_record->id);
        athena_css3_writing_mode_t record;
        WRITING_CHECK(node != ATHENA_INVALID_ID16);
        WRITING_CHECK(athena_css3_writing_mode(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        WRITING_CHECK(record.node_index == node && record.writing_mode == expected_record->mode &&
            record.text_orientation == expected_record->orientation &&
            record.combine_upright == expected_record->combine &&
            record.glyph_orientation == expected_record->glyph &&
            record.direction == expected_record->direction && record.unicode_bidi == expected_record->bidi);
    }
    for (index = 0u; index < sizeof(boxes) / sizeof(boxes[0]); ++index)
    {
        const writing_box_expectation_t* expected_box = &boxes[index];
        const uint16_t node = writing_node(&semantic, expected_box->id);
        uint8_t found = 0u;
        for (uint16_t box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            WRITING_CHECK(athena_layout_box(&frame.layout, box_index, &box) != 0u);
            if (box.node_index != node) continue;
            WRITING_CHECK(box.x == expected_box->x && box.y == expected_box->y &&
                box.width == expected_box->width && box.height == expected_box->height);
            found = 1u;
        }
        WRITING_CHECK(found != 0u);
    }
    WRITING_CHECK(frame.layout.texts.count == 6u && frame.layout.glyphs.count == 12u);
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        WRITING_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
        WRITING_CHECK((text.flags & ATHENA_LAYOUT_TEXT_VERTICAL) != 0u);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        WRITING_CHECK(glyph.codepoint == (uint8_t)expected[index] &&
            glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1] &&
            glyph.flags == glyph_flags[index]);
    }
    {
        athena_package_section_t section;
        athena_css3_writing_mode_t original, malformed, query;
        uint8_t* records;
        WRITING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_WRITING_3, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.writing_mode = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        WRITING_CHECK(athena_css3_writing_mode_at(&semantic, 0u, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.unicode_bidi = 0xFFu;
        memcpy(records, &malformed, sizeof(malformed));
        WRITING_CHECK(athena_css3_writing_mode_at(&semantic, 0u, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        WRITING_CHECK(athena_css3_writing_mode_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_writing_mode_t record;
        WRITING_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_WRITING_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        WRITING_CHECK(athena_css3_writing_mode_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        WRITING_CHECK(athena_css3_writing_mode(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 writing: 13 records, vertical block flow and exact glyph geometry: success\n");
    return 0;
}
