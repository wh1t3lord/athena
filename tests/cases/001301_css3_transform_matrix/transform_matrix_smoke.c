#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define MATRIX_CHECK(expression) \
    if (!(expression)) { printf("Transform matrix check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define MATRIX_NEAR(a,b) (fabsf((a) - (b)) <= 0.0001f)

static uint16_t matrix_node(const athena_semantic_image_t* semantic, const char* id)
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
        {"rotate",80,50,20,40}, {"rotate-center",260,40,20,40}, {"matrix",380,50,20,40},
        {"skew-x",100,200,60,20}, {"skew-y",250,200,40,60}, {"compose",360,200,40,40},
        {"parent",80,350,20,40}, {"child",80,355,20,20}
    };
    const float matrices[8][6] = {
        {0,1,-1,0,0,0}, {0,1,-1,0,0,0}, {0,1,-1,0,0,0}, {1,0,1,1,0,0},
        {1,1,0,1,0,0}, {0,2,-2,0,0,0}, {0,1,-1,0,0,0}, {2,0,0,2,0,0}
    };
    const float worlds[8][6] = {
        {0,1,-1,0,150,-50}, {0,1,-1,0,330,-210}, {0,1,-1,0,450,-350},
        {1,0,1,1,-200,0}, {1,1,0,1,0,-250}, {0,2,-2,0,800,-600},
        {0,1,-1,0,450,250}, {0,2,-2,0,810,135}
    };
    const float origins[8][2] = {{0,0},{20,10},{0,0},{0,0},{0,0},{0,0},{0,0},{5,5}};
    const uint8_t flags[] = {132,128,132,132,132,196,132,64};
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
    MATRIX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    MATRIX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < 8u; ++index)
    {
        const uint16_t node = matrix_node(&semantic, expected[index].id);
        athena_transform_2d_t record;
        athena_transform_2d_world_t world;
        uint16_t box_index, part;
        MATRIX_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < frame.layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            if (athena_layout_box(&frame.layout, box_index, &box) == 0u || box.node_index != node)
                continue;
            MATRIX_CHECK(MATRIX_NEAR(box.x, expected[index].x) && MATRIX_NEAR(box.y, expected[index].y) &&
                MATRIX_NEAR(box.width, expected[index].width) && MATRIX_NEAR(box.height, expected[index].height));
            break;
        }
        MATRIX_CHECK(box_index < frame.layout.boxes.count);
        MATRIX_CHECK(athena_transform_2d_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
        MATRIX_CHECK(record.node_index == node && record.flags == flags[index] &&
            record.origin[0] == origins[index][0] && record.origin[1] == origins[index][1]);
        for (part = 0u; part < 6u; ++part) MATRIX_CHECK(MATRIX_NEAR(record.matrix[part], matrices[index][part]));
        MATRIX_CHECK(athena_transform_2d_world_at(&semantic, index, 0, &world) == ATHENA_STATUS_SUCCESS);
        MATRIX_CHECK(world.node_index == node);
        for (part = 0u; part < 6u; ++part) MATRIX_CHECK(MATRIX_NEAR(world.matrix[part], worlds[index][part]));
        MATRIX_CHECK(athena_transform_2d_world(&semantic, node, 0, &world) == ATHENA_STATUS_SUCCESS);
    }
    MATRIX_CHECK(frame.layout.glyphs.count == 1u);
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data, sizeof(glyph));
        MATRIX_CHECK(MATRIX_NEAR(glyph.x, 68.0f) && MATRIX_NEAR(glyph.y, 355.0f));
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_transform_2d_t record;
        MATRIX_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_TRANSFORMS_1, 0u) == ATHENA_STATUS_SUCCESS);
        MATRIX_CHECK(athena_transform_2d_at(&semantic, 0u, &extension,
            &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_transform_2d_t record;
        uint8_t* payload = (uint8_t*)package.payload;
        uint8_t saved;
        MATRIX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TRANSFORM_2D_1, &section) != 0u && section.count == 8u &&
            section.stride == sizeof(athena_transform_2d_t));
        saved = payload[section.offset + 36u];
        payload[section.offset + 36u] = ATHENA_TRANSFORM_2D_NONE | ATHENA_TRANSFORM_2D_GENERAL;
        MATRIX_CHECK(athena_transform_2d_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 36u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    MATRIX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    MATRIX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    MATRIX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    MATRIX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    MATRIX_CHECK(frame.commands.count == 9u && frame.batches.count == 9u &&
        stats.command_count == 9u && stats.batch_count == 9u && stats.draw_call_count == 9u);
    MATRIX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        MATRIX_CHECK(output != 0);
        MATRIX_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        MATRIX_CHECK(fclose(output) == 0);
    }
    MATRIX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    MATRIX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Transform matrix: 8 local/world matrices, 8 DOMRects and rotated glyph: success\n");
    return 0;
}
