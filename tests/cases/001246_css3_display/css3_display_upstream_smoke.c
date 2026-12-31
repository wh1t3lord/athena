#include "../../support/render_test.h"

#define UP_DISPLAY_CHECK(expression) \
    if (!(expression)) { printf("CSS3 display upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_DISPLAY_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct up_display_image_t
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_test_render_buffer_t pixels;
} up_display_image_t;

static uint16_t up_display_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint8_t up_display_has_box(const athena_layout_image_t* layout, uint16_t node)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node) return 1u;
    }
    return 0u;
}

static int up_display_load(up_display_image_t* image, const char* path)
{
    athena_package_section_t section;
    athena_render_config_t config;
    athena_render_stats_t stats;
    uint16_t index;
    memset(image, 0, sizeof(*image));
    UP_DISPLAY_CHECK(athena_test_render_open(path, image->bytes, (uint32_t)sizeof(image->bytes),
        &image->package, &image->frame, &image->io) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(image->package.read_calls == 2u && image->io.read_calls == 2u);
    UP_DISPLAY_CHECK(athena_semantic_open(&image->package, &image->semantic) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_DISPLAY_3, &section));
    UP_DISPLAY_CHECK(section.count != 0u && section.stride == 12u);
    for (index = 0u; index < section.count; ++index)
    {
        athena_css3_display_t record;
        UP_DISPLAY_CHECK(athena_css3_display_at(&image->semantic, index, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_DISPLAY_CHECK(athena_render_init(&image->context, image->storage,
        (uint32_t)sizeof(image->storage), &config) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_test_render_allocate(&image->pixels, UP_DISPLAY_PIXEL_BYTES, 64u));
    UP_DISPLAY_CHECK(athena_render_target_init(&image->target, 640u, 480u, image->pixels.data,
        UP_DISPLAY_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_render_draw(&image->context, &image->frame, &image->target, &stats) ==
        ATHENA_STATUS_SUCCESS && stats.command_count != 0u);
    UP_DISPLAY_CHECK(athena_render_readback(&image->context, &image->target) == ATHENA_STATUS_SUCCESS);
    return 0;
}

static int up_display_write(const char* path, const athena_test_render_buffer_t* pixels)
{
    FILE* output = fopen(path, "wb");
    UP_DISPLAY_CHECK(output != 0);
    UP_DISPLAY_CHECK(fwrite(pixels->data, 1u, UP_DISPLAY_PIXEL_BYTES, output) == UP_DISPLAY_PIXEL_BYTES);
    UP_DISPLAY_CHECK(fclose(output) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    up_display_image_t actual, reference;
    uint32_t offset;
    if (argc != 3 && argc != 5) return 1;
    if (up_display_load(&actual, argv[1]) != 0 || up_display_load(&reference, argv[2]) != 0) return 1;
    {
        const uint16_t contents = up_display_id(&actual.semantic, "contents");
        const uint16_t inner = up_display_id(&actual.semantic, "inner");
        athena_css3_display_t record;
        UP_DISPLAY_CHECK(contents != ATHENA_INVALID_ID16 && inner != ATHENA_INVALID_ID16);
        UP_DISPLAY_CHECK(athena_css3_display(&actual.semantic, contents, 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.flags == ATHENA_CSS3_DISPLAY_CONTENTS);
        UP_DISPLAY_CHECK(!up_display_has_box(&actual.frame.layout, contents));
        UP_DISPLAY_CHECK(up_display_has_box(&actual.frame.layout, inner));
    }
    for (offset = 0u; offset < UP_DISPLAY_PIXEL_BYTES; offset += 4u)
    {
        uint32_t rgba;
        memcpy(&rgba, actual.pixels.data + offset, sizeof(rgba));
        UP_DISPLAY_CHECK(rgba != 0xFF0000FFu);
    }
    UP_DISPLAY_CHECK(memcmp(actual.pixels.data, reference.pixels.data, UP_DISPLAY_PIXEL_BYTES) == 0);
    if (argc == 5 && (up_display_write(argv[3], &actual.pixels) != 0 ||
        up_display_write(argv[4], &reference.pixels) != 0)) return 1;
    UP_DISPLAY_CHECK(athena_render_target_release(&actual.context, &actual.target) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_render_target_release(&reference.context, &reference.target) ==
        ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_render_release(&actual.context) == ATHENA_STATUS_SUCCESS);
    UP_DISPLAY_CHECK(athena_render_release(&reference.context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&actual.pixels);
    athena_test_render_free(&reference.pixels);
    printf("CSS3 display upstream: contents has no red box, actual/reference RGBA exact: success\n");
    return 0;
}
