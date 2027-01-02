#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define MEDIA_CHECK(expression) \
    if (!(expression)) { printf("Media variant check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    const uint16_t dimensions[12][2] = {{320,568},{360,800},{375,812},{390,844},{414,896},
        {768,1024},{1024,768},{1280,720},{1366,768},{1440,900},{1920,1080},{2560,1440}};
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint8_t index;
    if (argc != 14) return 1;
    config.clear_color = 0xFFFFFFFFu;
    MEDIA_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    MEDIA_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < 12u; ++index)
    {
        athena_media_variant_t variant;
        athena_media_environment_t environment = {dimensions[index][0], dimensions[index][1],
            256u, ATHENA_MEDIA_TYPE_SCREEN};
        const uint32_t pixel_bytes = (uint32_t)environment.width * environment.height * 4u;
        MEDIA_CHECK(athena_media_variant_at(&package, index, 0, &variant) == ATHENA_STATUS_SUCCESS &&
            variant.width == environment.width && variant.height == environment.height &&
            variant.resolution_q8 == 256u && variant.media_type == ATHENA_MEDIA_TYPE_SCREEN &&
            variant.directory_size == 7u * sizeof(athena_package_section_t));
        MEDIA_CHECK(athena_paint_open_media(&package, 0, &environment, 0, &frame) == ATHENA_STATUS_SUCCESS);
        MEDIA_CHECK(frame.layout.profile.viewport_width == environment.width &&
            frame.layout.profile.viewport_height == environment.height);
        MEDIA_CHECK(frame.commands.count == 15u && frame.batches.count == 15u);
        MEDIA_CHECK(athena_test_render_allocate(&pixels, pixel_bytes, 64u));
        MEDIA_CHECK(athena_render_target_init(&target, environment.width, environment.height,
            pixels.data, pixel_bytes, (uint32_t)environment.width * 4u) == ATHENA_STATUS_SUCCESS);
        MEDIA_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        const uint16_t expected_draw_calls = environment.width == 320u ? 12u : 15u;
        MEDIA_CHECK(stats.command_count == 15u && stats.batch_count == 15u &&
            stats.draw_call_count == expected_draw_calls);
        MEDIA_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        {
            FILE* output = fopen(argv[index + 2u], "wb");
            MEDIA_CHECK(output != 0);
            MEDIA_CHECK(fwrite(pixels.data, 1u, pixel_bytes, output) == pixel_bytes);
            MEDIA_CHECK(fclose(output) == 0);
        }
        MEDIA_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
        athena_test_render_free(&pixels);
    }
    {
        athena_media_environment_t missing = {641u, 480u, 256u, ATHENA_MEDIA_TYPE_SCREEN};
        athena_feature_extension_t extension = athena_feature_extension_create();
        MEDIA_CHECK(athena_paint_open_media(&package, 0, &missing, 0, &frame) == ATHENA_STATUS_PROFILE_MISMATCH);
        MEDIA_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_MEDIA_QUERIES_3, 0u) == ATHENA_STATUS_SUCCESS);
        missing.width = 320u;
        missing.height = 568u;
        MEDIA_CHECK(athena_paint_open_media(&package, 0, &missing, &extension,
            &frame) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    MEDIA_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    printf("Media variants: 12 exact viewport frames and missing/runtime rejection: success\n");
    return 0;
}
