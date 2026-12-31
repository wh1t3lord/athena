#include "../../support/render_test.h"

#define SIZING_CHECK(expression) \
    if (!(expression)) { printf("CSS3 sizing check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SIZING_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 1000u)
#define Z6 {0, 0, 0, 0, 0, 0}

ATHENA_STATIC_ASSERT(sizeof(athena_css3_sizing_t) == 30u, "Sizing3 record stride changed");

typedef struct sizing_expectation_t
{
    const char* id;
    int16_t lengths[6];
    int16_t percentages[6];
    uint8_t box_sizing;
    uint8_t flags;
    float containing_width;
    float containing_height;
    float resolved[2];
    float layout[2];
} sizing_expectation_t;

static const sizing_expectation_t expectations[] = {
    {"content", {1600, 640, 0, 0, 0, 0}, Z6, 0u, 0x3Cu, 300.0f, 100.0f, {100.0f, 40.0f}, {130.0f, 70.0f}},
    {"border", {1600, 640, 0, 0, 0, 0}, Z6, 1u, 0x3Cu, 300.0f, 100.0f, {100.0f, 40.0f}, {100.0f, 40.0f}},
    {"floor", {320, 320, 0, 0, 0, 0}, Z6, 1u, 0x3Cu, 300.0f, 100.0f, {20.0f, 20.0f}, {30.0f, 30.0f}},
    {"percent-border", Z6, {800, 800, 0, 0, 0, 0}, 1u, 0x3Cu, 300.0f, 100.0f, {150.0f, 50.0f}, {150.0f, 50.0f}},
    {"percent-content", Z6, {800, 800, 0, 0, 0, 0}, 0u, 0x3Cu, 300.0f, 100.0f, {150.0f, 50.0f}, {160.0f, 60.0f}},
    {"mixed", {320, 320, 0, 0, 0, 0}, {800, 160, 0, 0, 0, 0}, 1u, 0x3Cu, 300.0f, 100.0f, {170.0f, 30.0f}, {170.0f, 30.0f}},
    {"min-clamp", {800, 320, 1280, 640, 1920, 960}, Z6, 0u, 0u, 300.0f, 100.0f, {80.0f, 40.0f}, {80.0f, 40.0f}},
    {"max-clamp", {2400, 1280, 0, 0, 1920, 960}, Z6, 0u, 0x0Cu, 300.0f, 100.0f, {120.0f, 60.0f}, {120.0f, 60.0f}},
    {"min-over-max", {1600, 800, 2240, 1440, 1920, 960}, Z6, 0u, 0u, 300.0f, 100.0f, {140.0f, 90.0f}, {140.0f, 90.0f}},
    {"inherit-parent", {160, 960, 640, 0, 1440, 0}, {320, 0, 0, 0, 0, 0}, 1u, 0x28u, 640.0f, 100.0f, {90.0f, 60.0f}, {90.0f, 60.0f}},
    {"inherit", {160, 960, 640, 0, 1440, 0}, {320, 0, 0, 0, 0, 0}, 1u, 0x28u, 90.0f, 60.0f, {40.0f, 60.0f}, {40.0f, 60.0f}},
    {"initial", Z6, Z6, 0u, 0x3Fu, 300.0f, 100.0f, {0.0f, 0.0f}, {300.0f, 40.0f}},
    {"unset", Z6, Z6, 0u, 0x3Fu, 300.0f, 100.0f, {0.0f, 0.0f}, {300.0f, 40.0f}},
    {"invalid", {1120, 480, 0, 0, 0, 0}, Z6, 1u, 0x3Cu, 300.0f, 100.0f, {70.0f, 30.0f}, {70.0f, 30.0f}},
    {"negative-calc", {-160, -320, 0, 0, 0, 0}, Z6, 1u, 0x3Cu, 300.0f, 100.0f, {0.0f, 0.0f}, {0.0f, 0.0f}},
    {"auto-values", Z6, Z6, 0u, 0x3Fu, 300.0f, 100.0f, {0.0f, 0.0f}, {300.0f, 40.0f}},
    {"scalar", {160, 0, 0, 0, 0, 0}, {320, 0, 0, 0, 320, 0}, 0u, 0x2Eu, 300.0f, 100.0f, {60.0f, 0.0f}, {60.0f, 40.0f}}
};

static uint16_t sizing_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int sizing_close(float left, float right)
{
    const float delta = left - right;
    return (delta < 0.0f ? -delta : delta) <= 0.0001f;
}

static int sizing_layout(const athena_layout_image_t* layout, uint16_t node,
    const float expected[2])
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node)
            return sizing_close(box.width, expected[0]) && sizing_close(box.height, expected[1]);
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc < 2 || argc > 3) return 1;
    SIZING_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SIZING_3));
    SIZING_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    SIZING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        SIZING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SIZING_3, &section));
        SIZING_CHECK(section.count == 32u && section.stride == 30u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_sizing_t record, lookup;
            SIZING_CHECK(athena_css3_sizing_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            SIZING_CHECK(athena_css3_sizing(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            SIZING_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
            if (index != 0u)
            {
                athena_css3_sizing_t previous;
                SIZING_CHECK(athena_css3_sizing_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                SIZING_CHECK(previous.node_index < record.node_index);
            }
        }
        {
            athena_css3_sizing_t record;
            SIZING_CHECK(athena_css3_sizing_at(&semantic, section.count, 0, &record) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const sizing_expectation_t expected = expectations[index];
        const uint16_t node = sizing_id(&semantic, expected.id);
        athena_css3_sizing_t record;
        SIZING_CHECK(node != ATHENA_INVALID_ID16);
        SIZING_CHECK(athena_css3_sizing(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        SIZING_CHECK(record.box_sizing == expected.box_sizing && record.flags == expected.flags);
        for (uint8_t part = 0u; part < 6u; ++part)
            SIZING_CHECK(record.length_q4[part] == expected.lengths[part] &&
                record.percentage_q4[part] == expected.percentages[part]);
        for (uint8_t part = 0u; part < 2u; ++part)
        {
            float used = -1.0f;
            SIZING_CHECK(athena_css3_sizing_resolve(&record, part,
                part == 0u ? expected.containing_width : expected.containing_height, 0.0f, &used) ==
                ATHENA_STATUS_SUCCESS);
            SIZING_CHECK(sizing_close(used, expected.resolved[part]));
        }
        SIZING_CHECK(sizing_layout(&frame.layout, node, expected.layout));
    }
    {
        athena_css3_sizing_t record;
        float used = 0.0f;
        const uint16_t node = sizing_id(&semantic, "auto-values");
        SIZING_CHECK(athena_css3_sizing(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        SIZING_CHECK(athena_css3_sizing_resolve(&record, 0u, 300.0f, 123.0f, &used) ==
            ATHENA_STATUS_SUCCESS && sizing_close(used, 123.0f));
        SIZING_CHECK(athena_css3_sizing_resolve(&record, 1u, 100.0f, 45.0f, &used) ==
            ATHENA_STATUS_SUCCESS && sizing_close(used, 45.0f));
        SIZING_CHECK(athena_css3_sizing_resolve(&record, 2u, 300.0f, 0.0f, &used) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_sizing_t record;
        SIZING_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_SIZING_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        SIZING_CHECK(athena_css3_sizing_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        SIZING_CHECK(athena_css3_sizing(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_sizing_t original, malformed, query;
        uint8_t* records;
        SIZING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SIZING_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.flags = 0x40u;
        memcpy(records, &malformed, sizeof(malformed));
        SIZING_CHECK(athena_css3_sizing_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        SIZING_CHECK(athena_css3_sizing_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SIZING_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_test_render_allocate(&pixels, SIZING_PIXEL_BYTES, 64u));
    SIZING_CHECK(athena_render_target_init(&target, 640u, 1000u, pixels.data,
        SIZING_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(stats.command_count == 53u && stats.batch_count == 44u && stats.draw_call_count == 44u);
    SIZING_CHECK(athena_test_render_pixel(&target, 5u, 5u, 0xC0C0C0FFu));
    SIZING_CHECK(athena_test_render_pixel(&target, 5u, 105u, 0xC0C0C0FFu));
    SIZING_CHECK(athena_test_render_pixel(&target, 5u, 205u, 0xC0C0C0FFu));
    SIZING_CHECK(athena_test_render_pixel(&target, 2u, 502u, 0xC0C0C0FFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        SIZING_CHECK(output != 0);
        SIZING_CHECK(fwrite(pixels.data, 1u, SIZING_PIXEL_BYTES, output) == SIZING_PIXEL_BYTES);
        SIZING_CHECK(fclose(output) == 0);
    }
    SIZING_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 sizing: content/border box, mixed calc, min/max and pixels: success\n");
    return 0;
}
