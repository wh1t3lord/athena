#include "../../support/render_test.h"

#define POSITION_CHECK(expression) \
    if (!(expression)) { printf("CSS3 position check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define POSITION_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_position_t) == 28u, "Position3 record stride changed");

typedef struct position_expectation_t
{
    const char* id;
    uint8_t mode;
    uint8_t flags;
    int16_t z;
    int16_t length[4];
    int16_t percentage[4];
} position_expectation_t;

static const position_expectation_t expectations[] = {
    {"parent", 1u, 0u, 3, {80, 0, 80, 0}, {0, 160, 0, 160}},
    {"absolute", 2u, 22u, 0, {160, 0, 0, 0}, {0, 0, 0, 400}},
    {"inherit", 1u, 0u, 3, {80, 0, 80, 0}, {0, 160, 0, 160}},
    {"fixed", 3u, 0u, 9, {80, 160, 240, 320}, {0, 0, 0, 0}},
    {"sticky", 4u, 6u, 7, {160, 0, 0, 80}, {0, 0, 0, 0}},
    {"sticky-bottom", 4u, 25u, 0, {0, 160, 320, 0}, {0, 0, 0, 0}},
    {"inset-all", 1u, 16u, 0, {16, 32, 48, 64}, {0, 0, 0, 0}},
    {"inset-block", 1u, 26u, 0, {80, 0, 96, 0}, {0, 0, 0, 0}},
    {"inset-inline", 1u, 21u, 0, {0, 128, 0, 112}, {0, 0, 0, 0}},
    {"mixed", 1u, 16u, 0, {80, -32, 80, -32}, {160, 320, 160, 320}},
    {"initial", 0u, 31u, 0, {0, 0, 0, 0}, {0, 0, 0, 0}},
    {"unset", 0u, 31u, 0, {0, 0, 0, 0}, {0, 0, 0, 0}},
    {"invalid", 1u, 14u, 2, {64, 0, 0, 0}, {0, 0, 0, 0}},
    {"static", 0u, 31u, 0, {0, 0, 0, 0}, {0, 0, 0, 0}}
};

static uint16_t position_id(const athena_semantic_image_t* semantic, const char* id)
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

static int position_close(float left, float right)
{
    const float delta = left - right;
    return (delta < 0.0f ? -delta : delta) <= 0.001f;
}

static int position_box(const athena_layout_image_t* layout, uint16_t node,
    float x, float y, float width, float height)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node)
            return position_close(box.x, x) && position_close(box.y, y) &&
                position_close(box.width, width) && position_close(box.height, height);
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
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
    POSITION_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_POSITION_3));
    POSITION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    POSITION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_POSITION_3, &section));
        POSITION_CHECK(section.count == 17u && section.stride == 28u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_position_t record, lookup;
            POSITION_CHECK(athena_css3_position_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            POSITION_CHECK(athena_css3_position(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            POSITION_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
            if (index != 0u)
            {
                athena_css3_position_t previous;
                POSITION_CHECK(athena_css3_position_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                POSITION_CHECK(previous.node_index < record.node_index);
            }
        }
        {
            athena_css3_position_t record;
            POSITION_CHECK(athena_css3_position_at(&semantic, section.count, 0, &record) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const position_expectation_t expected = expectations[index];
        const uint16_t node = position_id(&semantic, expected.id);
        athena_css3_position_t record;
        POSITION_CHECK(node != ATHENA_INVALID_ID16);
        POSITION_CHECK(athena_css3_position(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        POSITION_CHECK(record.mode == expected.mode && record.flags == expected.flags &&
            record.z_index == expected.z && record.reserved == 0u);
        for (uint8_t side = 0u; side < 4u; ++side)
            POSITION_CHECK(record.length_q4[side] == expected.length[side] &&
                record.percentage_q4[side] == expected.percentage[side]);
    }
    {
        const uint16_t parent = position_id(&semantic, "parent");
        athena_css3_position_t absolute, inherit, fixed, sticky;
        POSITION_CHECK(athena_css3_position(&semantic, position_id(&semantic, "absolute"), 0, &absolute) ==
            ATHENA_STATUS_SUCCESS && absolute.containing_node == parent);
        POSITION_CHECK(athena_css3_position(&semantic, position_id(&semantic, "inherit"), 0, &inherit) ==
            ATHENA_STATUS_SUCCESS && inherit.containing_node == parent);
        POSITION_CHECK(athena_css3_position(&semantic, position_id(&semantic, "fixed"), 0, &fixed) ==
            ATHENA_STATUS_SUCCESS && fixed.containing_node == ATHENA_INVALID_ID16);
        POSITION_CHECK(athena_css3_position(&semantic, position_id(&semantic, "sticky"), 0, &sticky) ==
            ATHENA_STATUS_SUCCESS);
        {
            float used = 0.0f;
            POSITION_CHECK(athena_css3_position_inset(&absolute, 3u, 640.0f, 0.0f, &used) ==
                ATHENA_STATUS_SUCCESS && position_close(used, 160.0f));
            POSITION_CHECK(athena_css3_position_inset(&absolute, 0u, 480.0f, 0.0f, &used) ==
                ATHENA_STATUS_SUCCESS && position_close(used, 10.0f));
            POSITION_CHECK(athena_css3_position_inset(&absolute, 1u, 640.0f, 123.0f, &used) ==
                ATHENA_STATUS_SUCCESS && position_close(used, 123.0f));
        }
        {
            float x = 0.0f, y = 0.0f;
            POSITION_CHECK(athena_css3_position_sticky(&sticky, 0.0f, 100.0f, 100.0f, 200.0f,
                50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_SUCCESS &&
                position_close(x, 100.0f) && position_close(y, 100.0f));
            POSITION_CHECK(athena_css3_position_sticky(&sticky, 0.0f, 300.0f, 100.0f, 200.0f,
                50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_SUCCESS &&
                position_close(x, 100.0f) && position_close(y, 10.0f));
            POSITION_CHECK(athena_css3_position_sticky(&sticky, 150.0f, 0.0f, 100.0f, 200.0f,
                50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_SUCCESS &&
                position_close(x, 5.0f) && position_close(y, 200.0f));
        }
        {
            athena_css3_position_t bottom;
            float x = 0.0f, y = 0.0f;
            POSITION_CHECK(athena_css3_position(&semantic, position_id(&semantic, "sticky-bottom"), 0,
                &bottom) == ATHENA_STATUS_SUCCESS);
            POSITION_CHECK(athena_css3_position_sticky(&bottom, 0.0f, 100.0f, 400.0f, 400.0f,
                50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_SUCCESS &&
                position_close(x, 400.0f) && position_close(y, 300.0f));
            POSITION_CHECK(athena_css3_position_sticky(&bottom, -100.0f, -100.0f, 400.0f, 400.0f,
                50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_SUCCESS &&
                position_close(x, 500.0f) && position_close(y, 440.0f));
        }
    }
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "absolute"),
        224.0f, 15.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "inherit"),
        128.0f, 10.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "fixed"),
        20.0f, 5.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "parent"),
        64.0f, 5.0f, 640.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "sticky"),
        5.0f, 20.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "sticky-bottom"),
        0.0f, 40.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "inset-inline"),
        7.0f, 100.0f, 50.0f, 20.0f));
    POSITION_CHECK(position_box(&frame.layout, position_id(&semantic, "mixed"),
        126.0f, 120.0f, 50.0f, 20.0f));
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_position_t record;
        POSITION_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_POSITION_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        POSITION_CHECK(athena_css3_position_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        POSITION_CHECK(athena_css3_position(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_position_t original, malformed, query;
        uint8_t* records;
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_POSITION_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.flags |= ATHENA_CSS3_POSITION_AUTO_TOP;
        malformed.length_q4[0] = 16;
        memcpy(records, &malformed, sizeof(malformed));
        POSITION_CHECK(athena_css3_position_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.flags |= ATHENA_CSS3_POSITION_Z_AUTO;
        malformed.z_index = 1;
        memcpy(records, &malformed, sizeof(malformed));
        POSITION_CHECK(athena_css3_position_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.reserved = 1u;
        memcpy(records, &malformed, sizeof(malformed));
        POSITION_CHECK(athena_css3_position_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        POSITION_CHECK(athena_css3_position_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    POSITION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_test_render_allocate(&pixels, POSITION_PIXEL_BYTES, 64u));
    POSITION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        POSITION_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(stats.command_count == 26u && stats.batch_count == 26u && stats.draw_call_count == 26u);
    POSITION_CHECK(athena_test_render_pixel(&target, 226u, 17u, 0xC0C0C0FFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        POSITION_CHECK(output != 0);
        POSITION_CHECK(fwrite(pixels.data, 1u, POSITION_PIXEL_BYTES, output) == POSITION_PIXEL_BYTES);
        POSITION_CHECK(fclose(output) == 0);
    }
    POSITION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 position: insets, containing blocks, sticky clamp, z-index and pixels: success\n");
    return 0;
}
