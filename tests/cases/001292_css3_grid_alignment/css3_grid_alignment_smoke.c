#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid alignment check failed at line %d\n", __LINE__); return 1; } \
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
        {"content",0,0,200,120}, {"content-a",75,0,20,10}, {"content-b",95,100,30,20},
        {"spacing",240,0,180,160}, {"spacing-a",260,40,20,20}, {"spacing-b",380,100,20,20},
        {"items",480,0,140,100}, {"items-a",510,11,10,8}, {"items-b",520,52,10,8},
        {"items-c",495,30,10,8}, {"end",0,160,100,60}, {"end-a",60,160,20,10},
        {"end-b",80,170,20,10}, {"automatic",240,240,160,80},
        {"automatic-a",240,240,72,40}, {"automatic-b",312,280,88,40}
    };
    const char* container_ids[] = {"content", "spacing", "items", "end", "automatic"};
    const char* item_ids[] = {"content-a", "content-b", "spacing-a", "spacing-b", "items-a",
        "items-b", "items-c", "end-a", "end-b", "automatic-a", "automatic-b"};
    const uint8_t justify_content[] = {5,13,1,11,1};
    const uint8_t align_content[] = {12,14,1,10,2};
    const uint8_t justify_items[] = {1,1,4,1,1};
    const uint8_t align_items[] = {1,1,5,1,1};
    const uint8_t justify_self[] = {0,0,0,0,0,3,5,0,0,0,0};
    const uint8_t align_self[] = {0,0,0,0,0,4,3,0,0,0,0};
    const int16_t track_lengths[] = {
        320,480,160,320, 320,320,320,320,320, 640,640,480,480,
        320,320,160,160, 1152,1408,640,640
    };
    const float glyph_positions[][2] = {{240,240},{312,280},{328,280}};
    ATHENA_ALIGNAS(64) uint8_t bytes[40960];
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
        athena_package_section_t containers, tracks, items, alignment, item_alignment;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 5u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 21u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 11u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &alignment) != 0u && alignment.count == 5u &&
            alignment.stride == 10u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1, &item_alignment) != 0u &&
            item_alignment.count == 11u && item_alignment.stride == 8u);
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        GRID_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    for (index = 0u; index < 5u; ++index)
    {
        athena_css3_grid_alignment_t alignment;
        GRID_CHECK(athena_css3_grid_alignment_at(&semantic, index, 0, &alignment) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(alignment.node_index == grid_node(&semantic, container_ids[index]) &&
            alignment.justify_content == justify_content[index] && alignment.align_content == align_content[index] &&
            alignment.justify_items == justify_items[index] && alignment.align_items == align_items[index] &&
            alignment.flags == 0u && alignment.reserved == 0u);
        GRID_CHECK(athena_css3_grid_alignment(&semantic, alignment.node_index, 0, &alignment) == ATHENA_STATUS_SUCCESS);
    }
    for (index = 0u; index < 11u; ++index)
    {
        athena_css3_grid_item_alignment_t alignment;
        GRID_CHECK(athena_css3_grid_item_alignment_at(&semantic, index, 0, &alignment) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(alignment.node_index == grid_node(&semantic, item_ids[index]) &&
            alignment.justify_self == justify_self[index] && alignment.align_self == align_self[index] &&
            alignment.flags == 0u && alignment.reserved == 0u);
        GRID_CHECK(athena_css3_grid_item_alignment(&semantic, alignment.node_index, 0, &alignment) == ATHENA_STATUS_SUCCESS);
    }
    for (index = 0u; index < 21u; ++index)
    {
        athena_css3_grid_track_t track;
        GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(track.length_q4 == track_lengths[index] &&
            track.kind == (index < 17u ? ATHENA_CSS3_GRID_TRACK_LENGTH : ATHENA_CSS3_GRID_TRACK_AUTO));
    }
    GRID_CHECK(frame.layout.texts.count == 2u && frame.layout.glyphs.count == 3u);
    for (index = 0u; index < 3u; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        GRID_CHECK(glyph.x == glyph_positions[index][0] && glyph.y == glyph_positions[index][1]);
    }
    {
        athena_package_section_t section;
        athena_css3_grid_alignment_t alignment;
        athena_css3_grid_item_alignment_t item_alignment;
        uint8_t* payload = (uint8_t*)package.payload;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1, &section) != 0u);
        payload[section.offset + 4u] = ATHENA_CSS3_GRID_ALIGNMENT_SPACE_BETWEEN;
        GRID_CHECK(athena_css3_grid_item_alignment_at(&semantic, 0u, 0, &item_alignment) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 4u] = ATHENA_CSS3_GRID_ALIGNMENT_AUTO;
        GRID_CHECK(athena_css3_grid_item_alignment_at(&semantic, 0u, 0, &item_alignment) == ATHENA_STATUS_SUCCESS);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &section) != 0u);
        payload[section.offset + 8u] = 1u;
        GRID_CHECK(athena_css3_grid_alignment_at(&semantic, 0u, 0, &alignment) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 8u] = 0u;
        GRID_CHECK(athena_css3_grid_alignment_at(&semantic, 0u, 0, &alignment) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 13u && frame.batches.count == 13u &&
        stats.command_count == 13u && stats.batch_count == 13u && stats.draw_call_count == 13u);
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
    printf("CSS Grid alignment: 5 containers, 21 tracks, 11 items and 16 exact DOMRects: success\n");
    return 0;
}
