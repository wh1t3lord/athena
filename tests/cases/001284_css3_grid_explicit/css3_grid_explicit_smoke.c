#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid explicit check failed at line %d\n", __LINE__); return 1; } \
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
        {"fixed",0,0,100,50}, {"fixed-a",0,0,40,20}, {"fixed-b",40,0,60,20},
        {"fixed-c",0,20,40,30}, {"percentage",200,0,100,50},
        {"percentage-a",200,0,25,20}, {"percentage-b",225,0,75,20},
        {"placed",400,0,100,50}, {"placed-a",400,0,40,20},
        {"placed-b",440,20,60,30}, {"placed-c",440,0,60,20}
    };
    const char* container_ids[] = {"fixed", "percentage", "placed"};
    const char* item_ids[] = {"fixed-a", "fixed-b", "fixed-c", "percentage-a", "percentage-b",
        "placed-a", "placed-b", "placed-c"};
    const uint16_t lines[][2] = {{1,1},{2,1},{1,2},{1,1},{2,1},{1,1},{2,2},{2,1}};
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
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 12u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 8u);
        GRID_CHECK(containers.stride == 12u && tracks.stride == 12u && items.stride == 12u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        GRID_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    for (index = 0u; index < 3u; ++index)
    {
        athena_css3_grid_container_t container;
        GRID_CHECK(athena_css3_grid_container_at(&semantic, index, 0, &container) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(container.node_index == grid_node(&semantic, container_ids[index]) &&
            container.first_track == index * 4u && container.column_count == 2u &&
            container.row_count == 2u && container.display == ATHENA_CSS3_GRID_DISPLAY_BLOCK &&
            container.flags == 0u);
        GRID_CHECK(athena_css3_grid_container(&semantic, container.node_index, 0, &container) ==
            ATHENA_STATUS_SUCCESS);
    }
    for (index = 0u; index < 12u; ++index)
    {
        athena_css3_grid_track_t track;
        const uint8_t axis = (uint8_t)((index % 4u) >= 2u);
        const uint16_t track_index = (uint16_t)(index % 2u);
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(track.node_index == grid_node(&semantic, container_ids[index / 4u]) &&
            track.axis == axis && track.reserved == 0u);
        GRID_CHECK(athena_css3_grid_track(&semantic, track.node_index, axis, track_index, 0, &track) ==
            ATHENA_STATUS_SUCCESS);
        if (index == 0u) GRID_CHECK(track.length_q4 == 640 && track.kind == ATHENA_CSS3_GRID_TRACK_LENGTH);
        if (index == 1u) GRID_CHECK(track.length_q4 == 960 && track.kind == ATHENA_CSS3_GRID_TRACK_LENGTH);
        if (index == 4u) GRID_CHECK(track.percentage_q4 == 400 && track.kind == ATHENA_CSS3_GRID_TRACK_PERCENTAGE);
        if (index == 5u) GRID_CHECK(track.percentage_q4 == 1200 && track.kind == ATHENA_CSS3_GRID_TRACK_PERCENTAGE);
    }
    for (index = 0u; index < 8u; ++index)
    {
        athena_css3_grid_item_t item;
        GRID_CHECK(athena_css3_grid_item_at(&semantic, index, 0, &item) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(item.node_index == grid_node(&semantic, item_ids[index]) &&
            item.column_line == lines[index][0] && item.row_line == lines[index][1] &&
            item.column_span == 1u && item.row_span == 1u && item.reserved == 0u);
        GRID_CHECK(athena_css3_grid_item(&semantic, item.node_index, 0, &item) == ATHENA_STATUS_SUCCESS);
        if (index == 6u)
        {
            GRID_CHECK(item.flags == (ATHENA_CSS3_GRID_ITEM_COLUMN_EXPLICIT |
                ATHENA_CSS3_GRID_ITEM_ROW_EXPLICIT));
        }
        else
        {
            GRID_CHECK(item.flags == 0u);
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_grid_item_t item;
        GRID_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_GRID_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        GRID_CHECK(athena_css3_grid_item_at(&semantic, 0u, &extension, &item) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_grid_track_t track;
        uint8_t* payload = (uint8_t*)package.payload;
        uint8_t saved;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &section) != 0u);
        saved = payload[section.offset + 11u];
        payload[section.offset + 11u] = 1u;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 11u] = saved;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, 0u, 0, &track) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 8u && frame.batches.count == 8u &&
        stats.command_count == 8u && stats.batch_count == 8u && stats.draw_call_count == 8u);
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
    printf("CSS Grid explicit: 3 containers, 12 tracks, 8 items and 11 exact DOMRects: success\n");
    return 0;
}
