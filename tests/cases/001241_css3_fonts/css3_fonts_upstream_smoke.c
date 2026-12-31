#include "../../support/render_test.h"

#define UPSTREAM_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fonts upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UPSTREAM_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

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
    UPSTREAM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    UPSTREAM_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        uint8_t supported = 0u;
        UPSTREAM_CHECK(athena_css3_supports(athena_text_view_make("font-kerning", 12u),
            athena_text_view_make("auto", 4u), 0, &supported) == ATHENA_STATUS_SUCCESS && supported != 0u);
        UPSTREAM_CHECK(athena_css3_supports(athena_text_view_make("font-kerning", 12u),
            athena_text_view_make("none", 4u), 0, &supported) == ATHENA_STATUS_SUCCESS && supported != 0u);
        UPSTREAM_CHECK(athena_css3_supports(athena_text_view_make("font-kerning", 12u),
            athena_text_view_make("bogus", 5u), 0, &supported) == ATHENA_STATUS_SUCCESS && supported == 0u);
        UPSTREAM_CHECK(athena_css3_condition_rule_active(&semantic, 1u,
            athena_text_view_make("screen", 6u), 0, &supported) == ATHENA_STATUS_SUCCESS && supported != 0u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UPSTREAM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_test_render_allocate(&pixels, UPSTREAM_PIXEL_BYTES, 64u));
    UPSTREAM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        UPSTREAM_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(stats.command_count == 22u && stats.batch_count == 2u && stats.draw_call_count == 2u);
    for (uint16_t y = 76u; y < 100u; ++y)
        for (uint16_t x = 28u; x < 100u; ++x)
        {
            const uint8_t* pixel = pixels.data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
            UPSTREAM_CHECK(pixel[0] == 0u && pixel[1] == 128u && pixel[2] == 0u && pixel[3] == 255u);
        }
    UPSTREAM_CHECK(pixels.data[0] == 255u && pixels.data[1] == 255u && pixels.data[2] == 255u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        UPSTREAM_CHECK(output != 0);
        UPSTREAM_CHECK(fwrite(pixels.data, 1u, UPSTREAM_PIXEL_BYTES, output) == UPSTREAM_PIXEL_BYTES);
        UPSTREAM_CHECK(fclose(output) == 0);
    }
    UPSTREAM_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 fonts upstream kerning supports: success\n");
    return 0;
}
