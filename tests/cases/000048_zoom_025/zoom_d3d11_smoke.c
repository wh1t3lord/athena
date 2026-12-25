#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define D3D_CHECK(expression) if (!(expression)) { \
    printf("zoom D3D11 check failed at line %d\n", __LINE__); return 1; } else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t reference_storage[64];
    athena_package_t package;
    athena_paint_frame_t base;
    athena_test_render_io_t io;
    athena_render_config_t reference_config = athena_render_config_create();
    athena_render_config_t d3d_config = athena_render_config_create();
    athena_render_context_t reference;
    athena_render_context_t d3d;
    athena_test_render_buffer_t d3d_storage = {0, 0};
    athena_test_render_buffer_t reference_pixels = {0, 0};
    athena_test_render_buffer_t d3d_pixels = {0, 0};
    uint32_t storage_bytes = 0u;
    uint16_t alignment = 0u;
    uint16_t index;
    if (argc != 2) return 1;
    D3D_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &base, &io) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    reference_config.clear_color = 0xFFFFFFFFu;
    d3d_config.clear_color = 0xFFFFFFFFu;
    d3d_config.backend = ATHENA_RENDER_BACKEND_D3D11;
    d3d_config.runtime_flags = (uint8_t)(d3d_config.runtime_flags |
        ATHENA_RENDER_RUNTIME_FORCE_WARP);
    D3D_CHECK(athena_render_init(&reference, reference_storage,
        (uint32_t)sizeof(reference_storage), &reference_config) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_context_layout(&d3d_config, &storage_bytes, &alignment) ==
        ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_test_render_allocate(&d3d_storage, storage_bytes, alignment));
    D3D_CHECK(athena_render_init(&d3d, d3d_storage.data, storage_bytes, &d3d_config) ==
        ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_test_render_allocate(&reference_pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    D3D_CHECK(athena_test_render_allocate(&d3d_pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    for (index = 0u; index < 3u; ++index)
    {
        const uint16_t percent = index == 0u ? 25u : (index == 1u ? 133u : 500u);
        athena_zoom_config_t zoom = athena_zoom_create();
        athena_paint_frame_t frame;
        athena_render_target_t reference_target;
        athena_render_target_t d3d_target;
        D3D_CHECK(athena_zoom_set_percent(&zoom, percent) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_paint_open_zoom(&package, 0, &zoom, &frame) ==
            ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_target_init(&reference_target, 640u, 480u,
            reference_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) ==
            ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_target_init(&d3d_target, 640u, 480u,
            d3d_pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) ==
            ATHENA_STATUS_SUCCESS);
        reference_target.flags = ATHENA_RENDER_TARGET_ZOOMED;
        d3d_target.flags = ATHENA_RENDER_TARGET_ZOOMED;
        D3D_CHECK(athena_render_draw(&reference, &frame, &reference_target, 0) ==
            ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_draw(&d3d, &frame, &d3d_target, 0) ==
            ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_readback(&d3d, &d3d_target) == ATHENA_STATUS_SUCCESS);
        D3D_CHECK(memcmp(reference_pixels.data, d3d_pixels.data,
            ATHENA_TEST_RENDER_PIXEL_BYTES) == 0);
        D3D_CHECK(athena_render_target_release(&reference, &reference_target) ==
            ATHENA_STATUS_SUCCESS);
        D3D_CHECK(athena_render_target_release(&d3d, &d3d_target) == ATHENA_STATUS_SUCCESS);
    }
    D3D_CHECK(athena_render_release(&reference) == ATHENA_STATUS_SUCCESS);
    D3D_CHECK(athena_render_release(&d3d) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&reference_pixels);
    athena_test_render_free(&d3d_pixels);
    athena_test_render_free(&d3d_storage);
    puts("zoom D3D11: 25, 133 and 500 percent reference parity: success");
    return 0;
}
