#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    printf("reference clips check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_paint_clip_t outer;
    athena_paint_clip_t nested;
    athena_paint_batch_t batch;
    athena_package_section_view_t commands;
    if (argc != 2) return 1;
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ATHENA_TEST_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_paint_clip(&frame, 0u, &outer) &&
        outer.parent == ATHENA_INVALID_ID16 && outer.depth == 0u &&
        outer.x == 12.0f && outer.y == 56.0f && outer.width == 616.0f &&
        outer.height == 64.0f);
    ATHENA_TEST_CHECK(athena_paint_clip(&frame, 1u, &nested) && nested.parent == 0u &&
        nested.depth == 1u && nested.x == 18.0f && nested.y == 144.0f &&
        nested.width == 32.0f && nested.height == 0.0f);
    ATHENA_TEST_CHECK(athena_paint_batch(&frame, 5u, &batch) && batch.clip_index == 1u &&
        athena_paint_commands(&frame, 5u, &commands) == ATHENA_STATUS_SUCCESS &&
        commands.count == 1u);
    ATHENA_TEST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(stats.batch_count == 7u && stats.command_count == 15u &&
        stats.draw_call_count == 6u);
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 11u, 56u, 0x202020FFu) &&
        athena_test_render_pixel(&target, 12u, 56u, 0x404040FFu) &&
        athena_test_render_pixel(&target, 20u, 120u, 0x202020FFu) &&
        athena_test_render_pixel(&target, 20u, 119u, 0xFF0000FFu));
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 17u, 108u, 0x404040FFu) &&
        athena_test_render_pixel(&target, 18u, 108u, 0xFF0000FFu) &&
        athena_test_render_pixel(&target, 49u, 108u, 0xFF0000FFu) &&
        athena_test_render_pixel(&target, 50u, 108u, 0x404040FFu));
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 20u, 145u, 0x202020FFu));
    ATHENA_TEST_CHECK(athena_test_render_hash(&target) == 0xB350F915u);
    ATHENA_TEST_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("athena reference clips smoke: success\n");
    return 0;
}
