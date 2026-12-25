#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define WRAP_CHECK(expression) if (!(expression)) { \
    printf("wrapping check failed at line %d\n", __LINE__); return 1; } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t base;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_zoom_config_t zoom = athena_zoom_create();
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_layout_box_t box;
    uint16_t percent;
    uint16_t lines = 0u;
    uint16_t index;
    float previous_y = -1.0f;
    if (argc != 4) return 1;
    percent = (uint16_t)strtoul(argv[2], 0, 10);
    if ((percent != 100u) && (percent != 125u)) return 1;
    WRAP_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &base, &io) == ATHENA_STATUS_SUCCESS);
    WRAP_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    WRAP_CHECK(athena_zoom_set_percent(&zoom, percent) == ATHENA_STATUS_SUCCESS);
    WRAP_CHECK(athena_paint_open_zoom(&package, 0, &zoom, &frame) ==
        ATHENA_STATUS_SUCCESS);
    WRAP_CHECK(frame.layout.profile.viewport_width ==
        (percent == 100u ? 640u : 512u));
    WRAP_CHECK(frame.layout.profile.viewport_height ==
        (percent == 100u ? 480u : 384u));
    WRAP_CHECK(athena_layout_box(&frame.layout, 2u, &box) &&
        box.x == 0.0f && box.y == 0.0f &&
        box.width == (float)frame.layout.profile.viewport_width &&
        box.height == 96.0f && box.background == 0x204060FFu);
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        WRAP_CHECK(athena_layout_text(&frame.layout, index, &text));
        WRAP_CHECK(text.color == 0u && text.font_size == 16u);
        if (text.y != previous_y)
        {
            ++lines;
            previous_y = text.y;
        }
    }
    WRAP_CHECK(lines == (percent == 100u ? 3u : 6u));
    config.clear_color = 0xFFFFFFFFu;
    WRAP_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    WRAP_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    WRAP_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    target.flags = (uint16_t)(percent == 100u ? 0u :
        (unsigned int)ATHENA_RENDER_TARGET_ZOOMED);
    WRAP_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    WRAP_CHECK(athena_test_render_pixel(&target, 0u, 0u, 0x204060FFu));
    WRAP_CHECK(athena_test_render_pixel(&target, 639u,
        percent == 100u ? 95u : 119u, 0x204060FFu));
    WRAP_CHECK(athena_test_render_pixel(&target, 0u,
        percent == 100u ? 96u : 120u, 0xFFFFFFFFu));
    if (athena_render_target_release(&context, &target) != ATHENA_STATUS_SUCCESS ||
        athena_render_release(&context) != ATHENA_STATUS_SUCCESS)
    {
        return 1;
    }
    if (argv[3][0] != '-')
    {
        FILE* output = fopen(argv[3], "wb");
        WRAP_CHECK(output != 0);
        WRAP_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES,
            output) == ATHENA_TEST_RENDER_PIXEL_BYTES);
        WRAP_CHECK(fclose(output) == 0);
    }
    printf("wrapping %u: %u lines, RGBA FNV-1a 0x%08X\n",
        (unsigned int)percent, (unsigned int)lines,
        athena_bake_content_id(pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES));
    athena_test_render_free(&pixels);
    return 0;
}
