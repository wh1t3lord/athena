#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define SCALE_CHECK(expression) \
    if (!(expression)) { printf("Transform scale check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t scale_node(const athena_semantic_image_t* semantic, const char* id)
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
        {"scale",0,10,80,40}, {"scale-x",140,20,60,20}, {"scale-y",240,10,20,60},
        {"scale-xy",310,30,80,20}, {"parent",20,120,120,80}, {"child",30,130,60,60},
        {"compose-a",150,140,40,40}, {"compose-b",240,160,40,40}, {"zero",330,130,0,0},
        {"inherit-parent",20,240,80,40}, {"inherit-child",30,250,40,40}
    };
    const float matrices[11][6] = {
        {2,0,0,2,0,0}, {2,0,0,1,0,0}, {1,0,0,3,0,0}, {2,0,0,0.5f,0,0},
        {2,0,0,2,0,0}, {1.5f,0,0,1.5f,0,0}, {2,0,0,2,10,20}, {2,0,0,2,20,40},
        {0,0,0,0,0,0}, {2,0,0,2,0,0}, {2,0,0,2,0,0}
    };
    const float origins[11][2] = {{20,10},{0,0},{5,5},{10,20},{0,0},{10,10},
        {0,0},{0,0},{10,10},{0,0},{0,0}};
    const uint8_t flags[] = {64,68,68,68,68,64,70,70,64,68,76};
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
    SCALE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    SCALE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < 11u; ++index)
    {
        const uint16_t node = scale_node(&semantic, expected[index].id);
        athena_transform_2d_t record;
        uint16_t box_index;
        SCALE_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            if (athena_layout_box(&frame.layout, box_index, &box) == 0u || box.node_index != node)
                continue;
            SCALE_CHECK(fabsf(box.x - expected[index].x) <= 0.0001f &&
                fabsf(box.y - expected[index].y) <= 0.0001f &&
                fabsf(box.width - expected[index].width) <= 0.0001f &&
                fabsf(box.height - expected[index].height) <= 0.0001f);
            break;
        }
        SCALE_CHECK(box_index < frame.layout.boxes.count);
        SCALE_CHECK(athena_transform_2d_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        SCALE_CHECK(record.node_index == node && record.flags == flags[index] &&
            record.origin[0] == origins[index][0] && record.origin[1] == origins[index][1] &&
            memcmp(record.matrix, matrices[index], sizeof(record.matrix)) == 0);
        SCALE_CHECK(athena_transform_2d(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
    }
    SCALE_CHECK(frame.layout.glyphs.count == 1u);
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data, sizeof(glyph));
        SCALE_CHECK(glyph.x == 30.0f && glyph.y == 130.0f);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_transform_2d_t record;
        SCALE_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_TRANSFORMS_1, 0u) == ATHENA_STATUS_SUCCESS);
        SCALE_CHECK(athena_transform_2d_at(&semantic, 0u, &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_transform_2d_t record;
        uint8_t* payload = (uint8_t*)package.payload;
        uint8_t saved;
        SCALE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TRANSFORM_2D_1, &section) != 0u && section.count == 11u &&
            section.stride == sizeof(athena_transform_2d_t));
        saved = payload[section.offset + 36u];
        payload[section.offset + 36u] = ATHENA_TRANSFORM_2D_NONE | ATHENA_TRANSFORM_2D_SCALE;
        SCALE_CHECK(athena_transform_2d_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 36u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SCALE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    SCALE_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    SCALE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SCALE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SCALE_CHECK(frame.commands.count == 11u && frame.batches.count == 11u &&
        stats.command_count == 11u && stats.batch_count == 11u && stats.draw_call_count == 11u);
    SCALE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        SCALE_CHECK(output != 0);
        SCALE_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        SCALE_CHECK(fclose(output) == 0);
    }
    SCALE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SCALE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Transform scale: 11 matrices, 11 DOMRects and nested origin: success\n");
    return 0;
}
