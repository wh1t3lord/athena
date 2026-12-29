#include "../../support/render_test.h"

#define SIZING_CHECK(expression) \
    if (!(expression)) { printf("CSS2 sizing check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SIZING_PACKAGE_CAPACITY 16384u
#define SIZING_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define SIZING_TARGET_COUNT 20u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_sizing_t) == 18u, "CSS2 sizing stride changed");

static const char* const target_ids[SIZING_TARGET_COUNT] = {
    "min-width", "max-width", "conflict", "percent", "auto-width", "min-height-auto",
    "max-height-auto", "height-explicit", "height-percent", "max-height-percent", "inherit-parent",
    "inherit-child", "position-parent", "positioned", "float-left", "auto-parent",
    "auto-parent-child", "none-reset", "invalid-negative", "auto-reset"
};

static uint16_t sizing_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t sizing_box(const athena_paint_frame_t* frame, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(&frame->layout, index, &box) && box.node_index == node) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[SIZING_PACKAGE_CAPACITY];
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
    athena_config_t session;
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    SIZING_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_SIZING) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS) printf("CSS2 sizing open status: %d\n", (int)open_status);
        SIZING_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    }
    SIZING_CHECK(package.read_calls == 2u);
    SIZING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(semantic.nodes.count == 73u && semantic.rules.count == 23u &&
        frame.layout.boxes.count == 26u && frame.layout.texts.count == 22u &&
        frame.layout.glyphs.count == 22u && frame.commands.count == 40u &&
        frame.batches.count == 36u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        SIZING_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            SIZING_CHECK(requirements.required_features[index] == 0u);
            SIZING_CHECK(requirements.optional_features[index] == (index == 0u ? 12288u : 0u));
        }
    }
    {
        athena_package_section_t section;
        SIZING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_SIZING, &section) != 0u);
        SIZING_CHECK(section.count == 27u && section.stride == 18u && section.version == 1u);
    }
    for (index = 0u; index < SIZING_TARGET_COUNT; ++index)
    {
        const uint16_t node = sizing_node(&semantic, target_ids[index]);
        athena_css2_sizing_t value;
        athena_layout_box_t box;
        SIZING_CHECK(node != ATHENA_INVALID_ID16);
        SIZING_CHECK(athena_css2_sizing(&semantic, node, &value) == ATHENA_STATUS_SUCCESS);
        SIZING_CHECK(value.node_index == node && value.flags == 0u && value.reserved == 0u);
        SIZING_CHECK(athena_layout_box(&frame.layout, sizing_box(&frame, node), &box) != 0u);
        if (index == 0u)
        {
            SIZING_CHECK(value.values_q4[0] == 1920 && value.kinds[0] == ATHENA_CSS2_SIZE_LENGTH &&
                box.width == 120.0f && box.height == 16.0f);
        }
        else if (index == 1u)
        {
            SIZING_CHECK(value.values_q4[1] == 1920 && value.kinds[1] == ATHENA_CSS2_SIZE_LENGTH &&
                box.width == 120.0f);
        }
        else if (index == 2u)
        {
            SIZING_CHECK(value.values_q4[0] == 2880 && value.values_q4[1] == 960 && box.width == 180.0f);
        }
        else if (index == 3u)
        {
            SIZING_CHECK(value.values_q4[1] == 400 && value.kinds[1] == ATHENA_CSS2_SIZE_PERCENT &&
                box.width == 100.0f);
        }
        else if (index == 4u)
        {
            SIZING_CHECK(value.values_q4[1] == 1600 && box.width == 100.0f);
        }
        else if (index == 5u)
        {
            SIZING_CHECK(value.values_q4[2] == 640 && box.height == 40.0f);
        }
        else if (index == 6u)
        {
            SIZING_CHECK(value.values_q4[3] == 640 && box.height == 40.0f);
        }
        else if (index == 7u)
        {
            SIZING_CHECK(value.values_q4[3] == 640 && box.height == 40.0f);
        }
        else if (index == 8u)
        {
            SIZING_CHECK(value.values_q4[2] == 400 && value.kinds[2] == ATHENA_CSS2_SIZE_PERCENT &&
                box.height == 250.0f);
        }
        else if (index == 9u)
        {
            SIZING_CHECK(value.values_q4[3] == 160 && value.kinds[3] == ATHENA_CSS2_SIZE_PERCENT &&
                box.height == 100.0f);
        }
        else if (index == 10u)
        {
            SIZING_CHECK(value.values_q4[0] == 2400 && value.values_q4[3] == 960 &&
                box.width == 250.0f && box.height == 60.0f);
        }
        else if (index == 11u)
        {
            SIZING_CHECK(value.values_q4[0] == 2400 && value.values_q4[3] == 960 &&
                box.width == 150.0f && box.height == 60.0f);
        }
        else if (index == 12u)
        {
            SIZING_CHECK(box.width == 400.0f && box.height == 200.0f);
        }
        else if (index == 13u)
        {
            SIZING_CHECK(value.values_q4[1] == 1600 && value.values_q4[3] == 640 &&
                box.x == 290.0f && box.y == 760.0f && box.width == 100.0f && box.height == 40.0f);
        }
        else if (index == 14u)
        {
            SIZING_CHECK(value.values_q4[1] == 1280 && box.width == 80.0f && box.y == 810.0f);
        }
        else if (index == 15u)
        {
            SIZING_CHECK(box.height == 116.0f && box.y == 810.0f);
        }
        else if (index == 16u)
        {
            SIZING_CHECK(value.values_q4[3] == 800 && value.kinds[3] == ATHENA_CSS2_SIZE_PERCENT &&
                box.height == 100.0f && box.y == 826.0f);
        }
        else if (index == 17u)
        {
            SIZING_CHECK(value.kinds[1] == ATHENA_CSS2_SIZE_NONE && box.width == 400.0f && box.y == 926.0f);
        }
        else
        {
            SIZING_CHECK(value.values_q4[0] == 0 && value.values_q4[1] == 0 &&
                value.values_q4[2] == 0 && value.values_q4[3] == 0 &&
                value.kinds[0] == ATHENA_CSS2_SIZE_AUTO && value.kinds[1] == ATHENA_CSS2_SIZE_NONE &&
                value.kinds[2] == ATHENA_CSS2_SIZE_AUTO && value.kinds[3] == ATHENA_CSS2_SIZE_NONE);
            if (index == 18u) { SIZING_CHECK(box.width == 100.0f && box.height == 16.0f && box.y == 942.0f); }
            else { SIZING_CHECK(box.width == 400.0f && box.height == 16.0f && box.y == 958.0f); }
        }
    }
    {
        athena_package_section_t section;
        athena_css2_sizing_t first;
        athena_css2_sizing_t original;
        athena_css2_sizing_t second;
        athena_css2_sizing_t query;
        uint8_t* records;
        SIZING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_SIZING, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.values_q4[0] = -1;
        memcpy(records, &first, sizeof(first));
        SIZING_CHECK(athena_css2_sizing(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        SIZING_CHECK(athena_css2_sizing(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        SIZING_CHECK(athena_css2_sizing(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SIZING_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_test_render_allocate(&pixels, SIZING_PIXEL_BYTES, 64u));
    SIZING_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        SIZING_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(stats.command_count == 40u && stats.batch_count == 36u && stats.draw_call_count == 36u);
    SIZING_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        SIZING_CHECK(output != 0);
        SIZING_CHECK(fwrite(pixels.data, 1u, SIZING_PIXEL_BYTES, output) == SIZING_PIXEL_BYTES);
        SIZING_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    SIZING_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_SIZING, 0u) ==
        ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    SIZING_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_SIZING, 1u) ==
        ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SIZING_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 sizing: min/max width/height, percent, auto, inherit, float and positioned clamps: success\n");
    return 0;
}
