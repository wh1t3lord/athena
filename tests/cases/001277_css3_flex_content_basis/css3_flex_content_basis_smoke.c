#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex content basis check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t flex_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_box(const athena_layout_image_t* layout, const athena_semantic_image_t* semantic,
    const char* id, float x, float y, float width, float height)
{
    athena_layout_box_t box;
    const uint16_t node = flex_node(semantic, id);
    uint16_t index;
    FLEX_CHECK(node != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, &box) != 0u && box.node_index == node)
        {
            FLEX_CHECK(fabsf(box.x - x) <= 0.0001f && fabsf(box.y - y) <= 0.0001f &&
                fabsf(box.width - width) <= 0.0001f && fabsf(box.height - height) <= 0.0001f);
            return 0;
        }
    return 1;
}

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height; };
    const struct expected_box expected[] = {
        {"min",0,0,40,40}, {"min-item",0,0,32,40},
        {"max",100,0,40,40}, {"max-item",100,0,80,40},
        {"min-specified",200,0,40,40}, {"min-specified-item",200,0,32,40},
        {"max-specified",300,0,40,40}, {"max-specified-item",300,0,80,40},
        {"min-shrink",0,100,40,40}, {"min-shrink-item",0,100,32,40},
        {"max-shrink",100,100,40,40}, {"max-shrink-item",100,100,40,40},
        {"min-floor",200,100,40,40}, {"min-floor-item",200,100,48,40},
        {"max-ceiling",300,100,40,40}, {"max-ceiling-item",300,100,24,40}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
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
        athena_package_section_t containers, items;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u && containers.count == 8u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u && items.count == 8u);
        FLEX_CHECK(containers.stride == 12u && items.stride == 18u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
        if ((index & 1u) != 0u)
        {
            athena_css3_flex_item_t item;
            const uint8_t kind = (index & 2u) != 0u ? ATHENA_CSS3_FLEX_BASIS_MAX_CONTENT :
                ATHENA_CSS3_FLEX_BASIS_MIN_CONTENT;
            FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, expected[index].id), 0,
                &item) == ATHENA_STATUS_SUCCESS && item.basis_kind == kind &&
                item.basis_length_q4 == 0 && item.basis_percentage_q4 == 0);
        }
    }
    FLEX_CHECK(frame.layout.texts.count == 24u && frame.layout.glyphs.count == 40u);
    FLEX_CHECK(frame.commands.count == 32u && frame.batches.count == 16u);
    for (index = 0u; index < 40u; ++index)
    {
        athena_layout_glyph_t glyph;
        const uint16_t group = (uint16_t)(index / 5u);
        const uint16_t slot = (uint16_t)(index % 5u);
        const float base_x = (float)((group % 4u) * 100u);
        const float base_y = (float)((group / 4u) * 100u);
        float x, y;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (group == 1u || group == 3u)
        {
            x = base_x + (float)(slot * 16u);
            y = base_y;
        }
        else if (slot < 3u)
        {
            x = base_x + (float)(slot * 16u);
            y = base_y;
        }
        else
        {
            x = base_x + (float)((slot - 3u) * 16u);
            y = base_y + 16.0f;
        }
        FLEX_CHECK(glyph.x == x && glyph.y == y);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(stats.command_count == 32u && stats.batch_count == 16u && stats.draw_call_count == 16u);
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
    printf("CSS3 flex content basis: 8 containers, 8 items, 16 DOMRects and 40 glyphs: success\n");
    return 0;
}
