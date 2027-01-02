#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define TRANSFORM_CHECK(expression) \
    if (!(expression)) { printf("Transform translate check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t transform_node(const athena_semantic_image_t* semantic, const char* id)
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
        {"length",25,15,40,30}, {"percent",110,40,40,40}, {"multiple",195,45,30,20},
        {"parent",30,130,80,60}, {"child",45,145,20,20}, {"inherit-parent",130,140,60,50},
        {"inherit-child",145,165,20,20}, {"none",220,120,30,20},
        {"initial",280,120,30,20}, {"unset",340,120,30,20}
    };
    const float translations[10][2] = {{15,-5},{10,20},{5,25},{20,10},{5,5},
        {10,20},{10,20},{0,0},{0,0},{0,0}};
    const float origins[10][2] = {{5,6},{10,20},{0,0},{40,30},{10,10},
        {10,15},{10,15},{5,6},{15,10},{15,10}};
    const uint8_t flags[] = {6,6,6,2,2,6,14,5,17,33};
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
    TRANSFORM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    TRANSFORM_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < 10u; ++index)
    {
        const uint16_t node = transform_node(&semantic, expected[index].id);
        athena_transform_2d_t record;
        uint16_t box_index;
        TRANSFORM_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            if (athena_layout_box(&frame.layout, box_index, &box) == 0u || box.node_index != node)
                continue;
            TRANSFORM_CHECK(fabsf(box.x - expected[index].x) <= 0.0001f &&
                fabsf(box.y - expected[index].y) <= 0.0001f &&
                fabsf(box.width - expected[index].width) <= 0.0001f &&
                fabsf(box.height - expected[index].height) <= 0.0001f);
            break;
        }
        TRANSFORM_CHECK(box_index < frame.layout.boxes.count);
        TRANSFORM_CHECK(athena_transform_2d_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        TRANSFORM_CHECK(record.node_index == node && record.flags == flags[index] &&
            record.matrix[0] == 1.0f && record.matrix[1] == 0.0f && record.matrix[2] == 0.0f &&
            record.matrix[3] == 1.0f && record.matrix[4] == translations[index][0] &&
            record.matrix[5] == translations[index][1] && record.origin[0] == origins[index][0] &&
            record.origin[1] == origins[index][1]);
        TRANSFORM_CHECK(athena_transform_2d(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
    }
    TRANSFORM_CHECK(frame.layout.glyphs.count == 1u);
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data, sizeof(glyph));
        TRANSFORM_CHECK(glyph.x == 45.0f && glyph.y == 145.0f);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_transform_2d_t record;
        TRANSFORM_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_TRANSFORMS_1, 0u) == ATHENA_STATUS_SUCCESS);
        TRANSFORM_CHECK(athena_transform_2d_at(&semantic, 0u, &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_transform_2d_t record;
        uint8_t saved;
        TRANSFORM_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TRANSFORM_2D_1, &section) != 0u && section.count == 10u &&
            section.stride == sizeof(athena_transform_2d_t));
        uint8_t* payload = (uint8_t*)package.payload;
        saved = payload[section.offset + 36u];
        payload[section.offset + 36u] = ATHENA_TRANSFORM_2D_NONE | ATHENA_TRANSFORM_2D_TRANSLATE;
        TRANSFORM_CHECK(athena_transform_2d_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 36u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TRANSFORM_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    TRANSFORM_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(frame.commands.count == 11u && frame.batches.count == 11u &&
        stats.command_count == 11u && stats.batch_count == 11u && stats.draw_call_count == 11u);
    TRANSFORM_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        TRANSFORM_CHECK(output != 0);
        TRANSFORM_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        TRANSFORM_CHECK(fclose(output) == 0);
    }
    TRANSFORM_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TRANSFORM_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Transform translate: 10 matrices, 10 DOMRects and shifted glyph: success\n");
    return 0;
}
