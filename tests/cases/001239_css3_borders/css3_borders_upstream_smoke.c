#include "../../support/render_test.h"

#define UPSTREAM_CHECK(expression) \
    if (!(expression)) { printf("CSS3 borders upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UPSTREAM_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint32_t upstream_pixel(const athena_test_render_buffer_t* pixels, uint16_t x, uint16_t y)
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
    uint8_t clip = 0u;
    if (argc < 3 || argc > 4) return 1;
    if (strcmp(argv[2], "clip") == 0) clip = 1u;
    else if (strcmp(argv[2], "shadow") != 0) return 1;
    UPSTREAM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    UPSTREAM_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UPSTREAM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_test_render_allocate(&pixels, UPSTREAM_PIXEL_BYTES, 64u));
    UPSTREAM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        UPSTREAM_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    if (clip == 0u)
    {
        athena_css3_border_radius_t radius;
        athena_css3_box_shadow_t shadow;
        UPSTREAM_CHECK(stats.command_count == 2u && stats.batch_count == 2u && stats.draw_call_count == 2u);
        UPSTREAM_CHECK(athena_css3_border_radius_at(&semantic, 0u, 0, &radius) == ATHENA_STATUS_SUCCESS);
        UPSTREAM_CHECK(athena_css3_box_shadow_at(&semantic, 0u, 0, &shadow) == ATHENA_STATUS_SUCCESS);
        UPSTREAM_CHECK(radius.horizontal[0] == 1.0f && radius.vertical[0] == 1.0f && shadow.spread == 149.0f);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 157u, 165u) == 0x000000FFu);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 10u, 165u) == 0x000000FFu);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 5u, 5u) == 0xFFFFFFFFu);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 400u, 400u) == 0xFFFFFFFFu);
    }
    else
    {
        uint32_t green = 0u;
        UPSTREAM_CHECK(stats.command_count == 31u && stats.batch_count == 7u && stats.draw_call_count == 7u);
        for (uint16_t y = 0u; y < 360u; ++y)
        {
            for (uint16_t x = 0u; x < 400u; ++x)
            {
                const uint32_t pixel = upstream_pixel(&pixels, x, y);
                UPSTREAM_CHECK(pixel != 0xFF0000FFu);
                if (pixel == 0x008000FFu) ++green;
            }
        }
        UPSTREAM_CHECK(green > 1000u);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 80u, 80u) == 0x008000FFu);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 80u, 230u) == 0x008000FFu);
        UPSTREAM_CHECK(upstream_pixel(&pixels, 400u, 400u) == 0xFFFFFFFFu);
    }
    if (argc == 4)
    {
        FILE* output = fopen(argv[3], "wb");
        UPSTREAM_CHECK(output != 0);
        UPSTREAM_CHECK(fwrite(pixels.data, 1u, UPSTREAM_PIXEL_BYTES, output) == UPSTREAM_PIXEL_BYTES);
        UPSTREAM_CHECK(fclose(output) == 0);
    }
    UPSTREAM_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    UPSTREAM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 borders upstream %s: success\n", clip != 0u ? "clip" : "shadow");
    return 0;
}
