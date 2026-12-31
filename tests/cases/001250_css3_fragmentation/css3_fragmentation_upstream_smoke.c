#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define UP_FRAGMENT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fragmentation upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_FRAGMENT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct up_fragment_image_t
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_test_render_buffer_t pixels;
} up_fragment_image_t;

static int up_fragment_load(up_fragment_image_t* image, const char* path)
{
    athena_package_section_t section;
    athena_render_config_t config;
    athena_render_stats_t stats;
    memset(image, 0, sizeof(*image));
    UP_FRAGMENT_CHECK(athena_test_render_open(path, image->bytes, (uint32_t)sizeof(image->bytes),
        &image->package, &image->frame, &image->io) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(image->package.read_calls == 2u && image->io.read_calls == 2u);
    UP_FRAGMENT_CHECK(athena_semantic_open(&image->package, &image->semantic) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_FRAGMENTATION_3, &section));
    UP_FRAGMENT_CHECK(section.count != 0u && section.stride == 12u);
    UP_FRAGMENT_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_INLINE_FRAGMENTS_3, &section));
    UP_FRAGMENT_CHECK(section.count == 2u && section.stride == 16u);
    {
        athena_css3_inline_fragment_t first;
        athena_css3_inline_fragment_t second;
        UP_FRAGMENT_CHECK(athena_css3_inline_fragment_at(&image->semantic, 0u, 0, &first) ==
            ATHENA_STATUS_SUCCESS && first.glyph_count == 5u &&
            (first.flags & ATHENA_CSS3_FRAGMENT_FULL_EM_ADVANCE) != 0u);
        UP_FRAGMENT_CHECK(athena_css3_inline_fragment_at(&image->semantic, 1u, 0, &second) ==
            ATHENA_STATUS_SUCCESS && second.glyph_count == 3u &&
            (second.flags & ATHENA_CSS3_FRAGMENT_LAST) != 0u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_FRAGMENT_CHECK(athena_render_init(&image->context, image->storage,
        (uint32_t)sizeof(image->storage), &config) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_test_render_allocate(&image->pixels, UP_FRAGMENT_PIXEL_BYTES, 64u));
    UP_FRAGMENT_CHECK(athena_render_target_init(&image->target, 640u, 480u, image->pixels.data,
        UP_FRAGMENT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_render_draw(&image->context, &image->frame, &image->target, &stats) ==
        ATHENA_STATUS_SUCCESS && stats.command_count != 0u);
    UP_FRAGMENT_CHECK(athena_render_readback(&image->context, &image->target) == ATHENA_STATUS_SUCCESS);
    return 0;
}

static int up_fragment_write(const char* path, const athena_test_render_buffer_t* pixels)
{
    FILE* output = fopen(path, "wb");
    UP_FRAGMENT_CHECK(output != 0);
    UP_FRAGMENT_CHECK(fwrite(pixels->data, 1u, UP_FRAGMENT_PIXEL_BYTES, output) == UP_FRAGMENT_PIXEL_BYTES);
    UP_FRAGMENT_CHECK(fclose(output) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    up_fragment_image_t actual, reference;
    if (argc != 3 && argc != 5) return 1;
    if (up_fragment_load(&actual, argv[1]) != 0 || up_fragment_load(&reference, argv[2]) != 0) return 1;
    if (argc == 5 && (up_fragment_write(argv[3], &actual.pixels) != 0 ||
        up_fragment_write(argv[4], &reference.pixels) != 0)) return 1;
    UP_FRAGMENT_CHECK(memcmp(actual.pixels.data, reference.pixels.data, UP_FRAGMENT_PIXEL_BYTES) == 0);
    UP_FRAGMENT_CHECK(athena_render_target_release(&actual.context, &actual.target) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_render_target_release(&reference.context, &reference.target) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_render_release(&actual.context) == ATHENA_STATUS_SUCCESS);
    UP_FRAGMENT_CHECK(athena_render_release(&reference.context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&actual.pixels);
    athena_test_render_free(&reference.pixels);
    printf("CSS3 fragmentation upstream: cloned line fragments, actual/reference RGBA exact: success\n");
    return 0;
}
