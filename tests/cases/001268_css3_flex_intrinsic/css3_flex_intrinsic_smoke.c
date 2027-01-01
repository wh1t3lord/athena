#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex intrinsic check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 65536u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
ATHENA_STATIC_ASSERT(sizeof(athena_css3_flex_item_t) == 18u, "Flex item record ABI changed");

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

static int check_box(const athena_layout_image_t* layout, const athena_semantic_image_t* semantic,
    const char* id, float x, float y, float width, float height)
{
    athena_layout_box_t box;
    const uint16_t node = flex_node(semantic, id);
    FLEX_CHECK(node != ATHENA_INVALID_ID16 && flex_box(layout, node, &box));
    FLEX_CHECK(fabsf(box.x - x) <= 0.0001f && fabsf(box.y - y) <= 0.0001f &&
        fabsf(box.width - width) <= 0.0001f && fabsf(box.height - height) <= 0.0001f);
    return 0;
}

int main(int argc, char** argv)
{
    struct item_expected { const char* id; float x, y, width, height; };
    const struct item_expected items[] = {
        {"empty-auto",0,0,0,50}, {"nested-auto",0,0,30,50}, {"nested-content",30,0,30,50},
        {"explicit-width",60,0,40,50},
        {"auto-row",0,80,90,30}, {"auto-row-wrap",150,80,100,50}, {"auto-column",350,80,40,60},
        {"auto-column-wrap",500,80,30,120}, {"basis-content",250,80,230,90},
        {"basis-content-child",265,95,44,60}, {"basis-border",500,200,170,90},
        {"basis-border-child",515,215,30,60}, {"minmax-auto",0,200,200,50},
        {"minmax-first",0,200,60,50}, {"minmax-second",60,200,50,50}, {"empty-inline",250,200,0,0},
        {"nested-column",400,300,80,45}, {"nested-column-first",400,300,80,30},
        {"nested-column-second",400,330,80,15}, {"margin-border",0,300,230,90}
    };
    const struct item_expected children[] = {
        {"auto-row",0,0,0,0}, {"auto-row-wrap",0,0,0,0}, {"auto-column",0,0,0,0},
        {"auto-column-wrap",0,0,0,0}
    };
    const float row_boxes[3][4] = {{0,80,20,10}, {20,80,30,20}, {50,80,40,30}};
    const float wrap_boxes[3][4] = {{150,80,40,10}, {190,80,40,20}, {150,100,40,30}};
    const float column_boxes[3][4] = {{350,80,20,10}, {350,90,30,20}, {350,110,40,30}};
    const float column_wrap_boxes[3][4] = {{500,80,10,40}, {500,120,20,40}, {500,160,30,40}};
    const float margin_boxes[2][4] = {{20,320,40,20}, {70,320,40,20}};
    const float (*groups[4])[4] = {row_boxes, wrap_boxes, column_boxes, column_wrap_boxes};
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
    uint16_t index;
    if (argc != 3) return 1;
    FLEX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    FLEX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, items_section;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items_section) != 0u);
        FLEX_CHECK(containers.count == 11u && items_section.count == 24u &&
            items_section.stride == 18u && containers.stride == 12u);
        for (index = 0u; index < items_section.count; ++index)
        {
            athena_css3_flex_item_t current, previous;
            FLEX_CHECK(athena_css3_flex_item_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                FLEX_CHECK(athena_css3_flex_item_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                FLEX_CHECK(previous.node_index < current.node_index);
            }
        }
    }
    for (index = 0u; index < sizeof(items) / sizeof(items[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, items[index].id, items[index].x,
            items[index].y, items[index].width, items[index].height) == 0);
    for (index = 0u; index < 4u; ++index)
    {
        uint8_t child;
        const uint16_t parent = flex_node(&semantic, children[index].id);
        for (child = 0u; child < 3u; ++child)
        {
            athena_layout_box_t box;
            FLEX_CHECK(flex_box(&frame.layout, (uint16_t)(parent + 1u + child), &box));
            FLEX_CHECK(fabsf(box.x - groups[index][child][0]) <= 0.0001f &&
                fabsf(box.y - groups[index][child][1]) <= 0.0001f &&
                fabsf(box.width - groups[index][child][2]) <= 0.0001f &&
                fabsf(box.height - groups[index][child][3]) <= 0.0001f);
        }
    }
    for (index = 0u; index < 2u; ++index)
    {
        athena_layout_box_t box;
        FLEX_CHECK(flex_box(&frame.layout, (uint16_t)(flex_node(&semantic, "margin-border") + 1u + index), &box));
        FLEX_CHECK(fabsf(box.x - margin_boxes[index][0]) <= 0.0001f &&
            fabsf(box.y - margin_boxes[index][1]) <= 0.0001f &&
            fabsf(box.width - margin_boxes[index][2]) <= 0.0001f &&
            fabsf(box.height - margin_boxes[index][3]) <= 0.0001f);
    }
    {
        athena_css3_flex_item_t record;
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "nested-content"), 0,
            &record) == ATHENA_STATUS_SUCCESS && record.basis_kind == ATHENA_CSS3_FLEX_BASIS_CONTENT);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "basis-content-child"), 0,
            &record) == ATHENA_STATUS_SUCCESS && record.basis_kind == ATHENA_CSS3_FLEX_BASIS_LENGTH &&
            record.basis_length_q4 == 480);
        FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, "empty-auto"), 0,
            &record) == ATHENA_STATUS_SUCCESS && record.basis_kind == ATHENA_CSS3_FLEX_BASIS_AUTO &&
            record.declaration_index == ATHENA_INVALID_ID16);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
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
    printf("CSS3 flex intrinsic: 11 containers, 24 item rectangles and exact auto sizing: success\n");
    return 0;
}
