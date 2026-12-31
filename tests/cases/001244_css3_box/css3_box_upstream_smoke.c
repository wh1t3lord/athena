#include "../../support/render_test.h"

#define UP_BOX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 box upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define Z4 {0, 0, 0, 0}
#define F4 {0.0f, 0.0f, 0.0f, 0.0f}

typedef struct up_box_expectation_t
{
    int16_t lengths[4];
    int16_t percentages[4];
    float used[4];
} up_box_expectation_t;

static const up_box_expectation_t margin_cases[] = {
    {{160, 160, 160, 160}, Z4, {10.0f, 10.0f, 10.0f, 10.0f}},
    {{160, 320, 480, 640}, Z4, {10.0f, 20.0f, 30.0f, 40.0f}},
    {{480, 480, 480, 480}, Z4, {30.0f, 30.0f, 30.0f, 30.0f}},
    {Z4, {480, 480, 480, 480}, {60.0f, 60.0f, 60.0f, 60.0f}},
    {{160, 0, 0, 0}, Z4, {10.0f, 0.0f, 0.0f, 0.0f}},
    {{0, 320, 0, 0}, Z4, {0.0f, 20.0f, 0.0f, 0.0f}},
    {{0, 0, 480, 0}, Z4, {0.0f, 0.0f, 30.0f, 0.0f}},
    {{0, 0, 0, 640}, Z4, {0.0f, 0.0f, 0.0f, 40.0f}}
};

static const up_box_expectation_t padding_cases[] = {
    {{160, 160, 160, 160}, Z4, {10.0f, 10.0f, 10.0f, 10.0f}},
    {{160, 320, 480, 640}, Z4, {10.0f, 20.0f, 30.0f, 40.0f}},
    {{160, 0, 0, 0}, Z4, {10.0f, 0.0f, 0.0f, 0.0f}},
    {{0, 320, 0, 0}, Z4, {0.0f, 20.0f, 0.0f, 0.0f}},
    {{0, 0, 480, 0}, Z4, {0.0f, 0.0f, 30.0f, 0.0f}},
    {{0, 0, 0, 640}, Z4, {0.0f, 0.0f, 0.0f, 40.0f}},
    {Z4, {320, 320, 320, 320}, {40.0f, 40.0f, 40.0f, 40.0f}},
    {{160, 0, 0, 640}, {0, 320, 480, 0}, {10.0f, 40.0f, 60.0f, 40.0f}},
    {Z4, {0, 320, 0, 0}, {0.0f, 40.0f, 0.0f, 0.0f}},
    {{-640, 0, 0, 0}, {160, 0, 0, 0}, F4},
    {{0, 640, 0, 0}, {0, 160, 0, 0}, {0.0f, 60.0f, 0.0f, 0.0f}},
    {{0, 0, -160, 0}, Z4, F4},
    {{0, 0, 0, 480}, Z4, {0.0f, 0.0f, 0.0f, 30.0f}}
};

static uint16_t up_box_id(const athena_semantic_image_t* semantic, uint16_t index)
{
    char id[8];
    const char prefix[] = "up";
    memcpy(id, prefix, 2u);
    id[2] = (char)('0' + index / 10u);
    id[3] = (char)('0' + index % 10u);
    id[4] = '\0';
    for (uint16_t node = 0u; node < semantic->nodes.count; ++node)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, node, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, 4u))) return node;
    }
    return ATHENA_INVALID_ID16;
}

static int up_box_close(float left, float right)
{
    const float delta = left - right;
    return (delta < 0.0f ? -delta : delta) <= 0.0001f;
}

static int up_box_file(const char* path, uint8_t kind, const up_box_expectation_t* expected,
    uint16_t count)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UP_BOX_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    UP_BOX_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    UP_BOX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (uint16_t index = 0u; index < count; ++index)
    {
        athena_css3_box_edges_t record;
        const uint16_t node = up_box_id(&semantic, index);
        UP_BOX_CHECK(node != ATHENA_INVALID_ID16);
        UP_BOX_CHECK(athena_css3_box(&semantic, node, kind, 0, &record) == ATHENA_STATUS_SUCCESS);
        UP_BOX_CHECK(record.auto_sides == 0u);
        for (uint8_t side = 0u; side < 4u; ++side)
        {
            float used = -1.0f;
            UP_BOX_CHECK(record.length_q4[side] == expected[index].lengths[side] &&
                record.percentage_q4[side] == expected[index].percentages[side]);
            UP_BOX_CHECK(athena_css3_box_side(&record, side, 200.0f, &used) == ATHENA_STATUS_SUCCESS &&
                up_box_close(used, expected[index].used[side]));
        }
    }
    {
        athena_package_section_t section;
        UP_BOX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BOX_3, &section));
        UP_BOX_CHECK(section.count == (uint16_t)(count + 2u));
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_box_edges_t record;
            UP_BOX_CHECK(athena_css3_box_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    if (up_box_file(argv[1], ATHENA_CSS3_BOX_MARGIN, margin_cases,
        (uint16_t)(sizeof(margin_cases) / sizeof(margin_cases[0]))) != 0 ||
        up_box_file(argv[2], ATHENA_CSS3_BOX_PADDING, padding_cases,
        (uint16_t)(sizeof(padding_cases) / sizeof(padding_cases[0]))) != 0) return 1;
    printf("CSS3 box upstream: 8 margin and 13 padding computed vectors: success\n");
    return 0;
}
