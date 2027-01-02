#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define ANIMATION_PACKAGE_CAPACITY 65536u
#define D3D_CHECK(expression) if (!(expression)) { \
    printf("Animation D3D11 check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ANIMATION_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t reference_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    if (argc != 2) return 1;
    D3D_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    config.backend = ATHENA_RENDER_BACKEND_D3D11;
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_ALLOW_WARP | ATHENA_RENDER_RUNTIME_FORCE_WARP;
#if !defined(_WIN32)
    {
        athena_render_context_t context;
        D3D_CHECK(athena_render_init(&context, reference_storage,
            (uint32_t)sizeof(reference_storage), &config) == ATHENA_STATUS_NOT_COMPILED);
        printf("Animation D3D11: non-Windows compile-time rejection: success\n");
        return 0;
    }
#else
    const uint32_t times[6] = {0u, 250u, 500u, 750u, 1000u, 1250u};
    athena_animation_playback_t playback = athena_animation_playback_create();
    athena_render_config_t reference_config = athena_render_config_create();
    athena_render_context_t reference;
    athena_render_context_t context;
    athena_render_target_t expected;
    athena_render_target_t actual;
    athena_test_render_buffer_t expected_pixels = {0, 0};
    athena_test_render_buffer_t actual_pixels = {0, 0};
    athena_test_render_buffer_t context_storage = {0, 0};
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    uint8_t time_index;
    reference_config.clear_color = 0xFFFFFFFFu;
    reference_config.runtime_flags = 0u;
    D3D_CHECK(athena_render_context_layout(&config, &context_bytes, &context_alignment) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_test_render_allocate(&context_storage, context_bytes, context_alignment));
    D3D_CHECK(athena_test_render_allocate(&expected_pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    D3D_CHECK(athena_test_render_allocate(&actual_pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    D3D_CHECK(athena_render_init(&reference, reference_storage,
        (uint32_t)sizeof(reference_storage), &reference_config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_init(&expected, 640u, 480u,
        expected_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_init(&context, context_storage.data, context_bytes, &config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_init(&actual, 640u, 480u,
        actual_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    for (time_index = 0u; time_index < 6u; ++time_index)
    {
        athena_render_stats_t expected_stats;
        athena_render_stats_t actual_stats;
        D3D_CHECK(athena_animation_playback_set_time(&playback, times[time_index]) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_paint_open_animation(&package, 0, &playback, 0, &frame) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_draw(&reference, &frame, &expected, &expected_stats) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_readback(&reference, &expected) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_draw(&context, &frame, &actual, &actual_stats) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_readback(&context, &actual) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(actual_stats.command_count == 12u && actual_stats.batch_count == 12u &&
            actual_stats.draw_call_count == 12u && actual_stats.command_count == expected_stats.command_count &&
            actual_stats.batch_count == expected_stats.batch_count &&
            actual_stats.draw_call_count == expected_stats.draw_call_count &&
            memcmp(expected_pixels.data, actual_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES) == 0);
    }
    D3D_CHECK(athena_render_target_release(&context, &actual) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_release(&reference, &expected) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_release(&reference) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&context_storage);
    athena_test_render_free(&actual_pixels);
    athena_test_render_free(&expected_pixels);
    printf("Animation D3D11: six frames, reference parity, 12 draw calls: success\n");
    return 0;
#endif
}
