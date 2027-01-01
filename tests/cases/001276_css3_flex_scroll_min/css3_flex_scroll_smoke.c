#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex scroll minimum check failed at line %d\n", __LINE__); return 1; } \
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
    struct expected_overflow { const char* id; uint8_t x, y; };
    const struct expected_box expected[] = {
        {"visible",0,0,40,40}, {"visible-item",0,0,80,40},
        {"hidden",80,0,40,40}, {"hidden-item",80,0,0,40},
        {"scroll",160,0,40,40}, {"scroll-item",160,0,0,40},
        {"auto",240,0,40,40}, {"auto-item",240,0,0,40},
        {"clip",320,0,40,40}, {"clip-item",320,0,80,40},
        {"x-hidden",400,0,40,40}, {"x-hidden-item",400,0,0,40},
        {"y-hidden",480,0,40,40}, {"y-hidden-item",480,0,0,40},
        {"column-y-hidden",0,100,80,30}, {"column-y-hidden-item",0,100,80,0},
        {"column-x-hidden",120,100,80,30}, {"column-x-hidden-item",120,100,80,0}
    };
    const struct expected_overflow overflow[] = {
        {"hidden-item",1,1}, {"scroll-item",2,2}, {"auto-item",3,3}, {"clip-item",4,4},
        {"x-hidden-item",1,3}, {"y-hidden-item",3,1},
        {"column-y-hidden-item",3,1}, {"column-x-hidden-item",1,3}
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
        athena_package_section_t containers, items, overflow_records;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u && containers.count == 9u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u && items.count == 9u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_OVERFLOW_3, &overflow_records) != 0u &&
            overflow_records.stride == 14u);
        FLEX_CHECK(containers.stride == 12u && items.stride == 18u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
        if ((index & 1u) == 0u)
        {
            athena_css3_flex_container_t container;
            FLEX_CHECK(athena_css3_flex_container(&semantic, flex_node(&semantic, expected[index].id), 0,
                &container) == ATHENA_STATUS_SUCCESS);
        }
        else
        {
            athena_css3_flex_item_t item;
            FLEX_CHECK(athena_css3_flex_item(&semantic, flex_node(&semantic, expected[index].id), 0,
                &item) == ATHENA_STATUS_SUCCESS && item.basis_length_q4 == 0 &&
                item.basis_kind == ATHENA_CSS3_FLEX_BASIS_LENGTH);
        }
    }
    for (index = 0u; index < sizeof(overflow) / sizeof(overflow[0]); ++index)
    {
        athena_css3_overflow_t record;
        FLEX_CHECK(athena_css3_overflow(&semantic, flex_node(&semantic, overflow[index].id), 0,
            &record) == ATHENA_STATUS_SUCCESS && record.overflow_x == overflow[index].x &&
            record.overflow_y == overflow[index].y);
    }
    FLEX_CHECK(frame.layout.texts.count == 11u && frame.layout.glyphs.count == 39u);
    FLEX_CHECK(frame.commands.count == 13u && frame.batches.count == 11u);
    for (index = 0u; index < 39u; ++index)
    {
        athena_layout_glyph_t glyph;
        float x, y;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (index < 35u)
        {
            x = (float)((index / 5u) * 80u + (index % 5u) * 16u);
            y = 0.0f;
        }
        else
        {
            x = index < 37u ? 0.0f : 120.0f;
            y = (index == 35u || index == 37u) ? 100.0f : 110.0f;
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
    printf("CSS3 flex scroll render stats: commands=%u batches=%u draws=%u\n",
        (unsigned)stats.command_count, (unsigned)stats.batch_count, (unsigned)stats.draw_call_count);
    FLEX_CHECK(stats.command_count == 13u && stats.batch_count == 11u && stats.draw_call_count == 4u);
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
    printf("CSS3 flex scroll minimum: 9 containers, 9 items, 18 DOMRects and 39 glyphs: success\n");
    return 0;
}
