#include "../../support/render_test.h"

#define UP_SIZING_CHECK(expression) \
    if (!(expression)) { printf("CSS3 sizing upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_SIZING_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t up_sizing_id(const athena_semantic_image_t* semantic, const char* id)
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

static int up_sizing_box(const athena_layout_image_t* layout, uint16_t node,
    float x, float y, float width, float height)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node)
            return box.x == x && box.y == y && box.width == width && box.height == height;
    }
    return 0;
}

static int up_sizing_package(const char* path, uint8_t border_box, const char* rgba_path,
    uint8_t validate)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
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
    UP_SIZING_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    UP_SIZING_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    UP_SIZING_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    if (validate != 0u)
    {
        athena_package_section_t section;
        UP_SIZING_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SIZING_3, &section));
        UP_SIZING_CHECK(section.count == 3u && section.stride == 30u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_sizing_t record;
            UP_SIZING_CHECK(athena_css3_sizing_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        }
    }
    if (validate != 0u)
    {
        const char* ids[2] = {"one", "two"};
        for (uint8_t index = 0u; index < 2u; ++index)
        {
            athena_css3_sizing_t record;
            const uint16_t node = up_sizing_id(&semantic, ids[index]);
            UP_SIZING_CHECK(node != ATHENA_INVALID_ID16);
            UP_SIZING_CHECK(athena_css3_sizing(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
            UP_SIZING_CHECK(record.box_sizing == border_box);
            UP_SIZING_CHECK(record.percentage_q4[0] == 800);
            if (border_box != 0u)
            {
                UP_SIZING_CHECK((record.flags & ATHENA_CSS3_SIZING_HEIGHT_AUTO) != 0u);
            }
            else
            {
                UP_SIZING_CHECK(record.percentage_q4[1] == 1600);
            }
        }
        UP_SIZING_CHECK(up_sizing_box(&frame.layout, up_sizing_id(&semantic, "one"),
            27.0f, 27.0f, 150.0f, border_box != 0u ? 26.0f : 110.0f));
        UP_SIZING_CHECK(up_sizing_box(&frame.layout, up_sizing_id(&semantic, "two"),
            177.0f, 27.0f, 150.0f, border_box != 0u ? 26.0f : 110.0f));
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_SIZING_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    UP_SIZING_CHECK(athena_test_render_allocate(&pixels, UP_SIZING_PIXEL_BYTES, 64u));
    UP_SIZING_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        UP_SIZING_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_SIZING_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    UP_SIZING_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    if (validate != 0u)
    {
        UP_SIZING_CHECK(stats.command_count == (border_box != 0u ? 45u : 43u) &&
            stats.batch_count == (border_box != 0u ? 9u : 7u) &&
            stats.draw_call_count == stats.batch_count);
    }
    UP_SIZING_CHECK(athena_test_render_pixel(&target, 170u, 40u, 0x008000FFu));
    UP_SIZING_CHECK(athena_test_render_pixel(&target, 320u, 40u, 0x0000FFFFu));
    if (rgba_path != 0)
    {
        FILE* output = fopen(rgba_path, "wb");
        UP_SIZING_CHECK(output != 0);
        UP_SIZING_CHECK(fwrite(pixels.data, 1u, UP_SIZING_PIXEL_BYTES, output) == UP_SIZING_PIXEL_BYTES);
        UP_SIZING_CHECK(fclose(output) == 0);
    }
    UP_SIZING_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    UP_SIZING_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc == 4 && strcmp(argv[1], "--raster") == 0)
    {
        if (up_sizing_package(argv[2], 1u, argv[3], 0u) != 0) return 1;
        printf("CSS3 sizing reference raster: success\n");
        return 0;
    }
    if (argc == 6 && strcmp(argv[1], "--raster") == 0)
    {
        if (up_sizing_package(argv[2], 1u, argv[3], 0u) != 0 ||
            up_sizing_package(argv[4], 0u, argv[5], 0u) != 0) return 1;
        printf("CSS3 sizing reference rasters: success\n");
        return 0;
    }
    if (argc != 3 && argc != 5) return 1;
    if (up_sizing_package(argv[1], 1u, argc == 5 ? argv[3] : 0, 1u) != 0 ||
        up_sizing_package(argv[2], 0u, argc == 5 ? argv[4] : 0, 1u) != 0) return 1;
    printf("CSS3 sizing upstream: border/content 50%% geometry and pixels: success\n");
    return 0;
}
