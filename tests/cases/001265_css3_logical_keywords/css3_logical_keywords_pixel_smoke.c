#include "../../support/render_test.h"
#include <stdio.h>

#define PIXEL_CHECK(expression) \
    if (!(expression)) { printf("CSS3 logical keywords pixel check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define KEYWORD_PACKAGE_CAPACITY 32768u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[KEYWORD_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    if (argc != 3) return 1;
    PIXEL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    PIXEL_CHECK(frame.layout.glyphs.count == 0u && frame.layout.texts.count == 0u &&
        frame.commands.count == 8u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PIXEL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    PIXEL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        PIXEL_CHECK(output != 0);
        PIXEL_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        PIXEL_CHECK(fclose(output) == 0);
    }
    PIXEL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 logical keywords pixels: floats and inline-block alignment: success\n");
    return 0;
}
