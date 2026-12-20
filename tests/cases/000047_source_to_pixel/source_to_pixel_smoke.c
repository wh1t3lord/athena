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
    printf("source-to-pixel %s check failed at line %d\n", ATHENA_TEST_MODE, __LINE__); \
    return 1; } else ((void)0)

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
    athena_paint_command_t parent;
    athena_paint_command_t child_a;
    athena_paint_command_t child_b;
    if ((argc != 2) && (argc != 3)) return 1;
    ATHENA_TEST_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ATHENA_TEST_CHECK(frame.layout.boxes.count == 5u && frame.layout.texts.count == 0u &&
        frame.layout.glyphs.count == 0u && frame.commands.count == 3u &&
        frame.batches.count == 1u && frame.clips.count == 1u);
    ATHENA_TEST_CHECK(athena_paint_command(&frame, 0u, &parent) &&
        athena_paint_command(&frame, 1u, &child_a) &&
        athena_paint_command(&frame, 2u, &child_b));
    ATHENA_TEST_CHECK(parent.kind == ATHENA_PAINT_RECT && parent.clip_index == 0u &&
        parent.x == 16.0f && parent.y == 16.0f && parent.width == 256.0f &&
        parent.height == 128.0f && parent.color == 0x204060FFu);
    ATHENA_TEST_CHECK(child_a.kind == ATHENA_PAINT_RECT && child_a.clip_index == 0u &&
        child_a.x == 16.0f && child_a.y == 16.0f && child_a.width == 400.0f &&
        child_a.height == 64.0f && child_a.color == 0xFF4000FFu);
    ATHENA_TEST_CHECK(child_b.kind == ATHENA_PAINT_RECT && child_b.clip_index == 0u &&
        child_b.x == 24.0f && child_b.y == 88.0f && child_b.width == 64.0f &&
        child_b.height == 32.0f && child_b.color == 0x40C080FFu);
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ATHENA_TEST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(stats.batch_count == 1u && stats.command_count == 3u &&
        stats.draw_call_count == 1u);
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 0u, 0u, 0xFFFFFFFFu) &&
        athena_test_render_pixel(&target, 16u, 16u, 0xFF4000FFu) &&
        athena_test_render_pixel(&target, 271u, 20u, 0xFF4000FFu) &&
        athena_test_render_pixel(&target, 272u, 20u, 0xFFFFFFFFu) &&
        athena_test_render_pixel(&target, 20u, 100u, 0x204060FFu) &&
        athena_test_render_pixel(&target, 24u, 88u, 0x40C080FFu) &&
        athena_test_render_pixel(&target, 87u, 119u, 0x40C080FFu) &&
        athena_test_render_pixel(&target, 88u, 120u, 0x204060FFu) &&
        athena_test_render_pixel(&target, 271u, 143u, 0x204060FFu) &&
        athena_test_render_pixel(&target, 272u, 144u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ATHENA_TEST_CHECK(output != 0);
        ATHENA_TEST_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES,
            output) == ATHENA_TEST_RENDER_PIXEL_BYTES);
        ATHENA_TEST_CHECK(fclose(output) == 0);
    }
    ATHENA_TEST_CHECK(athena_test_render_hash(&target) == 0x1840DDC5u);
    printf("athena source-to-pixel %s FNV-1a: 0x%08X\n", ATHENA_TEST_MODE,
        athena_test_render_hash(&target));
    ATHENA_TEST_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    ATHENA_TEST_CHECK(athena_text_view_from_z(ATHENA_TEXT("pixel")).size == 5u);
#endif
    return 0;
}
