#include "../../support/render_test.h"
#include <stdio.h>

#define PIXEL_CHECK(expression) \
    if (!(expression)) { printf("CSS3 lists pixel check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    uint16_t markers = 0u;
    if (argc != 3) return 1;
    {
        const athena_status_t status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            athena_layout_image_t probe;
            const athena_status_t layout_status = athena_layout_open(&package, 0, &probe);
            printf("Lists pixel open: %s; layout: %s\n", athena_status_string(status),
                athena_status_string(layout_status));
            if (layout_status == ATHENA_STATUS_SUCCESS)
                for (index = 0u; index < probe.texts.count; ++index)
                {
                    athena_layout_text_t text;
                    memcpy(&text, probe.texts.data + (size_t)index * sizeof(text), sizeof(text));
                    printf("text %u flags=%u glyphs=%u font=%u reserved=%u\n", (unsigned)index,
                        (unsigned)text.flags, (unsigned)text.glyph_count, (unsigned)text.font_size,
                        (unsigned)text.reserved);
                }
        }
        PIXEL_CHECK(status == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    }
    if (frame.layout.glyphs.count != 21u) printf("Pixel glyph count=%u\n",
        (unsigned)frame.layout.glyphs.count);
    PIXEL_CHECK(frame.layout.glyphs.count == 21u);
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        memcpy(&text, frame.layout.texts.data + (size_t)index * sizeof(text), sizeof(text));
        if ((text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) != 0u) ++markers;
    }
    PIXEL_CHECK(markers == 5u);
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
    printf("CSS3 lists pixel: 5 markers, 21 glyphs and RGBA output: success\n");
    return 0;
}
