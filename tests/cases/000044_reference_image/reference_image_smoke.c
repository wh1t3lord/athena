#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    printf("reference image check failed at line %d\n", __LINE__); return 1; \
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
    athena_paint_command_t background;
    athena_paint_command_t image;
    athena_resource_record_t resource;
    athena_resource_data_view_t data;
    uint32_t expected;
    if (argc != 2) return 1;
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ATHENA_TEST_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(frame.commands.count == 2u && frame.batches.count == 2u &&
        athena_paint_command(&frame, 0u, &background) &&
        background.kind == ATHENA_PAINT_RECT && background.color == 0x808080FFu &&
        athena_paint_command(&frame, 1u, &image) && image.kind == ATHENA_PAINT_IMAGE &&
        image.color == 0xFFFFFFFFu && image.x == 8.0f && image.y == 8.0f &&
        image.width == 32.0f && image.height == 16.0f);
    ATHENA_TEST_CHECK(athena_resource_find(&package, image.source_index, &resource) &&
        athena_resource_data(&package, &resource, &data) == ATHENA_STATUS_SUCCESS &&
        data.size == 4u && memcmp(data.data, "ABCD", 4u) == 0);
    ATHENA_TEST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(stats.batch_count == 2u && stats.command_count == 2u &&
        stats.draw_call_count == 2u);
    expected = athena_test_render_image_color(athena_test_render_pack(data.data),
        image.color, background.color);
    ATHENA_TEST_CHECK(expected == 0x6F6F70FFu);
    for (uint16_t y = 8u; y < 24u; ++y)
    {
        for (uint16_t x = 8u; x < 40u; ++x)
        {
            ATHENA_TEST_CHECK(athena_test_render_pixel(&target, x, y, expected));
        }
    }
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 7u, 8u, 0xFFFFFFFFu) &&
        athena_test_render_pixel(&target, 40u, 8u, 0xFFFFFFFFu) &&
        athena_test_render_pixel(&target, 8u, 24u, 0xFFFFFFFFu));
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    printf("reference image FNV-1a: 0x%08X\n", athena_test_render_hash(&target));
    ATHENA_TEST_CHECK(athena_test_render_hash(&target) == 0xF49AA5C5u);
    ATHENA_TEST_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("athena reference image smoke: success\n");
    return 0;
}
