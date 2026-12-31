#include "../../support/render_test.h"

#define BOX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 box check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BOX_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 1000u)
#define Z4 {0, 0, 0, 0}

ATHENA_STATIC_ASSERT(sizeof(athena_css3_box_edges_t) == 20u, "Box3 record stride changed");

typedef struct box_expectation_t
{
    const char* id;
    uint8_t kinds;
    int16_t margin[4];
    int16_t margin_percentage[4];
    uint8_t margin_auto;
    int16_t padding[4];
    int16_t padding_percentage[4];
} box_expectation_t;

static const box_expectation_t expectations[] = {
    {"basic", 3u, {16, 32, 48, 64}, Z4, 0u, {64, 48, 32, 16}, Z4},
    {"percents", 3u, Z4, {80, 0, -160, 240}, 2u, Z4, {160, 320, 480, 640}},
    {"mixed-margin", 1u, {480, -80, 2240, 0}, {0, 160, 0, 0}, 8u, Z4, Z4},
    {"mixed-padding", 2u, Z4, Z4, 0u, {-640, 640, -160, 480}, {160, 160, 0, 0}},
    {"shorthand-calc", 3u, {2240, 2240, 2240, 2240}, Z4, 0u,
        {2240, 2240, 2240, 2240}, Z4},
    {"negative", 1u, {-160, 0, -160, 0}, {0, -320, 0, -320}, 0u, Z4, Z4},
    {"initial", 3u, Z4, Z4, 0u, Z4, Z4},
    {"unset", 3u, Z4, Z4, 0u, Z4, Z4},
    {"inherit-parent", 3u, {32, 112, 32, 112}, {80, 0, 80, 0}, 0u,
        {16, 64, 16, 64}, {48, 0, 48, 0}},
    {"inherit", 3u, {32, 112, 32, 112}, {80, 0, 80, 0}, 0u,
        {16, 64, 16, 64}, {48, 0, 48, 0}},
    {"default-child", 0u, Z4, Z4, 0u, Z4, Z4},
    {"override", 3u, {144, 32, 48, 16}, {0, 0, 0, 80}, 0u,
        {16, 32, 16, 32}, {0, 0, 160, 0}},
    {"invalid", 3u, {128, 128, 128, 128}, Z4, 0u, {144, 144, 144, 144}, Z4},
    {"invalid-longhand", 3u, {128, 128, 128, 128}, Z4, 0u, {144, 144, 144, 144}, Z4},
    {"malformed-calc", 3u, {128, 128, 128, 128}, Z4, 0u, {144, 144, 144, 144}, Z4},
    {"precedence", 3u, {224, 224, 224, 224}, Z4, 0u, {320, 320, 320, 320}, Z4},
    {"units", 3u, {256, 102, 160, 102}, Z4, 0u, {605, 60, 15, 1536}, Z4},
    {"commented", 3u, {160, 32, 160, 32}, {80, 0, 80, 0}, 0u,
        {64, 2240, 64, 2240}, Z4},
    {"zero", 3u, Z4, Z4, 0u, Z4, Z4},
    {"padding-auto", 3u, {128, 128, 128, 128}, Z4, 0u, {144, 144, 144, 144}, Z4},
    {"too-many", 3u, {128, 128, 128, 128}, Z4, 0u, {144, 144, 144, 144}, Z4},
    {"scalar-multiply", 3u, Z4, {320, 320, 320, 320}, 0u,
        {160, 160, 160, 160}, {320, 320, 320, 320}}
};

static uint16_t box_id(const athena_semantic_image_t* semantic, const char* id)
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

static int box_close(float left, float right)
{
    const float delta = left - right;
    return (delta < 0.0f ? -delta : delta) <= 0.0001f;
}

