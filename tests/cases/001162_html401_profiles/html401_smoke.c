#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML401_CHECK(expression) \
    if (!(expression)) { \
        printf("html4.01 check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html401_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static int html401_contains(const athena_semantic_image_t* image, const char* expected)
{
    uint16_t index;
    uint16_t part;
    const size_t size = strlen(expected);
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, node.text_id, &text) || text.size < size)
            continue;
        for (part = 0u; part + size <= text.size; ++part)
            if (memcmp(text.data + part, expected, size) == 0) return 1;
    }
    return 0;
}

static uint16_t html401_find_after(const athena_semantic_image_t* image,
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
        if (athena_semantic_string(image, node.name_id, &text) && html401_equal(text, name))
            return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html401_child(const athena_semantic_image_t* image,
    uint16_t parent, const char* name, uint16_t occurrence)
{
    athena_dom_node_t node;
    uint16_t child;
    if (!athena_dom_node(image, parent, &node)) return ATHENA_INVALID_ID16;
    for (child = node.first_child; child != ATHENA_INVALID_ID16; child = node.next_sibling)
    {
        athena_text_view_t text;
        if (!athena_dom_node(image, child, &node)) return ATHENA_INVALID_ID16;
        if (athena_semantic_string(image, node.name_id, &text) && html401_equal(text, name) &&
            occurrence-- == 0u) return child;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html401_parent(const athena_semantic_image_t* image, uint16_t child)
{
    athena_dom_node_t node;
    return athena_dom_node(image, child, &node) ? node.parent : ATHENA_INVALID_ID16;
}

static int html401_box(const athena_layout_image_t* layout, uint16_t node_index,
    athena_layout_box_t* box)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, box) && box->node_index == node_index) return 1;
    return 0;
}

static int html401_near(float left, float right)
{
    const float delta = left > right ? left - right : right - left;
    return delta < 0.02f;
}

