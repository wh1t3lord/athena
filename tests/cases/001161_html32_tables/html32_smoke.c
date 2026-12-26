#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML32_CHECK(expression) \
    if (!(expression)) { \
        printf("html3.2 check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html32_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static int html32_has_text(const athena_semantic_image_t* image, const char* expected)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT)
            continue;
        if (athena_semantic_string(image, node.text_id, &text) && html32_equal(text, expected))
            return 1;
    }
    return 0;
}

static uint16_t html32_find_after(const athena_semantic_image_t* image,
    const char* name, uint16_t start)
{
    uint16_t index;
    for (index = start; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
            continue;
        if (athena_semantic_string(image, node.name_id, &text) && html32_equal(text, name))
            return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html32_child(const athena_semantic_image_t* image,
    uint16_t parent, const char* name)
{
    athena_dom_node_t node;
    uint16_t child;
    if (!athena_dom_node(image, parent, &node)) return ATHENA_INVALID_ID16;
    for (child = node.first_child; child != ATHENA_INVALID_ID16;
        child = node.next_sibling)
    {
        athena_text_view_t text;
        if (!athena_dom_node(image, child, &node)) return ATHENA_INVALID_ID16;
        if (athena_semantic_string(image, node.name_id, &text) && html32_equal(text, name))
            return child;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html32_next(const athena_semantic_image_t* image,
    uint16_t previous, const char* name)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, previous, &node)) return ATHENA_INVALID_ID16;
    for (previous = node.next_sibling; previous != ATHENA_INVALID_ID16;
        previous = node.next_sibling)
    {
        athena_text_view_t text;
        if (!athena_dom_node(image, previous, &node)) return ATHENA_INVALID_ID16;
        if (athena_semantic_string(image, node.name_id, &text) && html32_equal(text, name))
            return previous;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html32_number(const athena_semantic_image_t* image,
    uint16_t node_index, const char* name)
{
    athena_dom_attribute_t attribute;
    athena_text_view_t text;
    uint16_t result = 0u;
    uint16_t index;
    if (!athena_dom_attribute_find(image, node_index, athena_text_view_from_z(name),
        &attribute) || !athena_semantic_string(image, attribute.value_id, &text)) return 0u;
    for (index = 0u; index < text.size; ++index)
    {
        if (text.data[index] < '0' || text.data[index] > '9') return 0u;
        result = (uint16_t)(result * 10u + (uint16_t)(text.data[index] - '0'));
    }
    return result;
}

static int html32_box(const athena_layout_image_t* layout, uint16_t node_index,
    athena_layout_box_t* box)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, box) && box->node_index == node_index) return 1;
    return 0;
}

static int html32_near(float left, float right)
{
    const float delta = left > right ? left - right : right - left;
    return delta < 0.02f;
}

