#include "../../support/render_test.h"

#define UP_DECOR_CHECK(expression) \
    if (!(expression)) { printf("CSS3 text decoration upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static uint16_t up_decor_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t up_decor_owner(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, uint16_t text_index)
{
    athena_layout_text_t text;
    athena_dom_node_t node;
    if (!athena_layout_text(layout, text_index, &text) ||
        !athena_dom_node(semantic, text.node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static uint16_t up_decor_open(const char* path, uint8_t* bytes, uint32_t capacity,
    athena_package_t* package, athena_semantic_image_t* semantic, athena_paint_frame_t* frame,
    athena_test_render_io_t* io)
{
    if (athena_test_render_open(path, bytes, capacity, package, frame, io) != ATHENA_STATUS_SUCCESS)
        return 0u;
    if (package->read_calls != 2u || io->read_calls != 2u ||
        athena_semantic_open(package, semantic) != ATHENA_STATUS_SUCCESS) return 0u;
    return frame->layout.texts.count;
}

static int up_decor_colors(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UP_DECOR_CHECK(up_decor_open(path, bytes, (uint32_t)sizeof(bytes), &package, &semantic, &frame, &io) != 0u);
    {
        const char* ids[3] = {"blue-underline", "gray-overline", "green-line-through"};
        const uint8_t lines[3] = {1u, 2u, 4u};
        const uint32_t colors[3] = {0x0000FFFFu, 0x808080FFu, 0x008000FFu};
        for (uint8_t index = 0u; index < 3u; ++index)
        {
            athena_css3_text_decoration_t record;
            const uint16_t node = up_decor_id(&semantic, ids[index]);
            UP_DECOR_CHECK(node != ATHENA_INVALID_ID16);
            UP_DECOR_CHECK(athena_css3_decoration(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
            UP_DECOR_CHECK(record.line == lines[index] && record.rgba == colors[index]);
        }
    }
    return 0;
}

static int up_decor_multiple(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UP_DECOR_CHECK(up_decor_open(path, bytes, (uint32_t)sizeof(bytes), &package, &semantic, &frame, &io) != 0u);
    {
        uint8_t found = 0u;
        athena_package_section_t section;
        UP_DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_DECORATION_3, &section));
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_text_decoration_t record;
            UP_DECOR_CHECK(athena_css3_decoration_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            if (record.rgba == 0xFF7F50FFu && record.style == ATHENA_CSS3_DECORATION_SOLID) found |= 1u;
            if (record.rgba == 0x87CEEBFFu && record.style == ATHENA_CSS3_DECORATION_DASHED) found |= 2u;
            if (record.rgba == 0x008000FFu && record.style == ATHENA_CSS3_DECORATION_WAVY) found |= 4u;
        }
        UP_DECOR_CHECK(found == 7u);
    }
    return 0;
}

static int up_decor_emphasis_none(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UP_DECOR_CHECK(up_decor_open(path, bytes, (uint32_t)sizeof(bytes), &package, &semantic, &frame, &io) != 0u);
    {
        uint16_t none = 0u;
        athena_package_section_t section;
        UP_DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_EMPHASIS_3, &section));
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_text_emphasis_t record;
            UP_DECOR_CHECK(athena_css3_emphasis_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            if (record.shape == ATHENA_CSS3_EMPHASIS_NONE) ++none;
        }
        UP_DECOR_CHECK(none >= 2u);
    }
    return 0;
}

static int up_decor_shadow(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UP_DECOR_CHECK(up_decor_open(path, bytes, (uint32_t)sizeof(bytes), &package, &semantic, &frame, &io) != 0u);
    {
        uint16_t found = 0u;
        for (uint16_t index = 0u; index < frame.layout.texts.count; ++index)
        {
            athena_layout_text_t text;
            athena_css2_text_shadow_t shadow;
            UP_DECOR_CHECK(athena_layout_text(&frame.layout, index, &text));
            if (text.glyph_count != 5u) continue;
            UP_DECOR_CHECK(athena_css2_text_shadow(&semantic,
                up_decor_owner(&semantic, &frame.layout, index), 0u, &shadow) == ATHENA_STATUS_SUCCESS);
            UP_DECOR_CHECK(text.x == 30.0f && text.y == 30.0f && shadow.color == 0x808080FFu &&
                shadow.x_q4 == 48 && shadow.y_q4 == 48 && shadow.blur_q4 == 0);
            ++found;
        }
        UP_DECOR_CHECK(found == 1u);
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc != 5) return 1;
    if (up_decor_colors(argv[1]) != 0 || up_decor_multiple(argv[2]) != 0 ||
        up_decor_emphasis_none(argv[3]) != 0 || up_decor_shadow(argv[4]) != 0) return 1;
    printf("CSS3 text decoration upstream: colors, styles, emphasis none and shadow: success\n");
    return 0;
}
