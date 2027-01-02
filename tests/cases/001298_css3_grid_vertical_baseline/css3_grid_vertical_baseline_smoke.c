#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid vertical baseline check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t grid_node(const athena_semantic_image_t* semantic, const char* id)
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

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height; };
    const struct expected_box expected[] = {
        {"target",0,0,206,666}, {"item0",123,3,60,100}, {"item1",108,103,60,150},
        {"item2",129,253,32,80}, {"item3",23,333,60,100}, {"item4",38,433,60,150},
        {"item5",45,583,32,80}
    };
    const int16_t lengths[] = {1600,2400,1280,1600,2400,1280,3200};
    const float glyph_x[6][2] = {{143,123},{108,138},{129,145},{43,63},{68,38},{61,45}};
    const float glyph_y[] = {3,103,253,333,433,583};
    const uint16_t font_sizes[] = {20,30,16,20,30,16};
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
    GRID_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    GRID_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, tracks, items, alignment;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 1u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 7u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 6u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &alignment) != 0u && alignment.count == 1u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1, &alignment) != 0u && alignment.count == 6u);
    }
    {
        athena_css3_grid_container_t container;
        athena_css3_grid_alignment_t alignment;
        GRID_CHECK(athena_css3_grid_container_at(&semantic, 0u, 0, &container) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(container.column_count == 6u && container.row_count == 1u &&
            container.flags == ATHENA_CSS3_GRID_CONTAINER_FLOW_COLUMN);
        GRID_CHECK(athena_css3_grid_alignment_at(&semantic, 0u, 0, &alignment) == ATHENA_STATUS_SUCCESS &&
            alignment.align_items == ATHENA_CSS3_GRID_ALIGNMENT_LAST_BASELINE);
    }
    for (index = 0u; index < 7u; ++index)
    {
        const uint16_t node = grid_node(&semantic, expected[index].id);
        athena_css3_grid_track_t track;
        uint16_t box_index;
        GRID_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            if (athena_layout_box(&frame.layout, box_index, &box) == 0u || box.node_index != node)
                continue;
            GRID_CHECK(fabsf(box.x - expected[index].x) <= 0.0001f &&
                fabsf(box.y - expected[index].y) <= 0.0001f &&
                fabsf(box.width - expected[index].width) <= 0.0001f &&
                fabsf(box.height - expected[index].height) <= 0.0001f);
            break;
        }
        GRID_CHECK(box_index < frame.layout.boxes.count);
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(track.length_q4 == lengths[index] && track.kind == ATHENA_CSS3_GRID_TRACK_AUTO &&
            track.flags == ATHENA_CSS3_GRID_TRACK_IMPLICIT);
        if (index == 0u) continue;
        {
            athena_css3_grid_item_t item;
            athena_css3_grid_item_alignment_t alignment;
            GRID_CHECK(athena_css3_grid_item_at(&semantic, index - 1u, 0, &item) == ATHENA_STATUS_SUCCESS);
            GRID_CHECK(item.column_line == index && item.row_line == 1u &&
                item.column_span == 1u && item.row_span == 1u);
            GRID_CHECK(athena_css3_grid_item_alignment_at(&semantic, index - 1u, 0,
                &alignment) == ATHENA_STATUS_SUCCESS);
            GRID_CHECK(alignment.align_self == ((index == 1u || index == 4u) ?
                ATHENA_CSS3_GRID_ALIGNMENT_BASELINE : ATHENA_CSS3_GRID_ALIGNMENT_AUTO));
        }
    }
    for (index = 0u; index < 60u; ++index)
    {
        const uint16_t item = (uint16_t)(index / 10u);
        const uint16_t line = (uint16_t)((index / 5u) & 1u);
        const uint16_t character = (uint16_t)(index % 5u);
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        GRID_CHECK(glyph.x == glyph_x[item][line] &&
            glyph.y == glyph_y[item] + (float)(character * font_sizes[item]));
        GRID_CHECK((glyph.flags & (ATHENA_LAYOUT_GLYPH_VERTICAL | ATHENA_LAYOUT_GLYPH_SIDEWAYS)) ==
            (ATHENA_LAYOUT_GLYPH_VERTICAL | ATHENA_LAYOUT_GLYPH_SIDEWAYS));
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 19u && frame.batches.count == 13u &&
        stats.command_count == 19u && stats.batch_count == 13u && stats.draw_call_count == 11u);
    GRID_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        GRID_CHECK(output != 0);
        GRID_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        GRID_CHECK(fclose(output) == 0);
    }
    GRID_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS Grid vertical baseline: 7 tracks, 7 DOMRects and 60 glyphs: success\n");
    return 0;
}
