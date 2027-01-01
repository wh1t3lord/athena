#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid intrinsic check failed at line %d\n", __LINE__); return 1; } \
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

static int check_box(const athena_layout_image_t* layout, const athena_semantic_image_t* semantic,
    const char* id, float x, float y, float width, float height)
{
    athena_layout_box_t box;
    const uint16_t node = grid_node(semantic, id);
    uint16_t index;
    GRID_CHECK(node != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, &box) != 0u && box.node_index == node)
        {
            GRID_CHECK(fabsf(box.x - x) <= 0.0001f && fabsf(box.y - y) <= 0.0001f &&
                fabsf(box.width - width) <= 0.0001f && fabsf(box.height - height) <= 0.0001f);
            return 0;
        }
    return 1;
}

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height; };
    const struct expected_box expected[] = {
        {"automatic",0,0,120,60}, {"automatic-a",0,0,32,16},
        {"automatic-b",32,16,56,16}, {"automatic-c",88,32,32,32},
        {"minimum",240,0,120,60}, {"minimum-a",240,0,32,32},
        {"minimum-b",272,32,88,28}, {"maximum",480,0,120,60},
        {"maximum-a",480,0,80,16}, {"maximum-b",560,16,40,44}
    };
    const char* item_ids[] = {"automatic-a", "automatic-b", "automatic-c", "minimum-a",
        "minimum-b", "maximum-a", "maximum-b"};
    const uint16_t lines[][2] = {{1,1},{2,2},{3,3},{1,1},{2,2},{1,1},{2,2}};
    const float glyph_positions[][2] = {
        {0,0},{16,0},{32,16},{48,16},{88,32},{104,32},{120,32},{88,48},{104,48},
        {240,0},{256,0},{272,0},{240,16},{256,16},
        {480,0},{496,0},{512,0},{528,0},{544,0}
    };
    const int16_t track_lengths[] = {512,896,512,256,256,512,512,1408,512,448,1280,640,256,704};
    const uint8_t track_kinds[] = {4,5,6,4,5,7,6,5,6,5,7,5,7,5};
    const uint8_t track_flags[] = {0,0,8,0,0,8,0,0,0,0,0,0,0,0};
    const uint16_t first_tracks[] = {0,6,10};
    const uint16_t column_counts[] = {3,2,2};
    const uint16_t row_counts[] = {3,2,2};
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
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
    athena_status_t open_status;
    uint16_t index;
    if (argc != 3) return 1;
    open_status = athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io);
    if (open_status != ATHENA_STATUS_SUCCESS || package.read_calls != 2u)
        printf("CSS Grid intrinsic open status=%d reads=%u\n", (int)open_status, (unsigned)package.read_calls);
    GRID_CHECK(open_status == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    GRID_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, tracks, items;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 3u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 14u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 7u);
        GRID_CHECK(containers.stride == 12u && tracks.stride == 12u && items.stride == 12u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        GRID_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    for (index = 0u; index < 3u; ++index)
    {
        athena_css3_grid_container_t container;
        GRID_CHECK(athena_css3_grid_container_at(&semantic, index, 0, &container) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(container.first_track == first_tracks[index] &&
            container.column_count == column_counts[index] && container.row_count == row_counts[index]);
    }
    for (index = 0u; index < 7u; ++index)
    {
        athena_css3_grid_item_t item;
        GRID_CHECK(athena_css3_grid_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(item.node_index == grid_node(&semantic, item_ids[index]) &&
            item.column_line == lines[index][0] && item.row_line == lines[index][1] &&
            item.column_span == 1u && item.row_span == 1u && item.flags == 3u && item.reserved == 0u);
    }
    for (index = 0u; index < 14u; ++index)
    {
        athena_css3_grid_track_t track;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(track.length_q4 == track_lengths[index] && track.percentage_q4 == 0 &&
            track.kind == track_kinds[index] && track.flags == track_flags[index]);
        GRID_CHECK(athena_css3_grid_track(&semantic, track.node_index, track.axis,
            (uint16_t)(index < 3u ? index : index < 6u ? index - 3u :
            index < 8u ? index - 6u : index < 10u ? index - 8u :
            index < 12u ? index - 10u : index - 12u), 0, &track) == ATHENA_STATUS_SUCCESS);
    }
    GRID_CHECK(frame.layout.texts.count == 11u && frame.layout.glyphs.count == 19u);
    for (index = 0u; index < 19u; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        GRID_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
    }
    {
        athena_package_section_t section;
        athena_css3_grid_track_t track;
        uint8_t* payload = (uint8_t*)package.payload;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &section) != 0u);
        payload[section.offset + 6u] = 1u;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 6u] = 0u;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_SUCCESS);
        payload[section.offset + 9u] = 8u;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 9u] = ATHENA_CSS3_GRID_TRACK_AUTO;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 18u && frame.batches.count == 12u &&
        stats.command_count == 18u && stats.batch_count == 12u && stats.draw_call_count == 12u);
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
    printf("CSS Grid intrinsic: 3 containers, 14 tracks, 7 items, 10 DOMRects and 19 glyphs: success\n");
    return 0;
}
