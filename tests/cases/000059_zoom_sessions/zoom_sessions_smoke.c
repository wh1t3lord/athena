#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define SESSION_CHECK(expression) if (!(expression)) { \
    printf("zoom session check failed at line %d\n", __LINE__); return 1; } else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_zoom_config_t) == 8u,
    "zoom session state must remain exactly 8 bytes");

static int check_viewport(athena_zoom_config_t* zoom, uint16_t percent,
    uint16_t width, uint16_t height)
{
    uint16_t actual_width = 0u;
    uint16_t actual_height = 0u;
    return athena_zoom_set_percent(zoom, percent) == ATHENA_STATUS_SUCCESS &&
        athena_zoom_effective_viewport(zoom, 640u, 480u,
            &actual_width, &actual_height) == ATHENA_STATUS_SUCCESS &&
        actual_width == width && actual_height == height;
}

int main(int argc, char** argv)
{
    static const uint16_t ladder[19] = {
        25u, 33u, 50u, 67u, 75u, 80u, 90u, 100u, 110u, 125u, 133u, 140u,
        150u, 175u, 200u, 250u, 300u, 400u, 500u
    };
    static const uint16_t percentages[8] = {
        25u, 500u, 100u, 133u, 75u, 140u, 125u, 300u
    };
    static const uint16_t viewports[8][2] = {
        {2560u, 1920u}, {128u, 96u}, {640u, 480u}, {480u, 360u},
        {853u, 640u}, {457u, 342u}, {512u, 384u}, {213u, 160u}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t base;
    athena_paint_frame_t frames[2];
    athena_test_render_io_t io;
    athena_zoom_config_t sessions[2];
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    if (argc != 2) return 1;
    SESSION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &base, &io) == ATHENA_STATUS_SUCCESS);
    sessions[0] = athena_zoom_create();
    sessions[1] = athena_zoom_create();
    SESSION_CHECK(athena_zoom_set_percent(&sessions[0], 25u) == ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(athena_zoom_set_percent(&sessions[1], 500u) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < 2u; ++index)
    {
        SESSION_CHECK(athena_paint_open_zoom(&package, 0, &sessions[index],
            &frames[index]) == ATHENA_STATUS_SUCCESS);
        SESSION_CHECK(frames[index].reserved == sessions[index].percent);
        SESSION_CHECK(frames[index].commands.data >= package.payload &&
            frames[index].commands.data + frames[index].commands.size <=
            package.payload + package.payload_size);
    }
    SESSION_CHECK(frames[0].layout.profile.viewport_width == 2560u &&
        frames[1].layout.profile.viewport_width == 128u);
    SESSION_CHECK(athena_zoom_step(&sessions[0], -1) == 25u);
    for (index = 0u; index < 19u; ++index)
    {
        SESSION_CHECK(sessions[0].percent == ladder[index]);
        if (index + 1u != 19u)
        {
            SESSION_CHECK(athena_zoom_step(&sessions[0], 1) == ladder[index + 1u]);
        }
    }
    SESSION_CHECK(athena_zoom_step(&sessions[0], 1) == 500u);
    for (index = 18u; index != 0u; --index)
    {
        SESSION_CHECK(athena_zoom_step(&sessions[0], -1) == ladder[index - 1u]);
    }
    SESSION_CHECK(athena_zoom_step(&sessions[0], -1) == 25u);
    SESSION_CHECK(athena_zoom_reset(&sessions[0]) == ATHENA_STATUS_SUCCESS &&
        sessions[0].percent == 100u);
    SESSION_CHECK(check_viewport(&sessions[0], 25u, 2560u, 1920u));
    SESSION_CHECK(check_viewport(&sessions[0], 33u, 1920u, 1440u));
    SESSION_CHECK(check_viewport(&sessions[0], 67u, 960u, 720u));
    SESSION_CHECK(check_viewport(&sessions[0], 133u, 480u, 360u));
    SESSION_CHECK(check_viewport(&sessions[0], 140u, 457u, 342u));
    SESSION_CHECK(check_viewport(&sessions[0], 150u, 426u, 320u));
    SESSION_CHECK(check_viewport(&sessions[0], 400u, 160u, 120u));
    SESSION_CHECK(check_viewport(&sessions[0], 500u, 128u, 96u));
    SESSION_CHECK(athena_zoom_set_percent(&sessions[0], 24u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    SESSION_CHECK(athena_zoom_set_percent(&sessions[0], 501u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    for (index = 0u; index < 2048u; ++index)
    {
        const uint16_t selected = (uint16_t)(index % 8u);
        athena_paint_frame_t frame;
        const uint16_t other = (uint16_t)(index % 2u);
        SESSION_CHECK(athena_zoom_set_percent(&sessions[other],
            percentages[selected]) == ATHENA_STATUS_SUCCESS);
        SESSION_CHECK(athena_paint_open_zoom(&package, 0, &sessions[other],
            &frame) == ATHENA_STATUS_SUCCESS);
        if (frame.layout.profile.viewport_width != viewports[selected][0] ||
            frame.layout.profile.viewport_height != viewports[selected][1])
        {
            printf("selected %u: got %ux%u, expected %ux%u\n", (unsigned int)percentages[selected],
                (unsigned int)frame.layout.profile.viewport_width,
                (unsigned int)frame.layout.profile.viewport_height,
                (unsigned int)viewports[selected][0], (unsigned int)viewports[selected][1]);
            return 1;
        }
    }
    SESSION_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    SESSION_CHECK(athena_zoom_set_percent(&sessions[0], 500u) ==
        ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(athena_zoom_set_enabled(&sessions[0], 0u) == ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(athena_paint_open_zoom(&package, 0, &sessions[0], &frames[0]) ==
        ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(frames[0].flags == 0u && frames[0].layout.profile.viewport_width == 640u &&
        sessions[0].percent == 500u && sessions[1].percent == 300u &&
        frames[1].layout.profile.viewport_width == 128u);
    SESSION_CHECK(athena_zoom_set_enabled(&sessions[0], 1u) == ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(athena_paint_open_zoom(&package, 0, &sessions[0], &frames[0]) ==
        ATHENA_STATUS_SUCCESS && frames[0].reserved == 500u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SESSION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    SESSION_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    for (index = 0u; index < 96u; ++index)
    {
        const uint16_t percent = index % 3u == 0u ? 25u :
            (index % 3u == 1u ? 500u : 100u);
        const uint32_t expected = index % 3u == 0u ? 0x9982A5C5u :
            (index % 3u == 1u ? 0x621C31C5u : 0x1840DDC5u);
        athena_paint_frame_t frame;
        SESSION_CHECK(athena_zoom_set_percent(&sessions[index % 2u], percent) ==
            ATHENA_STATUS_SUCCESS);
        SESSION_CHECK(athena_paint_open_zoom(&package, 0, &sessions[index % 2u],
            &frame) == ATHENA_STATUS_SUCCESS);
        SESSION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
            ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
        target.flags = (uint16_t)(percent == 100u ? 0u :
            (unsigned int)ATHENA_RENDER_TARGET_ZOOMED);
        SESSION_CHECK(athena_render_draw(&context, &frame, &target, 0) ==
            ATHENA_STATUS_SUCCESS);
        SESSION_CHECK(athena_test_render_hash(&target) == expected);
        SESSION_CHECK(athena_render_target_release(&context, &target) ==
            ATHENA_STATUS_SUCCESS);
    }
    SESSION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("zoom sessions: 19 steps, 2048 lookups, 96 alternating renders, bounded storage: success\n");
    return 0;
}
