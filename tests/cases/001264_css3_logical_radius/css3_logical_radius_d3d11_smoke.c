#include "../../support/render_test.h"
#include <stdio.h>

#define D3D_CHECK(expression) if (!(expression)) { \
    printf("CSS3 logical radius D3D11 check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)
#define RADIUS_PACKAGE_CAPACITY 32768u

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[RADIUS_PACKAGE_CAPACITY];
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
        ATHENA_ALIGNAS(64) uint8_t storage[64];
        athena_render_context_t context;
        D3D_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
            ATHENA_STATUS_NOT_COMPILED);
        printf("CSS3 logical radius D3D11: non-Windows compile-time rejection: success\n");
        return 0;
    }
#else
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t storage = {0, 0};
    athena_test_render_buffer_t pixels = {0, 0};
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    D3D_CHECK(athena_render_context_layout(&config, &context_bytes, &context_alignment) ==
        ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_test_render_allocate(&storage, context_bytes, context_alignment));
    D3D_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    D3D_CHECK(athena_render_init(&context, storage.data, context_bytes, &config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    D3D_CHECK(target.native_texture == 0 &&
        athena_render_target_release(&context, &target) == ATHENA_STATUS_INVALID_STATE);
    D3D_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&storage);
    athena_test_render_free(&pixels);
    printf("CSS3 logical radius D3D11: nonzero radius returns UNSUPPORTED_FEATURE: success\n");
    return 0;
#endif
}
