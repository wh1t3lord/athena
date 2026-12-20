#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#if defined(__cplusplus)
    #define ATHENA_TEST_MODE "C++"
#else
    #define ATHENA_TEST_MODE "C99"
#endif
#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    printf("reference offscreen %s check failed at line %d\n", \
        ATHENA_TEST_MODE, __LINE__); return 1; } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t package_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t context_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_target_t other_target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_status_t status;
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    uint32_t hash;
    const uint16_t points[6][2] = {{0u, 0u}, {10u, 10u}, {20u, 60u},
        {20u, 110u}, {20u, 145u}, {400u, 400u}};
    const uint32_t colors[6] = {0xFFFFFFFFu, 0x202020FFu, 0x404040FFu,
        0xFF0000FFu, 0x202020FFu, 0xFFFFFFFFu};
    if ((argc != 2) && (argc != 3)) return 1;
    ATHENA_TEST_CHECK(athena_test_render_open(argv[1], package_bytes,
        (uint32_t)sizeof(package_bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    ATHENA_TEST_CHECK(config.backend == ATHENA_RENDER_BACKEND_REFERENCE &&
        config.max_vertices == 16384u && config.scratch_bytes == 16384u * 24u);
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ATHENA_TEST_CHECK(athena_render_context_layout(&config, &context_bytes,
        &context_alignment) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(context_bytes == 64u && context_alignment == 64u);
    ATHENA_TEST_CHECK(athena_render_context_layout(0, &context_bytes,
        &context_alignment) == ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_render_init(&context, context_storage, 63u, &config) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_render_init(&context, context_storage + 1u, 64u,
        &config) == ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_render_init(&context, context_storage,
        (uint32_t)sizeof(context_storage), &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_target_init(0, 640u, 480u, 0, 0u, 0u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 0u, 480u, 0, 0u, 0u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, 0, 1u, 0u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) ==
        ATHENA_STATUS_INVALID_STATE);
    ATHENA_TEST_CHECK(athena_render_draw(&context, 0, &target, &stats) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    status = athena_render_draw(&context, &frame, &target, &stats);
    ATHENA_TEST_CHECK(status == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(stats.batch_count == 7u && stats.command_count == 15u &&
        stats.draw_call_count == 6u);
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    hash = athena_test_render_hash(&target);
    ATHENA_TEST_CHECK(hash == 0xB350F915u);
    for (uint16_t index = 0u; index < 6u; ++index)
    {
        ATHENA_TEST_CHECK(athena_test_render_pixel(&target, points[index][0],
            points[index][1], colors[index]));
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ATHENA_TEST_CHECK(output != 0);
        ATHENA_TEST_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES,
            output) == ATHENA_TEST_RENDER_PIXEL_BYTES);
        ATHENA_TEST_CHECK(fclose(output) == 0);
    }
    other_target = target;
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &other_target, &stats) ==
        ATHENA_STATUS_BUSY);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_INVALID_STATE);
    ATHENA_TEST_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_hash(&target) == hash);
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) ==
        ATHENA_STATUS_INVALID_STATE);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_INVALID_ARGUMENT);
    athena_test_render_free(&pixels);
    {
        athena_feature_set_t features = athena_get_compiled_features();
        ATHENA_TEST_CHECK(athena_feature_set_contains(&features,
            ATHENA_FEATURE_REFERENCE_RENDERER) != 0u);
    }
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    {
        const char* text = ATHENA_TEXT("RGBA8");
        ATHENA_TEST_CHECK(athena_text_view_from_z(text).size == 5u);
    }
#endif
    printf("athena reference offscreen %s smoke: success, FNV-1a 0x%08X\n",
        ATHENA_TEST_MODE, hash);
    return 0;
}
