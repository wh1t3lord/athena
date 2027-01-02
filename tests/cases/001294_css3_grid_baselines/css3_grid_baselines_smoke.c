#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid baselines check failed at line %d\n", __LINE__); return 1; } \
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
        {"first",0,0,180,60}, {"first-a",0,4,60,20}, {"first-b",60,0,60,25},
        {"first-c",120,8,60,15}, {"last",240,0,180,100}, {"last-a",240,59,40,40},
        {"last-b",300,83,60,15}, {"last-c",360,75,60,25}
    };
    const float glyph_positions[][2] = {{0,4},{60,0},{120,8},{240,59},{260,59},{240,79},{300,83},{360,75}};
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
    uint16_t index;
    if (argc != 3) return 1;
    GRID_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    GRID_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, tracks, items, alignment;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 2u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 8u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 6u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &alignment) != 0u && alignment.count == 2u);
    }
    for (index = 0u; index < 8u; ++index)
    {
        const uint16_t node = grid_node(&semantic, expected[index].id);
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
    }
    for (index = 0u; index < 2u; ++index)
    {
        athena_css3_grid_alignment_t alignment;
        GRID_CHECK(athena_css3_grid_alignment_at(&semantic, index, 0, &alignment) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(alignment.align_items == (index == 0u ? ATHENA_CSS3_GRID_ALIGNMENT_BASELINE :
            ATHENA_CSS3_GRID_ALIGNMENT_LAST_BASELINE) && alignment.justify_content ==
            ATHENA_CSS3_GRID_ALIGNMENT_NORMAL && alignment.align_content == ATHENA_CSS3_GRID_ALIGNMENT_NORMAL);
    }
    for (index = 0u; index < 8u; ++index)
    {
        athena_css3_grid_track_t track;
        athena_layout_glyph_t glyph;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(track.length_q4 == (index == 7u ? 1600 : 960) &&
            track.kind == (index == 3u || index == 7u ? ATHENA_CSS3_GRID_TRACK_AUTO :
                ATHENA_CSS3_GRID_TRACK_LENGTH));
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        GRID_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 14u && frame.batches.count == 12u &&
        stats.command_count == 14u && stats.batch_count == 12u && stats.draw_call_count == 12u);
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
    printf("CSS Grid baselines: 2 containers, 8 tracks, 6 items and 8 exact DOMRects: success\n");
    return 0;
}
