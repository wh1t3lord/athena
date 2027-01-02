#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define DAMAGE_CHECK(expression) \
    if (!(expression)) { printf("Damage check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t actual_storage[64];
    ATHENA_ALIGNAS(64) uint8_t expected_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_paint_frame_t previous;
    athena_paint_frame_t current;
    athena_paint_frame_t snapshot;
    athena_test_render_io_t io;
    athena_render_context_t actual_context;
    athena_render_context_t expected_context;
    athena_render_target_t actual_target;
    athena_render_target_t expected_target;
    athena_test_render_buffer_t actual_pixels = {0, 0};
    athena_test_render_buffer_t expected_pixels = {0, 0};
    athena_render_config_t config = athena_render_config_create();
    athena_animation_playback_t playback = athena_animation_playback_create();
    athena_damage_rect_t rects[ATHENA_DAMAGE_MAX_REGIONS];
    athena_damage_t damage;
    athena_render_damage_stats_t damage_stats;
    if (argc != 3) return 1;
    config.clear_color = 0xFFFFFFFFu;
    DAMAGE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_paint_open_transition(&package, 0, &playback, 0, &previous) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_init(&actual_context, actual_storage,
        (uint32_t)sizeof(actual_storage), &config) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_init(&expected_context, expected_storage,
        (uint32_t)sizeof(expected_storage), &config) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_test_render_allocate(&actual_pixels, PIXEL_BYTES, 64u));
    DAMAGE_CHECK(athena_test_render_allocate(&expected_pixels, PIXEL_BYTES, 64u));
    DAMAGE_CHECK(athena_render_target_init(&actual_target, 640u, 480u, actual_pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_target_init(&expected_target, 640u, 480u, expected_pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_draw(&actual_context, &previous, &actual_target, 0) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_paint_snapshot(&previous, &snapshot) == ATHENA_STATUS_SUCCESS &&
        snapshot.layout.package == previous.layout.package && snapshot.commands.data == previous.commands.data);
    DAMAGE_CHECK(athena_animation_playback_set_time(&playback, 250u) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_paint_open_transition(&package, 0, &playback, 0, &current) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_draw(&expected_context, &current, &expected_target, 0) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_damage_compute(&previous, &current, rects,
        ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(damage.struct_version == ATHENA_DAMAGE_VERSION && damage.count == 1u &&
        damage.pixel_count == 6400u && damage.flags == 0u && rects[0].x == 100u && rects[0].y == 100u &&
        rects[0].width == 80u && rects[0].height == 80u);
    DAMAGE_CHECK(athena_render_draw_damage(&actual_context, &current, &actual_target, 0,
        &damage, &damage_stats) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(damage_stats.render.draw_call_count == 2u && damage_stats.region_count == 1u &&
        damage_stats.repainted_pixels == 6400u);
    DAMAGE_CHECK(athena_render_readback(&actual_context, &actual_target) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_readback(&expected_context, &expected_target) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(memcmp(actual_pixels.data, expected_pixels.data, PIXEL_BYTES) == 0);
    {
        const size_t offset = 100u * ATHENA_TEST_RENDER_STRIDE + 260u * 4u;
        DAMAGE_CHECK(actual_pixels.data[offset] == 0u && actual_pixels.data[offset + 1u] == 128u &&
            actual_pixels.data[offset + 2u] == 0u && actual_pixels.data[offset + 3u] == 255u);
    }
    DAMAGE_CHECK(athena_damage_compute(&current, &current, rects,
        ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) == ATHENA_STATUS_SUCCESS && damage.count == 0u &&
        damage.pixel_count == 0u);
    DAMAGE_CHECK(athena_render_draw_damage(&actual_context, &current, &actual_target, 0,
        &damage, &damage_stats) == ATHENA_STATUS_SUCCESS && damage_stats.render.draw_call_count == 0u &&
        damage_stats.repainted_pixels == 0u && memcmp(actual_pixels.data, expected_pixels.data, PIXEL_BYTES) == 0);
    DAMAGE_CHECK(athena_damage_compute(0, &current, rects, ATHENA_DAMAGE_MAX_REGIONS,
        0, &damage) == ATHENA_STATUS_SUCCESS && damage.count == 1u &&
        damage.flags == ATHENA_DAMAGE_FULL_REDRAW && damage.pixel_count == 640u * 480u &&
        rects[0].width == 640u && rects[0].height == 480u);
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        DAMAGE_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_DIRTY_PAINT, 0u) == ATHENA_STATUS_SUCCESS);
        DAMAGE_CHECK(athena_damage_compute(&previous, &current, rects,
            ATHENA_DAMAGE_MAX_REGIONS, &extension, &damage) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DAMAGE_CHECK(athena_render_draw_damage(&actual_context, &current, &actual_target,
            &extension, &damage, &damage_stats) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    DAMAGE_CHECK(athena_damage_compute(&previous, &current, rects,
        ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) == ATHENA_STATUS_SUCCESS);
    damage.count = 2u;
    damage.pixel_count = 12800u;
    rects[1] = rects[0];
    DAMAGE_CHECK(athena_render_draw_damage(&actual_context, &current, &actual_target, 0,
        &damage, &damage_stats) == ATHENA_STATUS_INVALID_ARGUMENT);
    DAMAGE_CHECK(athena_render_target_release(&actual_context, &actual_target) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_target_release(&expected_context, &expected_target) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_release(&actual_context) == ATHENA_STATUS_SUCCESS);
    DAMAGE_CHECK(athena_render_release(&expected_context) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        DAMAGE_CHECK(output != 0);
        DAMAGE_CHECK(fwrite(actual_pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        DAMAGE_CHECK(fclose(output) == 0);
    }
    athena_test_render_free(&actual_pixels);
    athena_test_render_free(&expected_pixels);
    printf("Dirty paint: one 80x80 region, exact full-frame RGBA, no-op and validation: success\n");
    return 0;
}
