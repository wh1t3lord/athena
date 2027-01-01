#include "../../support/render_test.h"
#include <stdio.h>

#define PIXEL_CHECK(expression) \
    if (!(expression)) { printf("CSS3 table display pixel check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct table_pixel_expectation_t
{
    const char* id;
    float x, y, width, height;
    uint32_t background;
} table_pixel_expectation_t;

static const table_pixel_expectation_t expectations[] = {
    {"grid", 0.0f, 0.0f, 320.0f, 64.0f, 0u},
    {"caption", 0.0f, 0.0f, 320.0f, 16.0f, 0x808080FFu},
    {"h0", 0.0f, 16.0f, 160.0f, 16.0f, 0xFF0000FFu},
    {"h1", 160.0f, 16.0f, 160.0f, 16.0f, 0x00FF00FFu},
    {"b0", 0.0f, 32.0f, 160.0f, 16.0f, 0x0000FFFFu},
    {"b1", 160.0f, 32.0f, 160.0f, 16.0f, 0xFFFF00FFu},
    {"f0", 0.0f, 48.0f, 160.0f, 16.0f, 0xFF00FFFFu},
    {"f1", 160.0f, 48.0f, 160.0f, 16.0f, 0x00FFFFFFu}
};

static uint16_t table_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    if (argc != 3) return 1;
    PIXEL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    PIXEL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(frame.layout.boxes.count == 16u && frame.layout.glyphs.count == 7u);
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const table_pixel_expectation_t* expected = &expectations[index];
        const uint16_t node = table_node(&semantic, expected->id);
        uint8_t found = 0u;
        PIXEL_CHECK(node != ATHENA_INVALID_ID16);
        for (uint16_t box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            PIXEL_CHECK(athena_layout_box(&frame.layout, box_index, &box) != 0u);
            if (box.node_index != node) continue;
            PIXEL_CHECK(box.x == expected->x && box.y == expected->y && box.width == expected->width &&
                box.height == expected->height && box.background == expected->background);
            found = 1u;
        }
        PIXEL_CHECK(found != 0u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PIXEL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    PIXEL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        PIXEL_CHECK(output != 0);
        PIXEL_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        PIXEL_CHECK(fclose(output) == 0);
    }
    PIXEL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 table display pixel: fixed rows, caption, groups and cells: success\n");
    return 0;
}
