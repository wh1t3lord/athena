#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_CONTROLS_D3D11_CHECK(expression) if (!(expression)) { \
    printf("html5.0 controls D3D11 check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t reference_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    if (argc != 2) return 1;
    HTML50_CONTROLS_D3D11_CHECK(athena_test_render_open(argv[1], bytes,
        (uint32_t)sizeof(bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    config.backend = ATHENA_RENDER_BACKEND_D3D11;
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_ALLOW_WARP |
        ATHENA_RENDER_RUNTIME_FORCE_WARP | ATHENA_RENDER_RUNTIME_BMP;
#if !defined(_WIN32)
    {
        athena_render_context_t context;
        HTML50_CONTROLS_D3D11_CHECK(athena_render_init(&context, reference_storage,
            (uint32_t)sizeof(reference_storage), &config) == ATHENA_STATUS_NOT_COMPILED);
        printf("html5.0 controls D3D11: NOT_COMPILED on non-Windows\n");
        return 0;
    }
#else
    athena_render_config_t reference_config = athena_render_config_create();
    athena_render_context_t reference;
    athena_render_context_t context;
    athena_render_target_t expected;
    athena_render_target_t target;
    athena_render_stats_t expected_stats;
    athena_render_stats_t stats;
    athena_test_render_buffer_t expected_pixels = {0, 0};
    athena_test_render_buffer_t actual_pixels = {0, 0};
    athena_test_render_buffer_t context_storage = {0, 0};
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    reference_config.clear_color = 0xFFFFFFFFu;
    HTML50_CONTROLS_D3D11_CHECK(athena_render_context_layout(&config, &context_bytes,
        &context_alignment) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_test_render_allocate(&context_storage, context_bytes,
        context_alignment));
    HTML50_CONTROLS_D3D11_CHECK(athena_test_render_allocate(&expected_pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    HTML50_CONTROLS_D3D11_CHECK(athena_test_render_allocate(&actual_pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    HTML50_CONTROLS_D3D11_CHECK(athena_render_init(&reference, reference_storage,
        (uint32_t)sizeof(reference_storage), &reference_config) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_target_init(&expected, 640u, 480u,
        expected_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_draw(&reference, &frame, &expected, &expected_stats) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_readback(&reference, &expected) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_init(&context, context_storage.data, context_bytes,
        &config) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_target_init(&target, 640u, 480u,
        actual_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    {
        const athena_status_t draw_status = athena_render_draw(&context, &frame, &target, &stats);
        if (draw_status != ATHENA_STATUS_SUCCESS)
            printf("html5.0 controls D3D11 draw status: %s\n", athena_status_string(draw_status));
        HTML50_CONTROLS_D3D11_CHECK(draw_status == ATHENA_STATUS_SUCCESS);
    }
    HTML50_CONTROLS_D3D11_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(stats.batch_count == expected_stats.batch_count &&
        stats.command_count == expected_stats.command_count &&
        stats.draw_call_count == expected_stats.draw_call_count &&
        stats.batch_count == 13u && stats.command_count == 19u && stats.draw_call_count == 13u);
    HTML50_CONTROLS_D3D11_CHECK(athena_test_render_hash(&expected) == 0xED077C05u &&
        athena_test_render_hash(&target) == athena_test_render_hash(&expected));
    HTML50_CONTROLS_D3D11_CHECK(memcmp(expected_pixels.data, actual_pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES) == 0);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_target_release(&reference, &expected) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_D3D11_CHECK(athena_render_release(&reference) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&context_storage);
    athena_test_render_free(&actual_pixels);
    athena_test_render_free(&expected_pixels);
    printf("html5.0 controls D3D11/reference parity: RGBA 0xED077C05, 13 draw calls: success\n");
    return 0;
#endif
}
