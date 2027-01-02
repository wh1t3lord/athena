#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define D3D_CHECK(expression) if (!(expression)) { \
    printf("Damage D3D11 check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t expected_storage[64];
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
        D3D_CHECK(athena_render_init(&context, expected_storage,
            (uint32_t)sizeof(expected_storage), &config) == ATHENA_STATUS_NOT_COMPILED);
        printf("Damage D3D11: non-Windows compile-time rejection: success\n");
        return 0;
    }
#else
    const uint32_t times[7] = {0u, 250u, 500u, 750u, 1000u, 1250u, 1750u};
    athena_animation_playback_t playback = athena_animation_playback_create();
    athena_render_config_t expected_config = athena_render_config_create();
    athena_render_context_t expected_context;
    athena_render_context_t actual_context;
    athena_render_target_t expected_target;
    athena_render_target_t actual_target;
    athena_test_render_buffer_t expected_pixels = {0, 0};
    athena_test_render_buffer_t actual_pixels = {0, 0};
    athena_test_render_buffer_t context_storage = {0, 0};
    athena_paint_frame_t previous;
    athena_paint_frame_t current;
    athena_damage_rect_t rects[ATHENA_DAMAGE_MAX_REGIONS];
    athena_damage_t damage;
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    uint8_t time_index;
    expected_config.clear_color = 0xFFFFFFFFu;
    D3D_CHECK(athena_render_context_layout(&config, &context_bytes, &context_alignment) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_test_render_allocate(&context_storage, context_bytes, context_alignment));
    D3D_CHECK(athena_test_render_allocate(&expected_pixels, PIXEL_BYTES, 64u));
    D3D_CHECK(athena_test_render_allocate(&actual_pixels, PIXEL_BYTES, 64u));
    D3D_CHECK(athena_render_init(&expected_context, expected_storage,
        (uint32_t)sizeof(expected_storage), &expected_config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_init(&expected_target, 640u, 480u,
        expected_pixels.data, PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_init(&actual_context, context_storage.data, context_bytes, &config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_init(&actual_target, 640u, 480u,
        actual_pixels.data, PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_paint_open_transition(&package, 0, &playback, 0, &previous) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_draw(&actual_context, &previous, &actual_target, 0) == ATHENA_STATUS_SUCCESS);
    for (time_index = 1u; time_index < 7u; ++time_index)
    {
        athena_render_damage_stats_t damage_stats;
        athena_render_stats_t expected_stats;
        D3D_CHECK(athena_animation_playback_set_time(&playback, times[time_index]) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_paint_open_transition(&package, 0, &playback, 0, &current) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_damage_compute(&previous, &current, rects,
            ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) == ATHENA_STATUS_SUCCESS && damage.count == 1u &&
            damage.pixel_count == 6400u && rects[0].x == 100u && rects[0].y == 100u &&
            rects[0].width == 80u && rects[0].height == 80u);
        D3D_CHECK(athena_render_draw(&expected_context, &current, &expected_target,
            &expected_stats) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_draw_damage(&actual_context, &current, &actual_target, 0,
            &damage, &damage_stats) == ATHENA_STATUS_SUCCESS && damage_stats.render.draw_call_count == 2u &&
            damage_stats.repainted_pixels == 6400u && damage_stats.region_count == 1u);
        D3D_CHECK(athena_render_readback(&actual_context, &actual_target) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_readback(&expected_context, &expected_target) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(expected_stats.draw_call_count == 2u &&
            memcmp(expected_pixels.data, actual_pixels.data, PIXEL_BYTES) == 0);
        D3D_CHECK(athena_paint_snapshot(&current, &previous) == ATHENA_STATUS_SUCCESS);
    }
    D3D_CHECK(athena_render_target_release(&actual_context, &actual_target) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_release(&expected_context, &expected_target) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_release(&actual_context) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_release(&expected_context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&context_storage);
    athena_test_render_free(&actual_pixels);
    athena_test_render_free(&expected_pixels);
    printf("Damage D3D11: six incremental transitions, exact full-frame parity: success\n");
    return 0;
#endif
}
