#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid implicit check failed at line %d\n", __LINE__); return 1; } \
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
        {"overflow",0,0,120,75}, {"overflow-a",0,75,30,15}, {"overflow-b",30,90,40,15},
        {"overflow-c",0,0,30,20}, {"implicit",240,0,120,75}, {"implicit-a",360,0,35,20},
        {"implicit-b",395,75,35,15}, {"implicit-c",240,45,70,30}, {"implicit-d",240,0,30,20},
        {"flow",480,0,120,20}, {"flow-a",480,0,30,20}, {"flow-b",510,0,40,20},
        {"flow-c",550,0,50,20}, {"flow-d",480,20,30,15}, {"flow-e",510,20,40,15}
    };
    const char* item_ids[] = {"overflow-a", "overflow-b", "overflow-c", "implicit-a", "implicit-b",
        "implicit-c", "implicit-d", "flow-a", "flow-b", "flow-c", "flow-d", "flow-e"};
    const uint16_t lines[][2] = {{1,4},{2,5},{1,1},{4,1},{5,4},{1,3},{1,1},
        {1,1},{2,1},{3,1},{1,2},{2,2}};
    const uint8_t spans[][2] = {{1,1},{1,1},{1,1},{1,1},{1,1},{2,1},{1,1},
        {1,1},{1,1},{1,1},{1,1},{1,1}};
    const uint8_t flags[] = {3,3,0,3,3,2,0,0,0,0,0,0};
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
        athena_package_section_t containers, tracks, items;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 3u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 22u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 12u);
        GRID_CHECK(containers.stride == 12u && tracks.stride == 12u && items.stride == 12u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        GRID_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    const uint16_t first_tracks[] = {0u, 8u, 17u};
    const uint16_t column_counts[] = {3u, 5u, 3u};
    const uint16_t row_counts[] = {5u, 4u, 2u};
    for (index = 0u; index < 3u; ++index)
    {
        athena_css3_grid_container_t container;
        GRID_CHECK(athena_css3_grid_container_at(&semantic, index, 0, &container) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(container.first_track == first_tracks[index] && container.column_count == column_counts[index] &&
            container.row_count == row_counts[index]);
    }
    for (index = 0u; index < 12u; ++index)
    {
        athena_css3_grid_item_t item;
        GRID_CHECK(athena_css3_grid_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(item.node_index == grid_node(&semantic, item_ids[index]) &&
            item.column_line == lines[index][0] && item.row_line == lines[index][1] &&
            item.column_span == spans[index][0] && item.row_span == spans[index][1] &&
            item.flags == flags[index] && item.reserved == 0u);
        GRID_CHECK(athena_css3_grid_item(&semantic, item.node_index, 0, &item) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_css3_grid_track_t track;
        const int16_t lengths[] = {480, 640, 800, 320, 400, 480};
        for (index = 0u; index < 6u; ++index)
        {
            GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
            GRID_CHECK(track.length_q4 == lengths[index] && track.percentage_q4 == 0 &&
                track.kind == ATHENA_CSS3_GRID_TRACK_LENGTH);
        }
    }
    for (index = 0u; index < 22u; ++index)
    {
        athena_css3_grid_track_t track;
        const uint8_t implicit = (uint8_t)(index == 6u || index == 7u || index == 11u ||
            index == 12u || index == 16u || index == 21u);
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK((uint8_t)(track.flags & (uint8_t)ATHENA_CSS3_GRID_TRACK_IMPLICIT) ==
            (uint8_t)(implicit != 0u ? ATHENA_CSS3_GRID_TRACK_IMPLICIT : 0u));
        if (implicit != 0u && index != 11u && index != 12u)
        {
            GRID_CHECK(track.length_q4 == 240);
        }
        if (index == 11u || index == 12u)
        {
            GRID_CHECK(track.length_q4 == 560);
        }
    }
    {
        athena_package_section_t section;
        athena_css3_grid_item_t item;
        uint8_t* payload = (uint8_t*)package.payload;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &section) != 0u);
        payload[section.offset + 4u] = 4u;
        GRID_CHECK(athena_css3_grid_item_at(&semantic, 0u, 0, &item) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 4u] = 1u;
        GRID_CHECK(athena_css3_grid_item_at(&semantic, 0u, 0, &item) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 12u && frame.batches.count == 12u &&
        stats.command_count == 12u && stats.batch_count == 12u && stats.draw_call_count == 12u);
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
    printf("CSS Grid implicit: 3 containers, 22 tracks, 12 items and 15 exact DOMRects: success\n");
    return 0;
}
