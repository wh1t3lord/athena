#include "../../support/render_test.h"

#define TABLE_CHECK(expression) \
    if (!(expression)) { printf("CSS2.1 table/content check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static uint16_t table_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int table_caption(const athena_semantic_image_t* image, const char* id,
    uint8_t side, uint8_t suppressed)
{
    const uint16_t node = table_node(image, id);
    athena_css2_table_t table;
    athena_css21_delta_t delta;
    if (node == ATHENA_INVALID_ID16 || athena_css2_table(image, node, &table) != ATHENA_STATUS_SUCCESS ||
        table.caption_side != side || athena_css21_delta(image, node, &delta) != ATHENA_STATUS_SUCCESS ||
        (delta.flags & ATHENA_CSS21_CAPTION_SUPPRESSED) != suppressed) return 0;
    return 1;
}

static int table_box_y(const athena_paint_frame_t* frame, const athena_semantic_image_t* semantic,
    const char* id, float y)
{
    const uint16_t node = table_node(semantic, id);
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(&frame->layout, index, &box) && box.node_index == node && box.y == y)
            return 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t render;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    if (argc < 2 || argc > 3) return 1;
    TABLE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    TABLE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(semantic.nodes.count == 37u && semantic.rules.count == 8u &&
        frame.layout.boxes.count == 19u && frame.layout.texts.count == 8u &&
        frame.layout.glyphs.count == 8u && frame.commands.count == 44u &&
        frame.batches.count == 12u && frame.clips.count == 0u);
    TABLE_CHECK(table_caption(&semantic, "cap-left", ATHENA_CSS2_CAPTION_TOP,
        ATHENA_CSS21_CAPTION_SUPPRESSED));
    TABLE_CHECK(table_caption(&semantic, "cap-right", ATHENA_CSS2_CAPTION_BOTTOM,
        ATHENA_CSS21_CAPTION_SUPPRESSED));
    TABLE_CHECK(table_caption(&semantic, "cap-top", ATHENA_CSS2_CAPTION_TOP, 0u));
    TABLE_CHECK(table_box_y(&frame, &semantic, "cap-left", 0.0f));
    TABLE_CHECK(table_box_y(&frame, &semantic, "cap-right", 64.0f));
    TABLE_CHECK(table_box_y(&frame, &semantic, "cap-top", 80.0f));
    {
        athena_css2_content_t content;
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        athena_layout_glyph_t glyph;
        const uint16_t node = table_node(&semantic, "marker-one");
        TABLE_CHECK(athena_css2_content(&semantic, node, ATHENA_CSS2_CONTENT_BEFORE, &content) ==
            ATHENA_STATUS_SUCCESS);
        TABLE_CHECK((content.flags & ATHENA_CSS2_CONTENT_MARKER) != 0u &&
            content.marker_offset_q4 == 0 && content.text_count == 1u && content.glyph_count == 1u);
        TABLE_CHECK(athena_layout_text(&frame.layout, content.first_text, &text));
        TABLE_CHECK(text.x == -8.0f && text.y == 120.0f && text.first_glyph == content.first_glyph);
        TABLE_CHECK(athena_layout_glyphs(&frame.layout, content.first_text, &glyphs) == ATHENA_STATUS_SUCCESS);
        memcpy(&glyph, glyphs.data, sizeof(glyph));
        TABLE_CHECK(glyph.codepoint == 42u && glyph.x == -8.0f && glyph.y == 120.0f);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TABLE_CHECK(athena_render_init(&render, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    TABLE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(athena_render_draw(&render, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(athena_render_readback(&render, &target) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(stats.command_count == 44u && stats.batch_count == 12u && stats.draw_call_count == 12u);
    if (argc == 3u)
    {
        FILE* output = fopen(argv[2], "wb");
        TABLE_CHECK(output != 0);
        TABLE_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        TABLE_CHECK(fclose(output) == 0);
    }
    TABLE_CHECK(athena_render_target_release(&render, &target) == ATHENA_STATUS_SUCCESS);
    TABLE_CHECK(athena_render_release(&render) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2.1 table/content: caption sides, bottom placement and zero marker offset: success\n");
    return 0;
}
