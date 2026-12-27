#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_CONTROLS_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 controls check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

typedef struct html50_controls_box_expected_t
{
    const char* id;
    float x;
    float y;
    float width;
    float height;
    uint32_t background;
} html50_controls_box_expected_t;

static int html50_controls_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_controls_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_controls_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html50_controls_near(float left, float right)
{
    return (left > right ? left - right : right - left) < 0.01f;
}

static int html50_controls_write(const char* path, const uint8_t* pixels)
{
    FILE* file = fopen(path, "wb");
    int result;
    if (file == 0) return 0;
    result = fwrite(pixels, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, file) ==
        ATHENA_TEST_RENDER_PIXEL_BYTES;
    if (fclose(file) != 0) result = 0;
    return result;
}

int main(int argc, char** argv)
{
    static const html50_controls_box_expected_t expected[] = {
        {"text", 10.0f, 10.0f, 80.0f, 20.0f, 0xE0E0E0FFu},
        {"password", 100.0f, 10.0f, 80.0f, 20.0f, 0xE0E0E0FFu},
        {"check", 200.0f, 10.0f, 16.0f, 16.0f, 0x202020FFu},
        {"radio_a", 224.0f, 10.0f, 16.0f, 16.0f, 0xA0A0A0FFu},
        {"radio_b", 248.0f, 10.0f, 16.0f, 16.0f, 0x202020FFu},
        {"single", 300.0f, 10.0f, 60.0f, 20.0f, 0xE0E0E0FFu},
        {"area", 10.0f, 50.0f, 80.0f, 32.0f, 0xE0E0E0FFu},
        {"submit", 100.0f, 50.0f, 32.0f, 20.0f, 0xE0E0E0FFu},
        {"button", 150.0f, 50.0f, 64.0f, 20.0f, 0xE0E0E0FFu},
        {"image", 240.0f, 50.0f, 24.0f, 24.0f, 0u}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t ordinary_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_package_t ordinary;
    athena_paint_frame_t frame;
    athena_paint_frame_t ordinary_frame;
    athena_test_render_io_t io;
    athena_test_render_io_t ordinary_io;
    athena_semantic_image_t semantic;
    athena_layout_image_t layout;
    athena_config_t config = athena_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    uint16_t found = 0u;
    if (argc != 3 && argc != 4) return 1;
    HTML50_CONTROLS_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_CONTROLS_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_html50_controls_open(&package, &config, &layout) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_test_render_open(argv[2], ordinary_bytes,
        (uint32_t)sizeof(ordinary_bytes), &ordinary, &ordinary_frame, &ordinary_io) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_html50_controls_open(&ordinary, &config, &layout) ==
        ATHENA_STATUS_PROFILE_MISMATCH);
    HTML50_CONTROLS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_CONTROLS, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_html50_controls_open(&package, &config, &layout) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_CONTROLS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_CONTROLS, 1u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_html50_controls_open(&package, &config, &layout) ==
        ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        const uint16_t node = html50_controls_find(&semantic, expected[index].id);
        uint16_t box_index;
        uint8_t matched = 0u;
        HTML50_CONTROLS_CHECK(node != ATHENA_INVALID_ID16);
        for (box_index = 0u; box_index < layout.boxes.count; ++box_index)
        {
            athena_layout_box_t box;
            HTML50_CONTROLS_CHECK(athena_layout_box(&layout, box_index, &box));
            if (box.node_index != node) continue;
            HTML50_CONTROLS_CHECK(html50_controls_near(box.x, expected[index].x) &&
                html50_controls_near(box.y, expected[index].y) &&
                html50_controls_near(box.width, expected[index].width) &&
                html50_controls_near(box.height, expected[index].height) &&
                box.background == expected[index].background);
            matched = 1u;
            ++found;
        }
        HTML50_CONTROLS_CHECK(matched != 0u);
    }
    HTML50_CONTROLS_CHECK(found == 10u);
    for (index = 0u; index < layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        HTML50_CONTROLS_CHECK(athena_layout_box(&layout, index, &box));
        HTML50_CONTROLS_CHECK(box.node_index != html50_controls_find(&semantic, "hidden"));
    }
    {
        const uint16_t text_node = html50_controls_find(&semantic, "text");
        const uint16_t password_node = html50_controls_find(&semantic, "password");
        const uint16_t single_node = html50_controls_find(&semantic, "single");
        const uint16_t area_node = html50_controls_find(&semantic, "area");
        const uint16_t submit_node = html50_controls_find(&semantic, "submit");
        const uint16_t button_node = html50_controls_find(&semantic, "button");
        uint16_t area_child = ATHENA_INVALID_ID16;
        uint16_t button_child = ATHENA_INVALID_ID16;
        uint8_t seen = 0u;
        athena_dom_node_t area;
        athena_dom_node_t button;
        HTML50_CONTROLS_CHECK(athena_dom_node(&semantic, area_node, &area) &&
            athena_dom_node(&semantic, button_node, &button));
        area_child = area.first_child;
        button_child = button.first_child;
        for (index = 0u; index < layout.texts.count; ++index)
        {
            athena_layout_text_t text;
            athena_package_section_view_t glyphs;
            athena_text_view_t value;
            HTML50_CONTROLS_CHECK(athena_layout_text(&layout, index, &text));
            HTML50_CONTROLS_CHECK(athena_layout_glyphs(&layout, index, &glyphs) ==
                ATHENA_STATUS_SUCCESS);
            HTML50_CONTROLS_CHECK(athena_semantic_string(&semantic, text.text_id, &value));
            if (text.node_index == text_node)
            {
                HTML50_CONTROLS_CHECK(html50_controls_equal(value, "Hello") &&
                    (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) != 0u && glyphs.count == 5u);
                seen |= 1u;
            }
            else if (text.node_index == password_node)
            {
                uint16_t glyph_index;
                HTML50_CONTROLS_CHECK((text.flags & ATHENA_LAYOUT_TEXT_CONTROL) != 0u &&
                    glyphs.count == 6u);
                for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
                {
                    const athena_layout_glyph_t* glyph = (const athena_layout_glyph_t*)(
                        glyphs.data + (size_t)glyph_index * sizeof(athena_layout_glyph_t));
                    HTML50_CONTROLS_CHECK(glyph->codepoint == (uint32_t)'*');
                }
                seen |= 2u;
            }
            else if (text.node_index == single_node)
            {
                HTML50_CONTROLS_CHECK(html50_controls_equal(value, "B") &&
                    (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) != 0u && glyphs.count == 1u);
                seen |= 4u;
            }
            else if (text.node_index == submit_node)
            {
                HTML50_CONTROLS_CHECK(html50_controls_equal(value, "Go") &&
                    (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) != 0u && glyphs.count == 2u);
                seen |= 8u;
            }
            else if (text.node_index == area_child)
            {
                HTML50_CONTROLS_CHECK(html50_controls_equal(value, "one\ntwo") &&
                    (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) == 0u && glyphs.count == 3u &&
                    (html50_controls_near(text.y, 50.0f) || html50_controls_near(text.y, 66.0f)));
                if (html50_controls_near(text.y, 50.0f)) seen |= 16u;
                else seen |= 32u;
            }
            else if (text.node_index == button_child)
            {
                HTML50_CONTROLS_CHECK(html50_controls_equal(value, "Press") &&
                    (text.flags & ATHENA_LAYOUT_TEXT_CONTROL) == 0u && glyphs.count == 5u);
                seen |= 64u;
            }
        }
        HTML50_CONTROLS_CHECK(seen == 127u);
    }
    {
        uint8_t image_found = 0u;
        for (index = 0u; index < frame.commands.count; ++index)
        {
            athena_paint_command_t command;
            HTML50_CONTROLS_CHECK(athena_paint_command(&frame, index, &command));
            if (command.kind == ATHENA_PAINT_IMAGE)
            {
                HTML50_CONTROLS_CHECK(html50_controls_near(command.x, 240.0f) &&
                    html50_controls_near(command.y, 50.0f) &&
                    html50_controls_near(command.width, 24.0f) &&
                    html50_controls_near(command.height, 24.0f));
                image_found = 1u;
            }
        }
        HTML50_CONTROLS_CHECK(image_found != 0u && frame.commands.count == 19u &&
            frame.batches.count == 13u);
    }
    HTML50_CONTROLS_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    {
        athena_render_config_t render_config = athena_render_config_create();
        render_config.clear_color = 0xFFFFFFFFu;
        HTML50_CONTROLS_CHECK(athena_render_init(&context, storage,
            (uint32_t)sizeof(storage), &render_config) == ATHENA_STATUS_SUCCESS);
    }
    HTML50_CONTROLS_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_test_render_hash(&target) == 0xED077C05u &&
        stats.batch_count == 13u && stats.command_count == 19u && stats.draw_call_count == 13u);
    if (argc == 4) { HTML50_CONTROLS_CHECK(html50_controls_write(argv[3], pixels.data)); }
    HTML50_CONTROLS_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML50_CONTROLS_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("html5.0 controls: 10 boxes, text/password/select/textarea/buttons/image, RGBA 0xED077C05: success\n");
    return 0;
}
