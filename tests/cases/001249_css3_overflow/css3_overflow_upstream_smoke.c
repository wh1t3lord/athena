#include "../../support/render_test.h"

#define UP_OVERFLOW_CHECK(expression) \
    if (!(expression)) { printf("CSS3 overflow upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_OVERFLOW_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct up_overflow_image_t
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
} up_overflow_image_t;

static int up_overflow_load(up_overflow_image_t* image, const char* path)
{
    athena_package_section_t section;
    athena_render_config_t config;
    athena_render_stats_t stats;
    uint16_t index;
    memset(image, 0, sizeof(*image));
    UP_OVERFLOW_CHECK(athena_test_render_open(path, image->bytes, (uint32_t)sizeof(image->bytes),
        &image->package, &image->frame, &image->io) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(image->package.read_calls == 2u && image->io.read_calls == 2u);
    UP_OVERFLOW_CHECK(athena_semantic_open(&image->package, &image->semantic) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_OVERFLOW_3, &section));
    UP_OVERFLOW_CHECK(section.count != 0u && section.stride == 14u);
    for (index = 0u; index < section.count; ++index)
    {
        athena_css3_overflow_t record;
        UP_OVERFLOW_CHECK(athena_css3_overflow_at(&image->semantic, index, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_OVERFLOW_CHECK(athena_render_init(&image->context, image->storage,
        (uint32_t)sizeof(image->storage), &config) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_test_render_allocate(&image->pixels, UP_OVERFLOW_PIXEL_BYTES, 64u));
    UP_OVERFLOW_CHECK(athena_render_target_init(&image->target, 640u, 480u, image->pixels.data,
        UP_OVERFLOW_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_render_draw(&image->context, &image->frame, &image->target, &stats) ==
        ATHENA_STATUS_SUCCESS && stats.command_count != 0u);
    UP_OVERFLOW_CHECK(athena_render_readback(&image->context, &image->target) == ATHENA_STATUS_SUCCESS);
    return 0;
}

static int up_overflow_write(const char* path, const athena_test_render_buffer_t* pixels)
{
    FILE* output = fopen(path, "wb");
    UP_OVERFLOW_CHECK(output != 0);
    UP_OVERFLOW_CHECK(fwrite(pixels->data, 1u, UP_OVERFLOW_PIXEL_BYTES, output) == UP_OVERFLOW_PIXEL_BYTES);
    UP_OVERFLOW_CHECK(fclose(output) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    up_overflow_image_t actual, reference;
    if (argc != 3 && argc != 5) return 1;
    if (up_overflow_load(&actual, argv[1]) != 0 || up_overflow_load(&reference, argv[2]) != 0) return 1;
    if (argc == 5 && (up_overflow_write(argv[3], &actual.pixels) != 0 ||
        up_overflow_write(argv[4], &reference.pixels) != 0)) return 1;
    UP_OVERFLOW_CHECK(memcmp(actual.pixels.data, reference.pixels.data, UP_OVERFLOW_PIXEL_BYTES) == 0);
    UP_OVERFLOW_CHECK(athena_render_target_release(&actual.context, &actual.target) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_render_target_release(&reference.context, &reference.target) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_render_release(&actual.context) == ATHENA_STATUS_SUCCESS);
    UP_OVERFLOW_CHECK(athena_render_release(&reference.context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&actual.pixels);
    athena_test_render_free(&reference.pixels);
    printf("CSS3 overflow upstream: clip-margin origins, actual/reference RGBA exact: success\n");
    return 0;
}
