#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flexbox pixel check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 65536u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t flex_node(const athena_semantic_image_t* semantic, const char* id)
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

static int flex_box(const athena_layout_image_t* layout, uint16_t node, athena_layout_box_t* box)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, box) != 0u && box->node_index == node) return 1;
    return 0;
}

int main(int argc, char** argv)
{
    struct expected { const char* id; float geometry[12]; };
    const struct expected values[] = {
        {"p-row",{0,0,20,10, 20,0,30,20, 50,0,40,30}},
        {"p-row-reverse",{340,40,20,10, 310,30,30,20, 270,20,40,30}},
        {"p-column",{400,0,20,10, 400,10,30,20, 400,30,40,30}},
        {"p-column-reverse",{515,150,20,10, 510,130,30,20, 505,100,40,30}},
        {"p-between",{0,100,20,10, 70,100,20,10, 140,100,20,10}},
        {"p-around",{216.6666717529f,100,20,10, 270,100,20,10, 323.3333435059f,100,20,10}},
        {"p-evenly",{425,100,20,10, 470,100,20,10, 515,100,20,10}},
        {"p-wrap",{0,180,40,10, 40,180,40,10, 0,190,40,10}},
        {"p-wrap-reverse",{150,230,40,10, 190,230,40,10, 150,220,40,10}},
        {"p-center",{300,205,20,10, 320,200,30,20, 350,195,40,30}},
        {"p-baseline",{450,200,20,10, 470,190,30,20, 500,180,40,30}},
        {"p-content-between",{0,280,40,10, 40,280,40,10, 0,330,40,10}},
        {"p-content-around",{150,290,40,10, 190,290,40,10, 150,320,40,10}},
        {"p-content-evenly",{300,293.3333435059f,40,10, 340,293.3333435059f,40,10, 300,316.6666564941f,40,10}},
        {"p-stretch",{450,280,20,60, 470,280,20,60, 490,280,20,60}}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[FLEX_PACKAGE_CAPACITY];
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
    uint16_t case_index;
    if (argc != 3) return 1;
    FLEX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    FLEX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(frame.layout.glyphs.count == 0u && frame.layout.texts.count == 0u &&
        frame.commands.count == 45u && frame.batches.count == 45u);
    for (case_index = 0u; case_index < sizeof(values) / sizeof(values[0]); ++case_index)
    {
        const uint16_t parent = flex_node(&semantic, values[case_index].id);
        uint8_t child;
        FLEX_CHECK(parent != ATHENA_INVALID_ID16);
        for (child = 0u; child < 3u; ++child)
        {
            athena_layout_box_t box;
            const float* expected = values[case_index].geometry + child * 4u;
            FLEX_CHECK(flex_box(&frame.layout, (uint16_t)(parent + 1u + child), &box));
            FLEX_CHECK(fabsf(box.x - expected[0]) <= 0.0001f && fabsf(box.y - expected[1]) <= 0.0001f &&
                box.width == expected[2] && box.height == expected[3]);
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(stats.command_count == 45u && stats.draw_call_count == 45u);
    FLEX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        FLEX_CHECK(output != 0);
        FLEX_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        FLEX_CHECK(fclose(output) == 0);
    }
    FLEX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 flexbox pixels: 45 item rectangles and precomputed clip batches: success\n");
    return 0;
}
