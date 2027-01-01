#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex items pixel check failed at line %d\n", __LINE__); return 1; } \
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
    struct expected { const char* id; uint8_t count; float geometry[12]; };
    const struct expected values[] = {
        {"p-grow",3,{0,0,100,10, 100,0,100,10, 200,0,100,10}},
        {"p-weighted",3,{320,0,50,10, 370,0,100,10, 470,0,150,10}},
        {"p-shrink",3,{0,60,33.333332f,10, 33.333332f,60,33.333332f,10, 66.666664f,60,33.333332f,10}},
        {"p-shrink-weighted",3,{320,60,66.666664f,10, 386.666664f,60,33.333332f,10, 420,60,0,10}},
        {"p-no-shrink",3,{0,120,100,10, 100,120,100,10, 200,120,100,10}},
        {"p-basis-mix",3,{320,120,50,10, 370,120,75,10, 445,120,175,10}},
        {"p-basis-grow",3,{0,180,100,10, 100,180,150,10, 250,180,50,10}},
        {"p-min",2,{320,180,150,10, 470,180,150,10, 0,0,0,0}},
        {"p-max",2,{0,240,80,10, 80,240,220,10, 0,0,0,0}},
        {"p-freeze",3,{320,240,60,10, 380,240,120,10, 500,240,120,10}},
        {"p-order",3,{100,300,50,10, 0,300,50,10, 50,300,50,10}},
        {"p-align",3,{320,340,50,10, 370,315,50,20, 420,300,50,50}},
        {"p-flow",3,{80,360,20,30, 80,390,20,30, 80,420,20,30}},
        {"p-order-paint",3,{270,360,50,50, 270,360,50,50, 270,360,50,50}}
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
        frame.commands.count == 39u && frame.batches.count == 39u);
    for (case_index = 0u; case_index < sizeof(values) / sizeof(values[0]); ++case_index)
    {
        const uint16_t parent = flex_node(&semantic, values[case_index].id);
        uint8_t child;
        FLEX_CHECK(parent != ATHENA_INVALID_ID16);
        for (child = 0u; child < values[case_index].count; ++child)
        {
            athena_layout_box_t box;
            const float* expected = values[case_index].geometry + child * 4u;
            FLEX_CHECK(flex_box(&frame.layout, (uint16_t)(parent + 1u + child), &box));
            FLEX_CHECK(fabsf(box.x - expected[0]) <= 0.0001f && fabsf(box.y - expected[1]) <= 0.0001f &&
                fabsf(box.width - expected[2]) <= 0.0001f && fabsf(box.height - expected[3]) <= 0.0001f);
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
    FLEX_CHECK(stats.command_count == 39u && stats.draw_call_count == 39u);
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
    printf("CSS3 flex items pixels: grow/shrink/basis/freeze/order/align-self: success\n");
    return 0;
}
