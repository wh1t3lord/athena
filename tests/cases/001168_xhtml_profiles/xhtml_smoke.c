#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define XHTML_CHECK(expression) \
    if (!(expression)) { \
        printf("xhtml check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int xhtml_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static uint16_t xhtml_find(const athena_semantic_image_t* image, const char* name, uint16_t start)
{
    uint16_t index;
    for (index = start; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (athena_dom_node(image, index, &node) &&
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
            athena_semantic_string(image, node.name_id, &text) && xhtml_equal(text, name)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t xhtml_child(const athena_semantic_image_t* image, uint16_t parent,
    const char* name, uint16_t occurrence)
{
    athena_dom_node_t node;
    uint16_t child;
    if (!athena_dom_node(image, parent, &node)) return ATHENA_INVALID_ID16;
    for (child = node.first_child; child != ATHENA_INVALID_ID16; child = node.next_sibling)
    {
        athena_text_view_t text;
        if (!athena_dom_node(image, child, &node)) return ATHENA_INVALID_ID16;
        if (athena_semantic_string(image, node.name_id, &text) && xhtml_equal(text, name) &&
            occurrence-- == 0u) return child;
    }
    return ATHENA_INVALID_ID16;
}

static int xhtml_contains(const athena_semantic_image_t* image, const char* expected)
{
    uint16_t index;
    const size_t size = strlen(expected);
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        uint16_t part;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, node.text_id, &text) || text.size < size) continue;
        for (part = 0u; part + size <= text.size; ++part)
            if (memcmp(text.data + part, expected, size) == 0) return 1;
    }
    return 0;
}

static int xhtml_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* box)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, box) && box->node_index == node) return 1;
    return 0;
}

static int xhtml_write(const char* path, const uint8_t* pixels)
{
    FILE* file = fopen(path, "wb");
    int result;
    if (file == 0) return 0;
    result = fwrite(pixels, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, file) == ATHENA_TEST_RENDER_PIXEL_BYTES;
    if (fclose(file) != 0) result = 0;
    return result;
}

