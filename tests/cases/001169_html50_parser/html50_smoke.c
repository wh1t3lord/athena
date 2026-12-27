#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static uint16_t html50_find(const athena_semantic_image_t* image, const char* name, uint16_t start)
{
    uint16_t index;
    for (index = start; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (athena_dom_node(image, index, &node) &&
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
            athena_semantic_string(image, node.name_id, &text) && html50_equal(text, name)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html50_child(const athena_semantic_image_t* image, uint16_t parent,
    const char* name, uint16_t occurrence)
{
    athena_dom_node_t node;
    uint16_t child;
    if (!athena_dom_node(image, parent, &node)) return ATHENA_INVALID_ID16;
    for (child = node.first_child; child != ATHENA_INVALID_ID16; child = node.next_sibling)
    {
        athena_text_view_t text;
        if (!athena_dom_node(image, child, &node)) return ATHENA_INVALID_ID16;
        if (athena_semantic_string(image, node.name_id, &text) && html50_equal(text, name) &&
            occurrence-- == 0u) return child;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t html50_text(const athena_semantic_image_t* image, const char* expected)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (athena_dom_node(image, index, &node) &&
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT &&
            athena_semantic_string(image, node.text_id, &text) && html50_equal(text, expected)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html50_attribute(const athena_semantic_image_t* image, uint16_t node,
    const char* name, const char* expected)
{
    athena_dom_attribute_t attribute;
    athena_text_view_t value;
    return athena_dom_attribute_find(image, node, athena_text_view_from_z(name), &attribute) &&
        athena_semantic_string(image, attribute.value_id, &value) && html50_equal(value, expected);
}

static int html50_write(const char* path, const uint8_t* pixels)
{
    FILE* file = fopen(path, "wb");
    int result;
    if (file == 0) return 0;
    result = fwrite(pixels, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, file) == ATHENA_TEST_RENDER_PIXEL_BYTES;
    if (fclose(file) != 0) result = 0;
    return result;
}

static int html50_check(const athena_semantic_image_t* semantic, uint16_t profile)
{
    const uint16_t html = html50_find(semantic, "html", 0u);
    const uint16_t head = html50_child(semantic, html, "head", 0u);
    const uint16_t body = html50_child(semantic, html, "body", 0u);
    athena_dom_node_t node;
    HTML50_CHECK(html != ATHENA_INVALID_ID16 && head != ATHENA_INVALID_ID16 && body != ATHENA_INVALID_ID16);
    HTML50_CHECK(athena_dom_node(semantic, head, &node) && node.parent == html);
    HTML50_CHECK(athena_dom_node(semantic, body, &node) && node.parent == html);
    if (profile == 0u)
    {
        static const char* const names[] = {
            "a", "abbr", "address", "applet", "area", "article", "aside", "audio", "b", "base",
            "bdi", "bdo", "blockquote", "body", "br", "button", "canvas", "caption", "cite", "code",
            "col", "colgroup", "data", "datalist", "dd", "del", "dfn", "div", "dl", "dt", "em",
            "embed", "fieldset", "figcaption", "figure", "footer", "form", "head", "header", "hr",
            "html", "i", "iframe", "img", "input", "ins", "kbd", "keygen", "label", "legend", "li",
            "link", "main", "map", "mark", "meta", "meter", "nav", "noscript", "object", "ol",
            "optgroup", "option", "output", "p", "param", "pre", "progress", "q", "rb", "rp", "rt",
            "rtc", "ruby", "s", "samp", "script", "section", "select", "small", "source", "span",
            "strong", "style", "table", "tbody", "td", "template", "textarea", "tfoot", "th",
            "thead", "time", "title", "tr", "track", "u", "ul", "var", "video", "wbr"
        };
        uint16_t index;
        const uint16_t title = html50_child(semantic, head, "title", 0u);
        const uint16_t form = html50_find(semantic, "form", 0u);
        const uint16_t input = html50_find(semantic, "input", 0u);
        const uint16_t audio = html50_find(semantic, "audio", 0u);
        const uint16_t video = html50_find(semantic, "video", 0u);
        const uint16_t source = html50_child(semantic, video, "source", 0u);
        const uint16_t track = html50_child(semantic, video, "track", 0u);
        const uint16_t template_node = html50_find(semantic, "template", 0u);
        for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            HTML50_CHECK(html50_find(semantic, names[index], 0u) != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_attribute(semantic, html, "lang", "en"));
        HTML50_CHECK(title != ATHENA_INVALID_ID16 && html50_text(semantic, "HTML5 & < > '") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "if (1 < 2) { /* raw */ }") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "A&B") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_attribute(semantic, form, "action", "submit"));
        HTML50_CHECK(html50_attribute(semantic, input, "value", "value"));
        HTML50_CHECK(html50_attribute(semantic, audio, "controls", ""));
        HTML50_CHECK(html50_attribute(semantic, video, "controls", ""));
        HTML50_CHECK(html50_attribute(semantic, source, "type", "video/av1"));
        HTML50_CHECK(html50_attribute(semantic, track, "kind", "subtitles"));
        HTML50_CHECK(html50_child(semantic, template_node, "p", 0u) != ATHENA_INVALID_ID16);
    }
    else if (profile == 1u)
    {
        const uint16_t paragraph = html50_child(semantic, body, "p", 0u);
        HTML50_CHECK(paragraph != ATHENA_INVALID_ID16 && html50_text(semantic, "Hello \xCE\xA9 & A") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_child(semantic, paragraph, "b", 0u) == ATHENA_INVALID_ID16);
    }
    else if (profile == 2u)
    {
        const uint16_t paragraph = html50_find(semantic, "p", 0u);
        const uint16_t bold = html50_child(semantic, paragraph, "b", 0u);
        const uint16_t table = html50_find(semantic, "table", 0u);
        const uint16_t input = html50_find(semantic, "input", 0u);
        const uint16_t video = html50_find(semantic, "video", 0u);
        const uint16_t text = html50_text(semantic, "AC");
        HTML50_CHECK(bold != ATHENA_INVALID_ID16 && html50_child(semantic, bold, "i", 0u) != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_child(semantic, paragraph, "i", 0u) == ATHENA_INVALID_ID16);
        HTML50_CHECK(text != ATHENA_INVALID_ID16 && table != ATHENA_INVALID_ID16 && text < table);
        HTML50_CHECK(html50_child(semantic, table, "tbody", 0u) != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_attribute(semantic, input, "value", "first"));
        HTML50_CHECK(html50_attribute(semantic, input, "disabled", ""));
        HTML50_CHECK(html50_attribute(semantic, video, "controls", ""));
    }
    else
    {
        const uint16_t div = html50_find(semantic, "div", 0u);
        const uint16_t textarea = html50_child(semantic, div, "textarea", 0u);
        const uint16_t script = html50_child(semantic, div, "script", 0u);
        const uint16_t plaintext = html50_child(semantic, div, "plaintext", 0u);
        HTML50_CHECK(div != ATHENA_INVALID_ID16 && textarea != ATHENA_INVALID_ID16 &&
            script != ATHENA_INVALID_ID16 && plaintext != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "x") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "A&B\xEF\xBF\xBD") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "if (1 < 2) {}") != ATHENA_INVALID_ID16);
        HTML50_CHECK(html50_text(semantic, "A&lt;B</plaintext>\n") != ATHENA_INVALID_ID16);
        HTML50_CHECK(athena_dom_node(semantic, div, &node) &&
            (node.flags & ATHENA_DOM_NODE_SELF_CLOSING) == 0u);
    }
    return 0;
}

int main(int argc, char** argv)
{
    static const uint32_t expected[] = {
        0x5F474A15u, 0xE97FB9D5u, 0x4BF99BA5u, 0x9071C7E5u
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
        HTML50_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0) != 0u);
        HTML50_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(athena_config_validate(&config) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) == ATHENA_STATUS_SUCCESS);
    }
    HTML50_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    {
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        HTML50_CHECK(athena_render_init(&context, render_storage, (uint32_t)sizeof(render_storage), &config) == ATHENA_STATUS_SUCCESS);
    }
    for (profile = 0u; profile < 4u; ++profile)
    {
        athena_render_target_t target;
        athena_render_stats_t stats;
        HTML50_CHECK(athena_test_render_open(argv[profile + 1u], bytes, (uint32_t)sizeof(bytes),
            &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(package.read_calls == 2u && io.read_calls == 2u);
        HTML50_CHECK(package.header.html_profile == ATHENA_HTML_PROFILE_HTML_5_0);
        HTML50_CHECK((package.header.optional_features[ATHENA_FEATURE_HTML_5_0 / 16u] &
            (1u << (ATHENA_FEATURE_HTML_5_0 % 16u))) != 0u);
        HTML50_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(html50_check(&semantic, profile) == 0);
        HTML50_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
            ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        HTML50_CHECK(stats.draw_call_count != 0u);
        hashes[profile] = athena_test_render_hash(&target);
        if (argc == 9) { HTML50_CHECK(html50_write(argv[profile + 5u], pixels.data)); }
        if (expected[profile] != 0u) { HTML50_CHECK(hashes[profile] == expected[profile]); }
        HTML50_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    }
    HTML50_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("html5.0: 101 elements, implied/recovery/tree tokens, RGBA 0x%08X 0x%08X 0x%08X 0x%08X: success\n",
        (unsigned int)hashes[0], (unsigned int)hashes[1], (unsigned int)hashes[2], (unsigned int)hashes[3]);
    return 0;
}
