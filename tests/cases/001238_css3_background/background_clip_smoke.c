#include "../../support/render_test.h"

#define CLIP_CHECK(expression) \
    if (!(expression)) { printf("CSS3 background clip check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define CLIP_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint32_t clip_pixel(const athena_test_render_buffer_t* pixels, uint16_t x, uint16_t y)
{
    const uint8_t* data = pixels->data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
    return ((uint32_t)data[0] << 24u) | ((uint32_t)data[1] << 16u) |
        ((uint32_t)data[2] << 8u) | data[3];
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    if (argc < 2 || argc > 3) return 1;
    CLIP_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    CLIP_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        CLIP_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BACKGROUND_3, &section));
        CLIP_CHECK(section.count == 2u && section.stride == 32u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_background_layer_t layer;
            CLIP_CHECK(athena_css3_background_layer_at(&semantic, index, 0, &layer) == ATHENA_STATUS_SUCCESS);
            CLIP_CHECK((layer.flags & ATHENA_CSS3_BACKGROUND_SOLID) != 0u && layer.layer_index == 0u);
            if (index == 1u)
            {
                CLIP_CHECK(layer.clip == ATHENA_CSS3_BACKGROUND_CONTENT_BOX);
            }
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    CLIP_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(athena_test_render_allocate(&pixels, CLIP_PIXEL_BYTES, 64u));
    CLIP_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        CLIP_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(stats.command_count == 25u && stats.batch_count == 3u && stats.draw_call_count == 3u);
    CLIP_CHECK(clip_pixel(&pixels, 7u, 55u) == 0xFFFFFFFFu);
    CLIP_CHECK(clip_pixel(&pixels, 8u, 56u) == 0x0000FFFFu);
    CLIP_CHECK(clip_pixel(&pixels, 17u, 65u) == 0x0000FFFFu);
    CLIP_CHECK(clip_pixel(&pixels, 18u, 66u) == 0xFFA500FFu);
    CLIP_CHECK(clip_pixel(&pixels, 169u, 169u) == 0xFFA500FFu);
    CLIP_CHECK(clip_pixel(&pixels, 170u, 170u) == 0xFFA500FFu);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        CLIP_CHECK(output != 0);
        CLIP_CHECK(fwrite(pixels.data, 1u, CLIP_PIXEL_BYTES, output) == CLIP_PIXEL_BYTES);
        CLIP_CHECK(fclose(output) == 0);
    }
    CLIP_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CLIP_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 background clip: content-box underlay and blue edge: success\n");
    return 0;
}