static int html32_write(const char* path, const uint8_t* pixels)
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
    static const char* const names[] = {
        "a", "address", "applet", "area", "b", "base", "basefont", "big",
        "blockquote", "body", "br", "caption", "center", "cite", "code", "dd",
        "dfn", "dir", "div", "dl", "dt", "em", "font", "form", "h1", "h2",
        "h3", "h4", "h5", "h6", "head", "hr", "html", "i", "img", "input",
        "isindex", "kbd", "li", "link", "listing", "map", "menu", "meta", "ol",
        "option", "p", "param", "plaintext", "pre", "samp", "script", "select",
        "small", "strike", "strong", "style", "sub", "sup", "table", "td",
        "textarea", "th", "title", "tr", "tt", "u", "ul", "var", "xmp"
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t render_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_html20_form_request_t request;
    athena_layout_box_t table_box;
    athena_layout_box_t row_box;
    athena_layout_box_t cell_box;
    athena_layout_box_t other_box;
    athena_layout_box_t nested_box;
    athena_layout_box_t caption_box;
    char output[512];
    uint16_t index;
    uint16_t table;
    uint16_t row;
    uint16_t span;
    uint16_t nested;
    uint16_t form;
    uint32_t rgba_hash;
    if (argc < 2 || argc > 3) return 1;
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        HTML32_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_3_2) != 0u);
    }
    HTML32_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
        HTML32_CHECK(html32_find_after(&semantic, names[index], 0u) != ATHENA_INVALID_ID16);
    HTML32_CHECK(html32_find_after(&semantic, "nextid", 0u) == ATHENA_INVALID_ID16);
    HTML32_CHECK(html32_has_text(&semantic, "\xC2\xA0\xC2\xA9\xC2\xA1\n"));
    HTML32_CHECK(html32_has_text(&semantic, "Raw &lt;plaintext&gt;\n"));
    table = html32_find_after(&semantic, "table", 0u);
    nested = html32_find_after(&semantic, "table", (uint16_t)(table + 1u));
    HTML32_CHECK(table != ATHENA_INVALID_ID16 && nested != ATHENA_INVALID_ID16);
    row = html32_child(&semantic, table, "tr");
    HTML32_CHECK(row != ATHENA_INVALID_ID16);
    {
        const uint16_t caption = html32_child(&semantic, table, "caption");
        const uint16_t header = html32_child(&semantic, row, "th");
        HTML32_CHECK(caption != ATHENA_INVALID_ID16 && header != ATHENA_INVALID_ID16);
        HTML32_CHECK(html32_number(&semantic, header, "colspan") == 3u);
        HTML32_CHECK(html32_box(&frame.layout, table, &table_box));
        HTML32_CHECK(html32_box(&frame.layout, caption, &caption_box));
        HTML32_CHECK(html32_near(table_box.x, 64.0f) && html32_near(table_box.width, 512.0f));
        HTML32_CHECK(html32_near(table_box.height, 100.0f));
        HTML32_CHECK(html32_near(caption_box.y + caption_box.height,
            table_box.y + table_box.height));
        HTML32_CHECK(html32_near(caption_box.width, 508.0f));
        HTML32_CHECK(html32_box(&frame.layout, row, &row_box));
        HTML32_CHECK(html32_near(row_box.width, 508.0f) && html32_near(row_box.height, 18.0f));
        HTML32_CHECK(html32_box(&frame.layout, header, &cell_box));
        HTML32_CHECK(html32_near(cell_box.x, 68.0f) && html32_near(cell_box.width, 504.0f));
        {
            athena_dom_node_t header_node;
            uint8_t centered = 0u;
            HTML32_CHECK(athena_dom_node(&semantic, header, &header_node) != 0u);
            for (index = 0u; index < frame.layout.texts.count; ++index)
            {
                athena_layout_text_t text;
                HTML32_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
                if (text.node_index == header_node.first_child)
                {
                    centered = html32_near(text.x, 299.0f) ? 1u : 0u;
                    break;
                }
            }
            HTML32_CHECK(centered != 0u);
        }
    }
    row = html32_next(&semantic, row, "tr");
    span = html32_child(&semantic, row, "td");
    HTML32_CHECK(span != ATHENA_INVALID_ID16 && html32_number(&semantic, span, "rowspan") == 2u);
    HTML32_CHECK(html32_box(&frame.layout, span, &cell_box));
    HTML32_CHECK(html32_near(cell_box.height, 38.0f));
    {
        const uint16_t second = html32_next(&semantic, span, "td");
        HTML32_CHECK(second != ATHENA_INVALID_ID16);
        HTML32_CHECK(html32_box(&frame.layout, second, &other_box));
        HTML32_CHECK(html32_near(other_box.height, 18.0f));
        HTML32_CHECK(other_box.x > cell_box.x);
    }
    row = html32_next(&semantic, row, "tr");
    HTML32_CHECK(row != ATHENA_INVALID_ID16);
    {
        const uint16_t continuation = html32_child(&semantic, row, "td");
        athena_layout_box_t continuation_box;
        HTML32_CHECK(continuation != ATHENA_INVALID_ID16);
        HTML32_CHECK(html32_box(&frame.layout, continuation, &continuation_box));
        HTML32_CHECK(continuation_box.x > cell_box.x);
        HTML32_CHECK(html32_near(continuation_box.x, other_box.x));
    }
    {
        const uint16_t wide_row = html32_next(&semantic, row, "tr");
        const uint16_t wide = html32_child(&semantic, wide_row, "td");
        HTML32_CHECK(wide != ATHENA_INVALID_ID16 && html32_number(&semantic, wide, "colspan") == 3u);
        HTML32_CHECK(html32_box(&frame.layout, wide, &other_box));
        HTML32_CHECK(html32_near(other_box.width, 504.0f));
    }
    HTML32_CHECK(html32_box(&frame.layout, nested, &nested_box));
    HTML32_CHECK(html32_near(nested_box.width, 40.0f) && html32_near(nested_box.height, 20.0f));
    {
        const uint16_t nested_row = html32_child(&semantic, nested, "tr");
        const uint16_t nested_cell = html32_child(&semantic, nested_row, "td");
        athena_dom_node_t cell;
        uint8_t overflow = 0u;
        HTML32_CHECK(nested_cell != ATHENA_INVALID_ID16 &&
            athena_dom_node(&semantic, nested_cell, &cell) != 0u);
        for (index = 0u; index < frame.layout.texts.count; ++index)
        {
            athena_layout_text_t text;
            athena_package_section_view_t glyphs;
            uint16_t glyph_index;
            HTML32_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
            if (text.node_index != cell.first_child) continue;
            HTML32_CHECK(athena_layout_glyphs(&frame.layout, index, &glyphs) == ATHENA_STATUS_SUCCESS);
            for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
            {
                const athena_layout_glyph_t* glyph = (const athena_layout_glyph_t*)(
                    glyphs.data + (size_t)glyph_index * sizeof(athena_layout_glyph_t));
                HTML32_CHECK((glyph->flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) == 0u);
                if (glyph->x > nested_box.x + nested_box.width) overflow = 1u;
            }
        }
        HTML32_CHECK(overflow != 0u);
    }
    form = html32_find_after(&semantic, "form", 0u);
    HTML32_CHECK(form != ATHENA_INVALID_ID16);
    HTML32_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(html32_equal(request.target, "submit"));
    HTML32_CHECK(html32_equal(request.body, "field=value&choice=Option&area=Text"));
    HTML32_CHECK(request.field_count == 3u);
    HTML32_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    {
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        HTML32_CHECK(athena_render_init(&context, render_storage,
            (uint32_t)sizeof(render_storage), &config) == ATHENA_STATUS_SUCCESS);
    }
    HTML32_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    rgba_hash = athena_test_render_hash(&target);
    if (argc == 3) { HTML32_CHECK(html32_write(argv[2], pixels.data)); }
    HTML32_CHECK(rgba_hash == 0xCF963BE4u);
    HTML32_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML32_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("html3.2: 70 elements, table 512x100, span 38, nested 40x20, RGBA 0x%08X, draw calls %u: success\n",
        (unsigned int)rgba_hash, (unsigned int)stats.draw_call_count);
    return 0;
}