static int box_edges_equal(const athena_css3_box_edges_t* record,
    const int16_t lengths[4], const int16_t percentages[4], uint8_t automatic)
{
    if (record->auto_sides != automatic) return 0;
    for (uint8_t side = 0u; side < 4u; ++side)
    {
        float used = 0.0f;
        float expected = (float)lengths[side] / 16.0f + 200.0f *
            ((float)percentages[side] / 1600.0f);
        if ((automatic & (uint8_t)(1u << side)) != 0u) expected = 0.0f;
        if (record->kind == ATHENA_CSS3_BOX_PADDING && expected < 0.0f) expected = 0.0f;
        if (record->length_q4[side] != lengths[side] ||
            record->percentage_q4[side] != percentages[side] ||
            athena_css3_box_side(record, side, 200.0f, &used) != ATHENA_STATUS_SUCCESS ||
            !box_close(used, expected)) return 0;
    }
    return 1;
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
    BOX_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BOX_3));
    BOX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    BOX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        BOX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BOX_3, &section));
        BOX_CHECK(section.count == 41u && section.stride == 20u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_box_edges_t record, lookup;
            BOX_CHECK(athena_css3_box_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            BOX_CHECK(athena_css3_box(&semantic, record.node_index, record.kind, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            BOX_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
            if (index != 0u)
            {
                athena_css3_box_edges_t previous;
                BOX_CHECK(athena_css3_box_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                BOX_CHECK(previous.node_index < record.node_index ||
                    (previous.node_index == record.node_index && previous.kind < record.kind));
            }
        }
        {
            athena_css3_box_edges_t record;
            BOX_CHECK(athena_css3_box_at(&semantic, section.count, 0, &record) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
            BOX_CHECK(athena_css3_box(&semantic, 0u, 0u, 0, &record) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const box_expectation_t expected = expectations[index];
        const uint16_t node = box_id(&semantic, expected.id);
        BOX_CHECK(node != ATHENA_INVALID_ID16);
        for (uint8_t kind = ATHENA_CSS3_BOX_MARGIN; kind <= ATHENA_CSS3_BOX_KIND_MAX; ++kind)
        {
            athena_css3_box_edges_t record;
            const athena_status_t status = athena_css3_box(&semantic, node, kind, 0, &record);
            if ((expected.kinds & kind) == 0u)
            {
                BOX_CHECK(status == ATHENA_STATUS_UNSUPPORTED_FEATURE);
                continue;
            }
            BOX_CHECK(status == ATHENA_STATUS_SUCCESS && record.kind == kind);
            if (kind == ATHENA_CSS3_BOX_MARGIN)
            {
                BOX_CHECK(box_edges_equal(&record, expected.margin,
                    expected.margin_percentage, expected.margin_auto));
            }
            else
            {
                BOX_CHECK(box_edges_equal(&record, expected.padding, expected.padding_percentage, 0u));
            }
        }
    }
    {
        athena_css3_box_edges_t record;
        const uint16_t node = box_id(&semantic, "mixed-padding");
        BOX_CHECK(athena_css3_box(&semantic, node, ATHENA_CSS3_BOX_PADDING, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        for (uint8_t side = 0u; side < 4u; ++side)
        {
            static const float expected[4] = {0.0f, 60.0f, 0.0f, 30.0f};
            float used = -1.0f;
            BOX_CHECK(athena_css3_box_side(&record, side, 200.0f, &used) == ATHENA_STATUS_SUCCESS &&
                box_close(used, expected[side]));
        }
        BOX_CHECK(athena_css3_box_side(&record, 4u, 200.0f, 0) == ATHENA_STATUS_INVALID_ARGUMENT);
        record.auto_sides = 1u;
        {
            float ignored = 0.0f;
            BOX_CHECK(athena_css3_box_side(&record, 0u, 200.0f, &ignored) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_box_edges_t record;
        BOX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_BOX_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        BOX_CHECK(athena_css3_box_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BOX_CHECK(athena_css3_box(&semantic, 1u, ATHENA_CSS3_BOX_MARGIN, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_box_edges_t original, malformed, query;
        uint8_t* records;
        BOX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BOX_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.kind = 0u;
        memcpy(records, &malformed, sizeof(malformed));
        BOX_CHECK(athena_css3_box_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BOX_CHECK(athena_css3_box_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BOX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_test_render_allocate(&pixels, BOX_PIXEL_BYTES, 64u));
    BOX_CHECK(athena_render_target_init(&target, 640u, 1000u, pixels.data,
        BOX_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(stats.command_count == 62u && stats.batch_count == 42u && stats.draw_call_count == 42u);
    BOX_CHECK(athena_test_render_pixel(&target, 0u, 0u, 0xF8F8F8FFu));
    BOX_CHECK(athena_test_render_pixel(&target, 4u, 1u, 0xC0C0C0FFu));
    BOX_CHECK(athena_test_render_pixel(&target, 30u, 60u, 0xC0C0C0FFu));
    BOX_CHECK(athena_test_render_pixel(&target, 184u, 190u, 0xC0C0C0FFu));
    BOX_CHECK(athena_test_render_pixel(&target, 0u, 370u, 0xC0C0C0FFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BOX_CHECK(output != 0);
        BOX_CHECK(fwrite(pixels.data, 1u, BOX_PIXEL_BYTES, output) == BOX_PIXEL_BYTES);
        BOX_CHECK(fclose(output) == 0);
    }
    BOX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 box: mixed calc, cascade, used sides and pixels: success\n");
    return 0;
}
