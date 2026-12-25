#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define ZOOM_CHECK(expression) if (!(expression)) { \
    printf("zoom check failed at line %d\n", __LINE__); return 1; } else ((void)0)

static float zoom_ratio(uint16_t percent)
{
    if (percent == 33u) return 1.0f / 3.0f;
    if (percent == 67u) return 2.0f / 3.0f;
    if (percent == 133u) return 4.0f / 3.0f;
    if (percent == 140u) return 7.0f / 5.0f;
    return (float)percent / 100.0f;
}

static uint16_t zoom_snap(float value)
{
    return value <= 0.0f ? 0u : (value >= 640.0f ? 640u : (uint16_t)(value + 0.5f));
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t base;
    athena_paint_frame_t frame;
    athena_paint_frame_t other_frame;
    athena_test_render_io_t io;
    athena_zoom_config_t zoom;
    athena_zoom_config_t other;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_paint_command_t parent;
    athena_paint_command_t child_a;
    athena_paint_command_t child_b;
    uint16_t viewport_width;
    uint16_t viewport_height;
    uint16_t percent;
    char* end = 0;
    unsigned long requested;
    float scale;
    uint16_t px;
    uint16_t py;
    uint16_t bx;
    uint16_t by;
    uint16_t clip_right;
    if ((argc < 3) || (argc > 4)) return 1;
    requested = strtoul(argv[2], &end, 10);
    if ((end == argv[2]) || (*end != '\0') || (requested < 25u) ||
        (requested > 500u)) return 1;
    percent = (uint16_t)requested;
    ZOOM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &base, &io) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    zoom = athena_zoom_create();
    other = athena_zoom_create();
    ZOOM_CHECK(zoom.percent == 100u && other.percent == 100u && zoom.enabled == 1u);
    ZOOM_CHECK(athena_zoom_set_percent(&zoom, percent) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_paint_open_zoom(&package, 0, &zoom, &frame) ==
        ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_paint_open_zoom(&package, 0, &other, &other_frame) ==
        ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(other_frame.layout.profile.viewport_width == 640u &&
        other_frame.layout.profile.viewport_height == 480u);
    ZOOM_CHECK(athena_zoom_effective_viewport(&zoom, 640u, 480u,
        &viewport_width, &viewport_height) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(frame.layout.profile.viewport_width == viewport_width &&
        frame.layout.profile.viewport_height == viewport_height);
    ZOOM_CHECK(frame.layout.boxes.count == 5u && frame.layout.texts.count == 0u &&
        frame.layout.glyphs.count == 0u && frame.commands.count == 3u &&
        frame.batches.count == 2u && frame.clips.count == 1u);
    ZOOM_CHECK(athena_paint_command(&frame, 0u, &parent) &&
        athena_paint_command(&frame, 1u, &child_a) &&
        athena_paint_command(&frame, 2u, &child_b));
    ZOOM_CHECK(parent.kind == ATHENA_PAINT_RECT && parent.x == 16.0f &&
        parent.y == 16.0f && parent.width == 256.0f && parent.height == 128.0f &&
        parent.color == 0x204060FFu);
    ZOOM_CHECK(child_a.kind == ATHENA_PAINT_RECT && child_a.width == 400.0f &&
        child_a.height == 64.0f && child_a.color == 0xFF4000FFu);
    ZOOM_CHECK(child_b.kind == ATHENA_PAINT_IMAGE && child_b.x == 24.0f &&
        child_b.y == 88.0f && child_b.width == 64.0f && child_b.height == 32.0f);
    if (percent == 100u)
    {
        ZOOM_CHECK(frame.flags == 0u && frame.reserved == 0u);
        ZOOM_CHECK(memcmp(frame.layout.boxes.data, base.layout.boxes.data,
            frame.layout.boxes.size) == 0);
        ZOOM_CHECK(memcmp(frame.commands.data, base.commands.data,
            frame.commands.size) == 0);
    }
    else
    {
        ZOOM_CHECK(frame.flags == ATHENA_PAINT_FRAME_ZOOMED && frame.reserved == percent);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ZOOM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ZOOM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    if (percent != 100u)
    {
        ZOOM_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        target.flags = ATHENA_RENDER_TARGET_ZOOMED;
        ZOOM_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    ZOOM_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_INVALID_STATE);
    ZOOM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ZOOM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    target.flags = (uint16_t)(percent == 100u ? 0u :
        (unsigned int)ATHENA_RENDER_TARGET_ZOOMED);
    ZOOM_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(stats.command_count == 3u && stats.batch_count == 2u &&
        stats.draw_call_count == 2u);
    ZOOM_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    scale = zoom_ratio(percent);
    px = zoom_snap(16.0f * scale);
    py = zoom_snap(16.0f * scale);
    bx = zoom_snap(24.0f * scale);
    by = zoom_snap(88.0f * scale);
    clip_right = zoom_snap(272.0f * scale);
    ZOOM_CHECK(athena_test_render_pixel(&target, 0u, 0u, 0xFFFFFFFFu));
    if ((px < 640u) && (py < 480u))
    {
        ZOOM_CHECK(athena_test_render_pixel(&target, px, py, 0xFF4000FFu));
    }
    if ((bx < 640u) && (by < 480u))
    {
        ZOOM_CHECK(athena_test_render_pixel(&target, bx, by, 0x40C080FFu));
    }
    if ((clip_right < 640u) && (py < 480u))
    {
        ZOOM_CHECK(athena_test_render_pixel(&target, clip_right, py, 0xFFFFFFFFu));
    }
    if (argc == 4)
    {
        FILE* output = fopen(argv[3], "wb");
        ZOOM_CHECK(output != 0);
        ZOOM_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES,
            output) == ATHENA_TEST_RENDER_PIXEL_BYTES);
        ZOOM_CHECK(fclose(output) == 0);
    }
    printf("zoom %u: CSS %ux%u, target 640x480, RGBA FNV-1a 0x%08X\n",
        (unsigned int)percent, (unsigned int)viewport_width,
        (unsigned int)viewport_height, athena_test_render_hash(&target));
    ZOOM_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    zoom = athena_zoom_create();
    ZOOM_CHECK(athena_zoom_set_percent(&zoom, 101u) == ATHENA_STATUS_SUCCESS);
    ZOOM_CHECK(athena_paint_open_zoom(&package, 0, &zoom, &frame) ==
        ATHENA_STATUS_PROFILE_MISMATCH);
    return 0;
}
