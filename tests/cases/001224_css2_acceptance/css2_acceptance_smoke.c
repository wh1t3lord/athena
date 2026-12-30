#include "../../support/render_test.h"

#define ACCEPTANCE_CHECK(expression) \
    if (!(expression)) { printf("CSS2 acceptance check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ACCEPTANCE_TARGET_COUNT 6u
#define ACCEPTANCE_ORDER_COUNT 5u

static const char* const target_ids[ACCEPTANCE_TARGET_COUNT] = {
    "container", "float-left", "left-child", "float-right", "clear", "absolute"
};
static const float expected_rects[ACCEPTANCE_TARGET_COUNT][4] = {
    {0.0f, 0.0f, 400.0f, 100.0f}, {0.0f, 0.0f, 80.0f, 40.0f},
    {5.0f, 5.0f, 10.0f, 10.0f}, {320.0f, 0.0f, 80.0f, 40.0f},
    {0.0f, 40.0f, 400.0f, 20.0f}, {10.0f, 10.0f, 20.0f, 20.0f}
};
static const char* const order_ids[ACCEPTANCE_ORDER_COUNT] = {
    "clear", "float-left", "float-right", "absolute", "left-child"
};
static const int16_t expected_z[ACCEPTANCE_ORDER_COUNT] = {0, 1, 2, 3, 4};

static uint16_t acceptance_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t acceptance_box(const athena_layout_image_t* image, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < image->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(image, index, &box) && box.node_index == node) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_config_t session;
    athena_feature_extension_t extension;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    ACCEPTANCE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ACCEPTANCE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(semantic.nodes.count == 20u && semantic.rules.count == 8u &&
        frame.layout.boxes.count == 8u && frame.layout.texts.count == 5u &&
        frame.layout.glyphs.count == 5u && frame.commands.count == 10u &&
        frame.batches.count == 10u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        ACCEPTANCE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            ACCEPTANCE_CHECK(requirements.required_features[index] == 0u);
            ACCEPTANCE_CHECK(requirements.optional_features[index] == (index == 0u ? 0x3600u : 0u));
        }
    }
    for (index = 0u; index < ACCEPTANCE_TARGET_COUNT; ++index)
    {
        const uint16_t node = acceptance_node(&semantic, target_ids[index]);
        const uint16_t box_index = acceptance_box(&frame.layout, node);
        athena_layout_box_t box;
        ACCEPTANCE_CHECK(node != ATHENA_INVALID_ID16 && box_index != ATHENA_INVALID_ID16);
        ACCEPTANCE_CHECK(athena_layout_box(&frame.layout, box_index, &box));
        ACCEPTANCE_CHECK(box.node_index == node && box.x == expected_rects[index][0] &&
            box.y == expected_rects[index][1] && box.width == expected_rects[index][2] &&
            box.height == expected_rects[index][3]);
    }
    for (index = 0u; index < ACCEPTANCE_ORDER_COUNT; ++index)
    {
        const uint16_t node = acceptance_node(&semantic, order_ids[index]);
        athena_css2_stacking_t stacking;
        if (index == 0u)
        {
            ACCEPTANCE_CHECK(athena_css2_stacking(&semantic, node, &stacking) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
        else
        {
            ACCEPTANCE_CHECK(athena_css2_stacking(&semantic, node, &stacking) == ATHENA_STATUS_SUCCESS);
            ACCEPTANCE_CHECK(stacking.node_index == node && stacking.z_index == expected_z[index]);
        }
        if (index == 4u)
        {
            ACCEPTANCE_CHECK(stacking.parent_index == acceptance_node(&semantic, "float-left"));
        }
        {
            athena_paint_command_t first;
            athena_paint_command_t second;
            const uint16_t expected_node = acceptance_node(&semantic, order_ids[index]);
            ACCEPTANCE_CHECK(athena_paint_command(&frame, index * 2u, &first));
            ACCEPTANCE_CHECK(athena_paint_command(&frame, index * 2u + 1u, &second));
            ACCEPTANCE_CHECK(frame.layout.boxes.count > first.box_index && frame.layout.boxes.count > second.box_index);
            {
                athena_layout_box_t first_box;
                athena_layout_box_t second_box;
                ACCEPTANCE_CHECK(athena_layout_box(&frame.layout, first.box_index, &first_box));
                ACCEPTANCE_CHECK(athena_layout_box(&frame.layout, second.box_index, &second_box));
                ACCEPTANCE_CHECK(first_box.node_index == expected_node && second_box.node_index == expected_node);
            }
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ACCEPTANCE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ACCEPTANCE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(stats.command_count == 10u && stats.batch_count == 10u && stats.draw_call_count == 10u);
    ACCEPTANCE_CHECK(athena_test_render_pixel(&target, 40u, 20u, 0xFF0000FFu));
    ACCEPTANCE_CHECK(athena_test_render_pixel(&target, 340u, 20u, 0x00FF00FFu));
    ACCEPTANCE_CHECK(athena_test_render_pixel(&target, 200u, 50u, 0x0000FFFFu));
    ACCEPTANCE_CHECK(athena_test_render_pixel(&target, 15u, 15u, 0x000000FFu));
    ACCEPTANCE_CHECK(athena_test_render_pixel(&target, 7u, 7u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ACCEPTANCE_CHECK(output != 0);
        ACCEPTANCE_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        ACCEPTANCE_CHECK(fclose(output) == 0);
    }
    ACCEPTANCE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    session = athena_config_create();
    extension = athena_feature_extension_create();
    ACCEPTANCE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_POSITION, 0u) ==
        ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    ACCEPTANCE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_POSITION, 1u) ==
        ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    printf("CSS2 acceptance: float clearance and positioned stacking: success\n");
    return 0;
}
