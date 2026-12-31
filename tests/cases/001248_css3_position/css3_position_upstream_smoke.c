#include "../../support/render_test.h"

#define UP_POSITION_CHECK(expression) \
    if (!(expression)) { printf("CSS3 position upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_POSITION_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct up_position_image_t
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
} up_position_image_t;

static int up_position_load(up_position_image_t* image, const char* path)
{
    athena_package_section_t section;
    athena_render_config_t config;
    athena_render_stats_t stats;
    uint16_t index;
    memset(image, 0, sizeof(*image));
    UP_POSITION_CHECK(athena_test_render_open(path, image->bytes, (uint32_t)sizeof(image->bytes),
        &image->package, &image->frame, &image->io) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(image->package.read_calls == 2u && image->io.read_calls == 2u);
    UP_POSITION_CHECK(athena_semantic_open(&image->package, &image->semantic) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_POSITION_3, &section));
    UP_POSITION_CHECK(section.count != 0u && section.stride == 28u);
    for (index = 0u; index < section.count; ++index)
    {
        athena_css3_position_t record;
        UP_POSITION_CHECK(athena_css3_position_at(&image->semantic, index, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_POSITION_CHECK(athena_render_init(&image->context, image->storage,
        (uint32_t)sizeof(image->storage), &config) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_test_render_allocate(&image->pixels, UP_POSITION_PIXEL_BYTES, 64u));
    UP_POSITION_CHECK(athena_render_target_init(&image->target, 640u, 480u, image->pixels.data,
        UP_POSITION_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_render_draw(&image->context, &image->frame, &image->target, &stats) ==
        ATHENA_STATUS_SUCCESS && stats.command_count != 0u);
    UP_POSITION_CHECK(athena_render_readback(&image->context, &image->target) == ATHENA_STATUS_SUCCESS);
    return 0;
}

static int up_position_write(const char* path, const athena_test_render_buffer_t* pixels)
{
    FILE* output = fopen(path, "wb");
    UP_POSITION_CHECK(output != 0);
    UP_POSITION_CHECK(fwrite(pixels->data, 1u, UP_POSITION_PIXEL_BYTES, output) == UP_POSITION_PIXEL_BYTES);
    UP_POSITION_CHECK(fclose(output) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    up_position_image_t actual, reference;
    uint16_t index;
    uint8_t found_relative = 0u;
    if (argc != 3 && argc != 5) return 1;
    if (up_position_load(&actual, argv[1]) != 0 || up_position_load(&reference, argv[2]) != 0) return 1;
    {
        athena_package_section_t section;
        UP_POSITION_CHECK(athena_package_section_find(&actual.package.header, actual.package.payload,
            ATHENA_PACKAGE_SECTION_POSITION_3, &section));
        for (index = 0u; index < section.count; ++index)
        {
            athena_css3_position_t record;
            UP_POSITION_CHECK(athena_css3_position_at(&actual.semantic, index, 0, &record) ==
                ATHENA_STATUS_SUCCESS);
            if (record.mode == ATHENA_CSS3_POSITION_RELATIVE) found_relative = 1u;
        }
    }
    UP_POSITION_CHECK(found_relative != 0u);
    UP_POSITION_CHECK(memcmp(actual.pixels.data, reference.pixels.data, UP_POSITION_PIXEL_BYTES) == 0);
    if (argc == 5 && (up_position_write(argv[3], &actual.pixels) != 0 ||
        up_position_write(argv[4], &reference.pixels) != 0)) return 1;
    UP_POSITION_CHECK(athena_render_target_release(&actual.context, &actual.target) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_render_target_release(&reference.context, &reference.target) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_render_release(&actual.context) == ATHENA_STATUS_SUCCESS);
    UP_POSITION_CHECK(athena_render_release(&reference.context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&actual.pixels);
    athena_test_render_free(&reference.pixels);
    printf("CSS3 position upstream: relative inline boxes, actual/reference RGBA exact: success\n");
    return 0;
}