static int xhtml_check_document(const athena_semantic_image_t* semantic,
    const athena_paint_frame_t* frame, uint16_t profile)
{
    athena_dom_node_t node;
    athena_dom_node_t found;
    athena_dom_attribute_t attribute;
    athena_layout_box_t box;
    athena_text_view_t language;
    const uint16_t html = xhtml_find(semantic, "html", 0u);
    XHTML_CHECK(html != ATHENA_INVALID_ID16);
    XHTML_CHECK(athena_dom_node(semantic, html, &node) && node.subtree_end <= semantic->nodes.count);
    XHTML_CHECK(athena_dom_attribute_find(semantic, html, athena_text_view_from_z("xmlns"), &attribute));
    {
        athena_text_view_t value;
        XHTML_CHECK(athena_semantic_string(semantic, attribute.value_id, &value) &&
            xhtml_equal(value, "http://www.w3.org/1999/xhtml"));
    }
    XHTML_CHECK(athena_dom_language(semantic, html, &language) == ATHENA_STATUS_SUCCESS &&
        xhtml_equal(language, "en"));
    if (profile == 0u)
    {
        static const char* const names[] = {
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
        uint16_t index;
        const uint16_t table = xhtml_find(semantic, "table", 0u);
        const uint16_t nested = xhtml_find(semantic, "table", (uint16_t)(table + 1u));
        const uint16_t normalized = xhtml_find(semantic, "div", 0u);
        const uint16_t form = xhtml_find(semantic, "form", 0u);
        athena_html20_form_request_t request;
        char output[512];
        XHTML_CHECK(table != ATHENA_INVALID_ID16 && nested != ATHENA_INVALID_ID16);
        for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            XHTML_CHECK(xhtml_find(semantic, names[index], 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, nested, "tbody", 0u) == ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, nested, "tr", 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, table, "tbody", 1u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_contains(semantic, "Anchor & ' \xCE\xA9 \xCE\xA9") &&
            xhtml_contains(semantic, "Explicit direct row"));
        XHTML_CHECK(xhtml_contains(semantic, "if (1 < 2)") && xhtml_contains(semantic, "p { color: #000000; }"));
        XHTML_CHECK(athena_dom_find_id(semantic, athena_text_view_from_z("normalized"), &found));
        XHTML_CHECK(found.document_id == node.document_id && normalized != ATHENA_INVALID_ID16);
        XHTML_CHECK(athena_dom_language(semantic, normalized, &language) == ATHENA_STATUS_SUCCESS &&
            xhtml_equal(language, "en"));
        XHTML_CHECK(xhtml_box(&frame->layout, table, &box) && box.width == 512.0f);
        XHTML_CHECK(form != ATHENA_INVALID_ID16);
        XHTML_CHECK(athena_html20_form_encode(semantic, form, ATHENA_HTML20_FORM_METHOD_POST,
            output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(xhtml_equal(request.body, "field=value&readonly=read&choice=Option&area=Text"));
        XHTML_CHECK(request.field_count == 4u);
        XHTML_CHECK(athena_html20_form_encode(semantic, form, ATHENA_HTML20_FORM_METHOD_GET,
            output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(xhtml_equal(request.target, "submit?field=value&readonly=read&choice=Option&area=Text"));
    }
    else if (profile == 1u)
    {
        static const char* const names[] = {
            "applet", "basefont", "center", "dir", "font", "iframe", "isindex",
            "listing", "menu", "plaintext", "s", "strike", "u", "xmp"
        };
        uint16_t index;
        const uint16_t plaintext = xhtml_find(semantic, "plaintext", 0u);
        XHTML_CHECK(plaintext != ATHENA_INVALID_ID16);
        for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            XHTML_CHECK(xhtml_find(semantic, names[index], 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_contains(semantic, "Raw <plaintext>") && xhtml_contains(semantic, "Raw <listing>"));
        XHTML_CHECK(athena_dom_node(semantic, plaintext, &node) &&
            athena_dom_node(semantic, xhtml_find(semantic, "body", 0u), &found) &&
            node.subtree_end < found.subtree_end);
    }
    else if (profile == 2u)
    {
        const uint16_t frameset = xhtml_find(semantic, "frameset", 0u);
        const uint16_t noframes = xhtml_find(semantic, "noframes", 0u);
        XHTML_CHECK(frameset != ATHENA_INVALID_ID16 && noframes != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_find(semantic, "frame", 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, noframes, "body", 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, html, "body", 0u) == ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_contains(semantic, "No frames"));
    }
    else
    {
        static const char* const names[] = {"ruby", "rbc", "rtc", "rb", "rt", "rp"};
        uint16_t index;
        const uint16_t ruby = xhtml_find(semantic, "ruby", 0u);
        const uint16_t complex = xhtml_find(semantic, "ruby", (uint16_t)(ruby + 1u));
        const uint16_t table = xhtml_find(semantic, "table", 0u);
        const uint16_t rt = xhtml_child(semantic, xhtml_child(semantic, complex, "rtc", 0u), "rt", 0u);
        const uint16_t form = xhtml_find(semantic, "form", 0u);
        athena_html20_form_request_t request;
        char output[128];
        for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            XHTML_CHECK(xhtml_find(semantic, names[index], 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(ruby != ATHENA_INVALID_ID16 && complex != ATHENA_INVALID_ID16 && rt != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, ruby, "rb", 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, ruby, "rp", 1u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, complex, "rtc", 1u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(athena_dom_attribute_find(semantic, rt, athena_text_view_from_z("rbspan"), &attribute));
        XHTML_CHECK(xhtml_find(semantic, "frame", 0u) == ATHENA_INVALID_ID16 &&
            xhtml_find(semantic, "frameset", 0u) == ATHENA_INVALID_ID16 &&
            xhtml_find(semantic, "font", 0u) == ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, table, "tbody", 0u) == ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_child(semantic, table, "tr", 0u) != ATHENA_INVALID_ID16);
        XHTML_CHECK(xhtml_box(&frame->layout, table, &box) && box.width == 512.0f);
        XHTML_CHECK(form != ATHENA_INVALID_ID16);
        XHTML_CHECK(athena_html20_form_encode(semantic, form, ATHENA_HTML20_FORM_METHOD_POST,
            output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(xhtml_equal(request.body, "field=value") && request.field_count == 1u);
    }
    return 0;
}

int main(int argc, char** argv)
{
    static const uint32_t expected_rgba[] = {
        0x0A404765u, 0x1B157F65u, 0x17C860E5u, 0x31691CB5u
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t render_storage[64];
    athena_test_render_io_t io;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_render_context_t context;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    uint32_t hashes[4] = {0u, 0u, 0u, 0u};
    uint16_t profile;
    if (argc != 5 && argc != 9) return 1;
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        athena_config_t config = athena_config_create();
        XHTML_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_XHTML) != 0u);
        XHTML_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_XHTML, 0u) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(athena_config_validate(&config) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(config.enabled_features[ATHENA_FEATURE_XHTML / 16u] == 0u ||
            (config.enabled_features[ATHENA_FEATURE_XHTML / 16u] & (1u << (ATHENA_FEATURE_XHTML % 16u))) == 0u);
        XHTML_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_XHTML, 1u) == ATHENA_STATUS_SUCCESS);
    }
    XHTML_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    {
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        XHTML_CHECK(athena_render_init(&context, render_storage, (uint32_t)sizeof(render_storage), &config) == ATHENA_STATUS_SUCCESS);
    }
    for (profile = 0u; profile < 4u; ++profile)
    {
        athena_render_target_t target;
        athena_render_stats_t stats;
        XHTML_CHECK(athena_test_render_open(argv[profile + 1u], bytes, (uint32_t)sizeof(bytes),
            &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(package.read_calls == 2u && io.read_calls == 2u);
        XHTML_CHECK(package.header.html_profile == (profile == 3u ? ATHENA_HTML_PROFILE_XHTML_1_1 :
            ATHENA_HTML_PROFILE_XHTML_1_0));
        XHTML_CHECK((package.header.optional_features[ATHENA_FEATURE_XHTML / 16u] &
            (1u << (ATHENA_FEATURE_XHTML % 16u))) != 0u);
        XHTML_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(xhtml_check_document(&semantic, &frame, profile) == 0);
        XHTML_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
            ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        XHTML_CHECK(stats.draw_call_count != 0u);
        hashes[profile] = athena_test_render_hash(&target);
        if (argc == 9) { XHTML_CHECK(xhtml_write(argv[profile + 5u], pixels.data)); }
        if (expected_rgba[profile] != 0u) { XHTML_CHECK(hashes[profile] == expected_rgba[profile]); }
        XHTML_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    }
    XHTML_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("xhtml: four profiles, strict XML, Ruby, FORM, RGBA 0x%08X 0x%08X 0x%08X 0x%08X: success\n",
        (unsigned int)hashes[0], (unsigned int)hashes[1], (unsigned int)hashes[2], (unsigned int)hashes[3]);
    return 0;
}