static int html401_write(const char* path, const uint8_t* pixels)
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
    static const char* const strict_names[] = {
        "a", "abbr", "acronym", "address", "area", "b", "base", "bdo", "big",
        "blockquote", "body", "br", "button", "caption", "cite", "code", "col",
        "colgroup", "dd", "del", "dfn", "div", "dl", "dt", "em", "fieldset",
        "form", "h1", "h2", "h3", "h4", "h5", "h6", "head", "hr", "html", "i",
        "img", "input", "ins", "kbd", "label", "legend", "li", "link", "map",
        "meta", "noscript", "object", "ol", "optgroup", "option", "p", "param",
        "pre", "q", "samp", "script", "select", "small", "span", "strong", "style",
        "sub", "sup", "table", "tbody", "td", "textarea", "tfoot", "th", "thead",
        "title", "tr", "tt", "ul", "var"
    };
    static const char* const transitional_names[] = {
        "applet", "basefont", "center", "dir", "font", "iframe", "isindex", "listing",
        "menu", "plaintext", "s", "strike", "u", "xmp"
    };
    static const char* const frameset_names[] = {"frame", "frameset", "noframes"};
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t render_storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_html20_form_request_t request;
    char output[512];
    uint32_t rgba_hash = 0u;
    uint16_t index;
    uint16_t profile;
    if (argc != 4 && argc != 5 && argc != 7) return 1;
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        HTML401_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_4_01) != 0u);
    }
    HTML401_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML401_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML401_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    for (index = 0u; index < sizeof(strict_names) / sizeof(strict_names[0]); ++index)
        HTML401_CHECK(html401_find_after(&semantic, strict_names[index], 0u) != ATHENA_INVALID_ID16);
    {
        const uint16_t table = html401_find_after(&semantic, "table", 0u);
        const uint16_t nested = html401_find_after(&semantic, "table", (uint16_t)(table + 1u));
        const uint16_t caption = html401_child(&semantic, table, "caption", 0u);
        const uint16_t head = html401_child(&semantic, table, "thead", 0u);
        const uint16_t foot = html401_child(&semantic, table, "tfoot", 0u);
        const uint16_t first_body = html401_child(&semantic, table, "tbody", 0u);
        const uint16_t second_body = html401_child(&semantic, table, "tbody", 1u);
        const uint16_t implied = html401_child(&semantic, nested, "tbody", 0u);
        athena_layout_box_t table_box;
        athena_layout_box_t caption_box;
        athena_layout_box_t head_box;
        athena_layout_box_t foot_box;
        athena_layout_box_t first_body_box;
        athena_layout_box_t second_body_box;
        athena_dom_node_t implied_node;
        HTML401_CHECK(table != ATHENA_INVALID_ID16 && nested != ATHENA_INVALID_ID16);
        HTML401_CHECK(caption != ATHENA_INVALID_ID16 && head != ATHENA_INVALID_ID16 &&
            foot != ATHENA_INVALID_ID16 && first_body != ATHENA_INVALID_ID16 &&
            second_body != ATHENA_INVALID_ID16 && implied != ATHENA_INVALID_ID16);
        HTML401_CHECK(athena_dom_node(&semantic, implied, &implied_node) != 0u &&
            implied_node.subtree_end > implied && implied_node.subtree_end <= nested + 5u);
        HTML401_CHECK(html401_child(&semantic, table, "tr", 0u) == ATHENA_INVALID_ID16);
        HTML401_CHECK(html401_box(&frame.layout, table, &table_box));
        HTML401_CHECK(html401_box(&frame.layout, caption, &caption_box));
        HTML401_CHECK(html401_box(&frame.layout, head, &head_box));
        HTML401_CHECK(html401_box(&frame.layout, foot, &foot_box));
        HTML401_CHECK(html401_box(&frame.layout, first_body, &first_body_box));
        HTML401_CHECK(html401_box(&frame.layout, second_body, &second_body_box));
        HTML401_CHECK(html401_near(table_box.x, 0.0f) && html401_near(table_box.width, 512.0f));
        HTML401_CHECK(html401_near(table_box.height, 132.0f));
        HTML401_CHECK(html401_near(caption_box.y, table_box.y + 2.0f));
        HTML401_CHECK(html401_near(caption_box.width, 508.0f));
        {
            const uint16_t first_row = html401_child(&semantic, first_body, "tr", 0u);
            const uint16_t next_row = html401_child(&semantic, first_body, "tr", 1u);
            const uint16_t span = html401_child(&semantic, first_row, "td", 0u);
            const uint16_t other = html401_child(&semantic, first_row, "td", 1u);
            const uint16_t after = html401_child(&semantic, next_row, "td", 0u);
            athena_layout_box_t span_box;
            athena_layout_box_t other_box;
            athena_layout_box_t after_box;
            athena_dom_attribute_t attribute;
            athena_text_view_t value;
            HTML401_CHECK(athena_dom_attribute_find(&semantic, span,
                athena_text_view_from_z("rowspan"), &attribute) != 0u &&
                athena_semantic_string(&semantic, attribute.value_id, &value) != 0u &&
                html401_equal(value, "2"));
            HTML401_CHECK(html401_box(&frame.layout, span, &span_box));
            HTML401_CHECK(html401_box(&frame.layout, other, &other_box));
            HTML401_CHECK(html401_box(&frame.layout, after, &after_box));
            HTML401_CHECK(after_box.x > span_box.x && html401_near(after_box.x, other_box.x));
            HTML401_CHECK(html401_near(span_box.height, 42.0f));
        }
        HTML401_CHECK(head_box.y < first_body_box.y && first_body_box.y < second_body_box.y &&
            second_body_box.y < foot_box.y);
        HTML401_CHECK(foot_box.y + foot_box.height <= table_box.y + table_box.height);
        HTML401_CHECK(html401_contains(&semantic, "Implicit body"));
        {
            const uint16_t form = html401_find_after(&semantic, "form", 0u);
            HTML401_CHECK(form != ATHENA_INVALID_ID16);
            HTML401_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_POST,
                output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
            HTML401_CHECK(html401_equal(request.target, "submit"));
            HTML401_CHECK(html401_equal(request.body,
                "field=value&readonly=read&choice=Option&area=Text"));
            HTML401_CHECK(request.field_count == 4u);
            HTML401_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_GET,
                output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
            HTML401_CHECK(html401_equal(request.target,
                "submit?field=value&readonly=read&choice=Option&area=Text"));
            HTML401_CHECK(request.body.size == 0u && request.field_count == 4u);
        }
        HTML401_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
        {
            athena_render_config_t config = athena_render_config_create();
            config.clear_color = 0xFFFFFFFFu;
            HTML401_CHECK(athena_render_init(&context, render_storage,
                (uint32_t)sizeof(render_storage), &config) == ATHENA_STATUS_SUCCESS);
        }
        {
            athena_render_target_t target;
            athena_render_stats_t stats;
            HTML401_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
                ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
            HTML401_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
            HTML401_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
            rgba_hash = athena_test_render_hash(&target);
            if (argc >= 5) { HTML401_CHECK(html401_write(argv[4], pixels.data)); }
            HTML401_CHECK(rgba_hash == 0xF6702265u);
            HTML401_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
        }
    }
    {
        const uint16_t body = html401_find_after(&semantic, "body", 0u);
        athena_dom_attribute_t attribute;
        HTML401_CHECK(body != ATHENA_INVALID_ID16 && html401_parent(&semantic, body) ==
            html401_find_after(&semantic, "html", 0u));
        HTML401_CHECK(athena_dom_attribute_find(&semantic, body,
            athena_text_view_from_z("onload"), &attribute) != 0u);
        HTML401_CHECK(athena_dom_attribute_find(&semantic, body,
            athena_text_view_from_z("onunload"), &attribute) != 0u);
    }
    for (profile = 0u; profile < 2u; ++profile)
    {
        const char* const* names = profile == 0u ? transitional_names : frameset_names;
        const uint16_t count = profile == 0u ?
            (uint16_t)(sizeof(transitional_names) / sizeof(transitional_names[0])) :
            (uint16_t)(sizeof(frameset_names) / sizeof(frameset_names[0]));
        athena_render_target_t target;
        athena_render_stats_t stats;
        HTML401_CHECK(athena_test_render_open(argv[profile + 2u], bytes, (uint32_t)sizeof(bytes),
            &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
        HTML401_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
        HTML401_CHECK(package.read_calls == 2u && io.read_calls == 2u);
        for (index = 0u; index < count; ++index)
            HTML401_CHECK(html401_find_after(&semantic, names[index], 0u) != ATHENA_INVALID_ID16);
        HTML401_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
            ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
        HTML401_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        HTML401_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        HTML401_CHECK(stats.draw_call_count != 0u);
        HTML401_CHECK(athena_test_render_hash(&target) ==
            (profile == 0u ? 0x32DB6F45u : 0x17C860E5u));
        if (argc == 7) { HTML401_CHECK(html401_write(argv[profile + 5u], pixels.data)); }
        HTML401_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
        if (profile == 0u)
        {
            HTML401_CHECK(html401_contains(&semantic, "Raw &lt;plaintext&gt;"));
            HTML401_CHECK(html401_contains(&semantic, "Raw &lt;listing&gt;"));
        }
        else
        {
            const uint16_t noframes = html401_find_after(&semantic, "noframes", 0u);
            const uint16_t body = html401_find_after(&semantic, "body", 0u);
            HTML401_CHECK(noframes != ATHENA_INVALID_ID16 && body != ATHENA_INVALID_ID16 &&
                html401_parent(&semantic, body) == noframes);
            HTML401_CHECK(html401_contains(&semantic, "No frames"));
        }
    }
    HTML401_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("html4.01: 77 Strict elements, 14 Transitional additions, Frameset fallback, RGBA 0x%08X: success\n",
        (unsigned int)rgba_hash);
    return 0;
}
