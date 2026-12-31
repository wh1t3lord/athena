#include "../../support/render_test.h"

#define ACCEPTANCE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 visual acceptance check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ACCEPTANCE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint32_t acceptance_pixel(const athena_test_render_buffer_t* pixels, uint16_t x, uint16_t y)
{
    const uint8_t* data = pixels->data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
    return ((uint32_t)data[0] << 24u) | ((uint32_t)data[1] << 16u) |
        ((uint32_t)data[2] << 8u) | data[3];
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
    if (argc < 2 || argc > 3) return 1;
    ACCEPTANCE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ACCEPTANCE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_feature_extensions_t requirements;
        ACCEPTANCE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            ACCEPTANCE_CHECK(requirements.required_features[index] == 0u);
            ACCEPTANCE_CHECK(requirements.optional_features[index] == (index == 1u ? 28672u : 0u));
        }
    }
    {
        athena_css3_color_record_t color;
        athena_package_section_view_t backgrounds;
        athena_css3_border_radius_t radius;
        athena_css3_box_shadow_t shadow;
        ACCEPTANCE_CHECK(athena_css3_color(&semantic, 9u, 0u, 0, &color) == ATHENA_STATUS_SUCCESS &&
            color.rgba == 0x112233FFu);
        ACCEPTANCE_CHECK(athena_css3_color(&semantic, 9u, 1u, 0, &color) == ATHENA_STATUS_SUCCESS &&
            color.rgba == 0x445566FFu);
        ACCEPTANCE_CHECK(athena_css3_background_layers(&semantic, 9u, 0, &backgrounds) ==
            ATHENA_STATUS_SUCCESS && backgrounds.count == 2u);
        ACCEPTANCE_CHECK(athena_css3_border_radius(&semantic, 9u, 0, &radius) == ATHENA_STATUS_SUCCESS &&
            radius.horizontal[0] == 8.0f && radius.border_width_q4[0] == 32u);
        ACCEPTANCE_CHECK(athena_css3_box_shadow_at(&semantic, 0u, 0, &shadow) == ATHENA_STATUS_SUCCESS &&
            shadow.offset_x == 2.0f && shadow.offset_y == 3.0f && shadow.rgba == 0x040506FFu);
        {
            athena_feature_extension_t extension = athena_feature_extension_create();
            ACCEPTANCE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_BORDER_3, 0u) ==
                ATHENA_STATUS_SUCCESS);
            ACCEPTANCE_CHECK(athena_css3_border_radius(&semantic, 9u, &extension, &radius) ==
                ATHENA_STATUS_UNSUPPORTED_FEATURE);
            ACCEPTANCE_CHECK(athena_css3_background_layers(&semantic, 9u, &extension, &backgrounds) ==
                ATHENA_STATUS_SUCCESS);
            ACCEPTANCE_CHECK(athena_css3_color(&semantic, 9u, 0u, &extension, &color) == ATHENA_STATUS_SUCCESS);
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ACCEPTANCE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_test_render_allocate(&pixels, ACCEPTANCE_PIXEL_BYTES, 64u));
    ACCEPTANCE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ACCEPTANCE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(stats.command_count == 5u && stats.batch_count == 5u && stats.draw_call_count == 5u);
    ACCEPTANCE_CHECK(acceptance_pixel(&pixels, 1u, 16u) == 0x102030FFu);
    ACCEPTANCE_CHECK(acceptance_pixel(&pixels, 40u, 10u) == 0x030405FFu);
    ACCEPTANCE_CHECK(acceptance_pixel(&pixels, 68u, 20u) == 0x040506FFu);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ACCEPTANCE_CHECK(output != 0);
        ACCEPTANCE_CHECK(fwrite(pixels.data, 1u, ACCEPTANCE_PIXEL_BYTES, output) == ACCEPTANCE_PIXEL_BYTES);
        ACCEPTANCE_CHECK(fclose(output) == 0);
    }
    ACCEPTANCE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPTANCE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 visual acceptance: combined color/background/border package: success\n");
    return 0;
}
