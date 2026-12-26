#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML10_CHECK(expression) \
    if (!(expression)) { \
        printf("html1.0 check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)
#define HTML10_HELPER_CHECK(expression) \
    if (!(expression)) { \
        printf("html1.0 helper check failed at line %d\n", __LINE__); \
        return 0u; \
    } \
    else ((void)0)

static int html10_text_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static uint8_t html10_find_element(const athena_semantic_image_t* image,
    const char* name, uint16_t* result)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
            continue;
        if (athena_semantic_string(image, node.name_id, &text) &&
            html10_text_equal(text, name))
        {
            *result = index;
            return 1u;
        }
    }
    return 0u;
}

static uint8_t html10_text_node(const athena_semantic_image_t* image,
    uint16_t element, athena_text_view_t* text)
{
    athena_dom_node_t node;
    for (;;)
    {
        if (!athena_dom_node(image, element, &node)) return 0u;
        if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
            return athena_semantic_string(image, node.text_id, text);
        if (node.first_child == ATHENA_INVALID_ID16) return 0u;
        element = node.first_child;
    }
}

static uint8_t html10_find_text(const athena_semantic_image_t* image,
    const char* prefix, uint16_t* result)
{
    uint16_t index;
    const size_t size = strlen(prefix);
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, node.text_id, &text)) continue;
        if (text.size >= size && memcmp(text.data, prefix, size) == 0)
        {
            *result = index;
            return 1u;
        }
    }
    return 0u;
}

static uint8_t html10_expect_empty(const athena_semantic_image_t* image, const char* name)
{
    uint16_t index = 0u;
    athena_dom_node_t node;
    HTML10_HELPER_CHECK(html10_find_element(image, name, &index));
    HTML10_HELPER_CHECK(athena_dom_node(image, index, &node));
    HTML10_HELPER_CHECK((node.flags & ATHENA_DOM_NODE_SELF_CLOSING) != 0u);
    HTML10_HELPER_CHECK(node.first_child == ATHENA_INVALID_ID16);
    return 1u;
}

static uint8_t html10_expect_attribute(const athena_semantic_image_t* image,
    const char* element, const char* name, const char* value)
{
    uint16_t index = 0u;
    athena_dom_attribute_t attribute;
    athena_text_view_t text;
    HTML10_HELPER_CHECK(html10_find_element(image, element, &index));
    HTML10_HELPER_CHECK(athena_dom_attribute_find(image, index,
        athena_text_view_make(name, (uint32_t)strlen(name)), &attribute));
    HTML10_HELPER_CHECK(athena_semantic_string(image, attribute.value_id, &text));
    HTML10_HELPER_CHECK(html10_text_equal(text, value));
    return 1u;
}

static uint8_t html10_expect_entities(const athena_semantic_image_t* image)
{
    static const uint16_t expected[] = {
        198u, 193u, 194u, 192u, 197u, 195u, 196u, 199u, 208u, 201u,
        202u, 200u, 203u, 205u, 206u, 204u, 207u, 209u, 211u, 212u,
        210u, 216u, 213u, 214u, 222u, 218u, 219u, 217u, 220u, 221u,
        225u, 226u, 230u, 224u, 38u, 229u, 227u, 228u, 231u, 233u,
        234u, 232u, 240u, 235u, 62u, 237u, 238u, 236u, 239u, 60u,
        241u, 243u, 244u, 242u, 248u, 245u, 246u, 223u, 254u, 250u,
        251u, 249u, 252u, 253u, 255u
    };
    char utf8[256];
    size_t size = 0u;
    uint16_t index = 0u;
    athena_text_view_t text;
    HTML10_HELPER_CHECK(html10_find_element(image, "h2", &index));
    HTML10_HELPER_CHECK(html10_text_node(image, index, &text));
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        if (expected[index] <= 0x7Fu)
        {
            utf8[size++] = (char)expected[index];
        }
        else
        {
            utf8[size++] = (char)(0xC0u | (expected[index] >> 6u));
            utf8[size++] = (char)(0x80u | (expected[index] & 0x3Fu));
        }
    }
    HTML10_HELPER_CHECK(text.size == size && memcmp(text.data, utf8, size) == 0);
    return 1u;
}

static uint8_t html10_expect_preformatted(const athena_semantic_image_t* image,
    const athena_paint_frame_t* frame)
{
    uint16_t node_index = 0u;
    uint16_t text_index;
    uint8_t found = 0u;
    HTML10_HELPER_CHECK(html10_find_text(image, "pre  spaces", &node_index));
    for (text_index = 0u; text_index < frame->layout.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        const athena_layout_glyph_t* data;
        if (!athena_layout_text(&frame->layout, text_index, &text)) continue;
        if (text.node_index != node_index) continue;
        HTML10_HELPER_CHECK(athena_layout_glyphs(&frame->layout, text_index, &glyphs) ==
            ATHENA_STATUS_SUCCESS);
        HTML10_HELPER_CHECK(glyphs.count >= 5u && glyphs.stride == sizeof(athena_layout_glyph_t));
        data = (const athena_layout_glyph_t*)glyphs.data;
        HTML10_HELPER_CHECK(data[3].codepoint == 0x20u && data[4].codepoint == 0x20u);
        found = 1u;
        break;
    }
    HTML10_HELPER_CHECK(found != 0u);
    return 1u;
}

static uint8_t html10_expect_tree(const athena_semantic_image_t* image)
{
    uint16_t root = 0u;
    uint16_t index;
    HTML10_HELPER_CHECK(athena_dom_document_root(image, 0u, &root));
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_package_section_view_t subtree;
        uint16_t kind;
        HTML10_HELPER_CHECK(athena_dom_node(image, index, &node));
        kind = (uint16_t)(node.flags & ATHENA_DOM_NODE_KIND_MASK);
        HTML10_HELPER_CHECK(kind >= ATHENA_DOM_NODE_DOCUMENT &&
            kind <= ATHENA_DOM_NODE_TEXT);
        HTML10_HELPER_CHECK(node.subtree_end > index && node.subtree_end <= image->nodes.count);
        HTML10_HELPER_CHECK(athena_dom_subtree(image, index, &subtree) == ATHENA_STATUS_SUCCESS);
        HTML10_HELPER_CHECK(subtree.count == node.subtree_end - index);
        HTML10_HELPER_CHECK((uint32_t)node.first_attribute + node.attribute_count <=
            image->attributes.count);
        if (kind == ATHENA_DOM_NODE_DOCUMENT)
        {
            HTML10_HELPER_CHECK(index == root && node.parent == ATHENA_INVALID_ID16 &&
                node.subtree_end == image->nodes.count);
        }
        else
        {
            athena_dom_node_t parent;
            HTML10_HELPER_CHECK(node.parent < index && athena_dom_node(image, node.parent, &parent));
            HTML10_HELPER_CHECK(node.subtree_end <= parent.subtree_end);
        }
        if (kind == ATHENA_DOM_NODE_TEXT)
        {
            HTML10_HELPER_CHECK(node.text_id != ATHENA_INVALID_ID16 &&
                node.first_child == ATHENA_INVALID_ID16 && node.attribute_count == 0u);
        }
        else if (kind == ATHENA_DOM_NODE_ELEMENT)
        {
            HTML10_HELPER_CHECK(node.name_id != ATHENA_INVALID_ID16 &&
                node.text_id == ATHENA_INVALID_ID16);
        }
        if (node.first_child != ATHENA_INVALID_ID16)
        {
            uint16_t child = node.first_child;
            uint16_t previous = ATHENA_INVALID_ID16;
            uint16_t count = 0u;
            while (child != ATHENA_INVALID_ID16)
            {
                athena_dom_node_t item;
                HTML10_HELPER_CHECK(++count <= image->nodes.count);
                HTML10_HELPER_CHECK(athena_dom_node(image, child, &item));
                HTML10_HELPER_CHECK(item.parent == index && item.previous_sibling == previous);
                previous = child;
                child = item.next_sibling;
            }
        }
    }
    return 1u;
}

static uint8_t html10_inline_name(const char* name)
{
    static const char* const names[] = {
        "a", "img", "em", "tt", "strong", "b", "i", "u", "code", "samp",
        "kbd", "key", "var", "dfn", "cite"
    };
    uint16_t index;
    for (index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
        if (strcmp(name, names[index]) == 0) return 1u;
    return 0u;
}

static uint8_t html10_hidden_name(const char* name)
{
    return strcmp(name, "head") == 0 || strcmp(name, "title") == 0 ||
        strcmp(name, "isindex") == 0 || strcmp(name, "nextid") == 0 ||
        strcmp(name, "link") == 0 || strcmp(name, "base") == 0;
}

static uint8_t html10_expect_display(const athena_semantic_image_t* image,
    const athena_paint_frame_t* frame, const char* name)
{
    uint16_t element = 0u;
    uint16_t index;
    uint8_t found = 0u;
    const uint16_t expected = (uint16_t)(html10_hidden_name(name) ? 0u :
        (html10_inline_name(name) ? (uint16_t)ATHENA_LAYOUT_DISPLAY_INLINE :
            (uint16_t)ATHENA_LAYOUT_DISPLAY_BLOCK));
    HTML10_HELPER_CHECK(html10_find_element(image, name, &element));
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        HTML10_HELPER_CHECK(athena_layout_box(&frame->layout, index, &box));
        if (box.node_index != element) continue;
        ++found;
        HTML10_HELPER_CHECK(expected != 0u &&
            (box.flags & ATHENA_LAYOUT_DISPLAY_MASK) == expected);
        HTML10_HELPER_CHECK(box.font_size == 16u);
        if (strcmp(name, "p") == 0)
        {
            athena_dom_node_t element_node;
            athena_dom_node_t parent;
            athena_text_view_t parent_name;
            float margin = 16.0f;
            HTML10_HELPER_CHECK(athena_dom_node(image, element, &element_node));
            HTML10_HELPER_CHECK(athena_dom_node(image, element_node.parent, &parent));
            HTML10_HELPER_CHECK(athena_semantic_string(image, parent.name_id, &parent_name));
            if (html10_text_equal(parent_name, "pre")) margin = 0.0f;
            HTML10_HELPER_CHECK(box.margin[0] == margin && box.margin[2] == margin);
        }
    }
    HTML10_HELPER_CHECK(expected == 0u ? found == 0u : found != 0u);
    return 1u;
}

static uint8_t html10_expect_double_space(const athena_semantic_image_t* image,
    const athena_paint_frame_t* frame, const char* prefix)
{
    uint16_t node_index = 0u;
    uint16_t text_index;
    uint8_t found = 0u;
    uint8_t previous_space = 0u;
    HTML10_HELPER_CHECK(html10_find_text(image, prefix, &node_index));
    for (text_index = 0u; text_index < frame->layout.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        const athena_layout_glyph_t* data;
        uint16_t index;
        if (!athena_layout_text(&frame->layout, text_index, &text) ||
            text.node_index != node_index) continue;
        HTML10_HELPER_CHECK(athena_layout_glyphs(&frame->layout, text_index, &glyphs) ==
            ATHENA_STATUS_SUCCESS);
        data = (const athena_layout_glyph_t*)glyphs.data;
        if ((glyphs.count != 0u) && previous_space && data[0].codepoint == 0x20u)
            found = 1u;
        for (index = 1u; index < glyphs.count; ++index)
            if (data[index - 1u].codepoint == 0x20u && data[index].codepoint == 0x20u)
                found = 1u;
        if (glyphs.count != 0u) previous_space = data[glyphs.count - 1u].codepoint == 0x20u;
    }
    HTML10_HELPER_CHECK(found != 0u);
    return 1u;
}

static uint8_t html10_expect_pre_tab(const athena_semantic_image_t* image,
    const athena_paint_frame_t* frame)
{
    uint16_t node_index = 0u;
    uint16_t text_index;
    HTML10_HELPER_CHECK(html10_find_text(image, "tab\tX", &node_index));
    for (text_index = 0u; text_index < frame->layout.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        const athena_layout_glyph_t* data;
        uint16_t index;
        if (!athena_layout_text(&frame->layout, text_index, &text) ||
            text.node_index != node_index) continue;
        HTML10_HELPER_CHECK(athena_layout_glyphs(&frame->layout, text_index, &glyphs) ==
            ATHENA_STATUS_SUCCESS);
        HTML10_HELPER_CHECK(glyphs.count == 9u);
        data = (const athena_layout_glyph_t*)glyphs.data;
        HTML10_HELPER_CHECK(data[0].codepoint == (uint32_t)'t' &&
            data[1].codepoint == (uint32_t)'a' && data[2].codepoint == (uint32_t)'b' &&
            data[8].codepoint == (uint32_t)'X');
        for (index = 3u; index < 8u; ++index)
            HTML10_HELPER_CHECK(data[index].codepoint == 0x20u &&
                (data[index].flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u);
        return 1u;
    }
    return 0u;
}

static uint8_t html10_expect_plaintext_layout(const athena_semantic_image_t* image,
    const athena_paint_frame_t* frame)
{
    uint16_t node_index = 0u;
    uint16_t text_index;
    uint8_t runs = 0u;
    uint8_t raw = 0u;
    uint8_t lines = 0u;
    float first_y = 0.0f;
    HTML10_HELPER_CHECK(html10_find_text(image, "plain <b>raw</b>", &node_index));
    for (text_index = 0u; text_index < frame->layout.texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        const athena_layout_glyph_t* data;
        uint16_t index;
        if (!athena_layout_text(&frame->layout, text_index, &text) ||
            text.node_index != node_index) continue;
        if (runs++ == 0u) first_y = text.y;
        else if (text.y > first_y) lines = 1u;
        HTML10_HELPER_CHECK(athena_layout_glyphs(&frame->layout, text_index, &glyphs) ==
            ATHENA_STATUS_SUCCESS);
        data = (const athena_layout_glyph_t*)glyphs.data;
        for (index = 0u; index < glyphs.count; ++index)
            if (data[index].codepoint == (uint32_t)'<') raw = 1u;
    }
    HTML10_HELPER_CHECK(runs >= 2u && raw != 0u && lines != 0u);
    return 1u;
}

static uint8_t html10_expect_image(const athena_package_t* package,
    const athena_semantic_image_t* image, const athena_paint_frame_t* frame,
    const athena_render_target_t* target)
{
    uint16_t element = 0u;
    uint16_t index;
    HTML10_HELPER_CHECK(html10_find_element(image, "img", &element));
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        HTML10_HELPER_CHECK(athena_layout_box(&frame->layout, index, &box));
        if (box.node_index == element)
        {
            HTML10_HELPER_CHECK(box.width == 1.0f && box.height == 1.0f);
        }
    }
    for (index = 0u; index < frame->commands.count; ++index)
    {
        athena_paint_command_t command;
        athena_resource_record_t resource;
        athena_resource_data_view_t data;
        uint32_t expected;
        HTML10_HELPER_CHECK(athena_paint_command(frame, index, &command));
        if (command.kind != ATHENA_PAINT_IMAGE) continue;
        HTML10_HELPER_CHECK(command.width == 1.0f && command.height == 1.0f);
        HTML10_HELPER_CHECK(athena_resource_find(package, command.source_index, &resource));
        HTML10_HELPER_CHECK(athena_resource_data(package, &resource, &data) ==
            ATHENA_STATUS_SUCCESS);
        HTML10_HELPER_CHECK(data.size == 4u && data.data[0] == 0x41u &&
            data.data[1] == 0x42u && data.data[2] == 0x43u && data.data[3] == 0x44u);
        expected = athena_test_render_image_color(athena_test_render_pack(data.data),
            command.color, 0xFFFFFFFFu);
        HTML10_HELPER_CHECK(athena_test_render_pixel(target, (uint16_t)command.x,
            (uint16_t)command.y, expected));
        HTML10_HELPER_CHECK(athena_resource_find(package, 0u, &resource));
        {
            athena_package_section_view_t dependencies;
            const athena_resource_dependency_t* dependency;
            HTML10_HELPER_CHECK(resource.dependency_count == 1u);
            HTML10_HELPER_CHECK(athena_resource_dependencies(package, &resource,
                &dependencies) == ATHENA_STATUS_SUCCESS && dependencies.count == 1u);
            dependency = (const athena_resource_dependency_t*)dependencies.data;
            HTML10_HELPER_CHECK(dependency->target_resource_index == command.source_index &&
                dependency->relation == (ATHENA_RESOURCE_DEPENDENCY_USES |
                    ATHENA_RESOURCE_DEPENDENCY_PREFETCH));
        }
        return 1u;
    }
    return 0u;
}

int main(int argc, char** argv)
{
    static const char* const names[] = {
        "a", "address", "b", "base", "blockquote", "body", "cite", "code",
        "dd", "dfn", "dir", "dl", "dt", "em", "h1", "h2", "h3", "h4",
        "h5", "h6", "head", "html", "i", "img", "isindex", "kbd", "key",
        "li", "link", "listing", "menu", "nextid", "ol", "p", "plaintext",
        "pre", "samp", "strong", "title", "tt", "u", "ul", "var", "xmp"
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_status_t open_status;
    uint16_t index;
    uint16_t element_count = (uint16_t)(sizeof(names) / sizeof(names[0]));
    if ((argc != 2) && (argc != 3)) return 1;
    open_status = athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io);
    if (open_status != ATHENA_STATUS_SUCCESS)
    {
        const athena_status_t semantic_status = athena_semantic_open(&package, &semantic);
        const athena_status_t layout_status = athena_layout_open(&package, 0, &frame.layout);
        const athena_status_t paint_status = athena_paint_open(&package, 0, &frame);
        printf("html1.0 package open: %s; semantic: %s; layout: %s; paint: %s\n",
            athena_status_string(open_status), athena_status_string(semantic_status),
            athena_status_string(layout_status), athena_status_string(paint_status));
    }
    HTML10_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML10_CHECK(package.header.html_profile == ATHENA_HTML_PROFILE_HTML_1_0);
    HTML10_CHECK((package.header.optional_features[
        ATHENA_FEATURE_HTML_1_0 / ATHENA_FEATURE_BITS_PER_WORD] &
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_1_0 %
            ATHENA_FEATURE_BITS_PER_WORD))) != 0u);
    HTML10_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(element_count == 44u);
    HTML10_CHECK(html10_expect_tree(&semantic));
    for (index = 0u; index < element_count; ++index)
    {
        uint16_t node_index = 0u;
        HTML10_CHECK(html10_find_element(&semantic, names[index], &node_index));
        HTML10_CHECK(html10_expect_display(&semantic, &frame, names[index]));
    }
    {
        uint16_t root = 0u;
        athena_dom_node_t node;
        athena_text_view_t text;
        HTML10_CHECK(athena_dom_document_root(&semantic, 0u, &root));
        HTML10_CHECK(athena_dom_node(&semantic, root, &node));
        HTML10_CHECK((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT);
        HTML10_CHECK(html10_find_element(&semantic, "title", &index));
        HTML10_CHECK(html10_text_node(&semantic, index, &text));
        HTML10_CHECK(html10_text_equal(text, "HTML 1.0 <Draft>"));
        HTML10_CHECK(html10_find_element(&semantic, "h1", &index));
        HTML10_CHECK(html10_text_node(&semantic, index, &text));
        HTML10_CHECK(html10_text_equal(text, "Heading \xC3\x86\xC3\x86\xC3\x86"));
        HTML10_CHECK(html10_expect_entities(&semantic));
        HTML10_CHECK(html10_find_text(&semantic, "x <b>raw</b>", &index));
        HTML10_CHECK(athena_dom_node(&semantic, index, &node));
        HTML10_CHECK(athena_semantic_string(&semantic, node.text_id, &text));
        HTML10_CHECK(html10_text_equal(text, "x <b>raw</b> &lt;"));
        HTML10_CHECK(html10_find_text(&semantic, "l <i>raw</i>", &index));
        HTML10_CHECK(athena_dom_node(&semantic, index, &node));
        HTML10_CHECK(athena_semantic_string(&semantic, node.text_id, &text));
        HTML10_CHECK(html10_text_equal(text, "l <i>raw</i> &lt;"));
        HTML10_CHECK(html10_find_text(&semantic, "plain <b>raw</b>", &index));
        HTML10_CHECK(athena_dom_node(&semantic, index, &node));
        HTML10_CHECK(athena_semantic_string(&semantic, node.text_id, &text));
        HTML10_CHECK(html10_text_equal(text, "plain <b>raw</b> &lt;\nnext  line\n"));
    }
    HTML10_CHECK(html10_expect_empty(&semantic, "p"));
    HTML10_CHECK(html10_expect_empty(&semantic, "dt"));
    HTML10_CHECK(html10_expect_empty(&semantic, "dd"));
    HTML10_CHECK(html10_expect_empty(&semantic, "li"));
    HTML10_CHECK(html10_expect_empty(&semantic, "img"));
    HTML10_CHECK(html10_expect_empty(&semantic, "isindex"));
    HTML10_CHECK(html10_expect_empty(&semantic, "nextid"));
    HTML10_CHECK(html10_expect_empty(&semantic, "link"));
    HTML10_CHECK(html10_expect_empty(&semantic, "base"));
    HTML10_CHECK(html10_expect_empty(&semantic, "plaintext"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "nextid", "n", "Z67"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "link", "href", "next.html"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "base", "href", "https://example.test/"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "name", "top"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "href", "#bottom"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "rel", "next"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "rev", "prev"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "urn", "urn:example"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "title", "Top"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "a", "methods", "GET"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "img", "src", "pixel.rgba"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "pre", "width", "80"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "menu", "compact", ""));
    HTML10_CHECK(html10_expect_attribute(&semantic, "ul", "compact", ""));
    HTML10_CHECK(html10_expect_attribute(&semantic, "ol", "compact", ""));
    HTML10_CHECK(html10_expect_attribute(&semantic, "dir", "compact", ""));
    HTML10_CHECK(html10_expect_attribute(&semantic, "link", "name", "chapter"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "link", "rev", "prev"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "link", "urn", "urn:chapter"));
    HTML10_CHECK(html10_expect_attribute(&semantic, "link", "methods", "GET"));
    HTML10_CHECK(html10_expect_preformatted(&semantic, &frame));
    HTML10_CHECK(html10_expect_double_space(&semantic, &frame, "Multiple  spaces"));
    HTML10_CHECK(html10_expect_double_space(&semantic, &frame, "plain <b>raw</b>"));
    HTML10_CHECK(html10_expect_pre_tab(&semantic, &frame));
    HTML10_CHECK(html10_expect_plaintext_layout(&semantic, &frame));
    HTML10_CHECK(frame.layout.boxes.count != 0u && frame.layout.texts.count != 0u &&
        frame.layout.glyphs.count != 0u && frame.commands.count != 0u &&
        frame.batches.count != 0u);
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    HTML10_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    HTML10_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(html10_expect_image(&package, &semantic, &frame, &target));
    HTML10_CHECK(stats.command_count == frame.commands.count &&
        stats.batch_count == frame.batches.count && stats.draw_call_count != 0u);
    HTML10_CHECK(athena_test_render_hash(&target) != 0u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        HTML10_CHECK(output != 0);
        HTML10_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES,
            output) == ATHENA_TEST_RENDER_PIXEL_BYTES);
        HTML10_CHECK(fclose(output) == 0);
    }
    printf("html1.0: 44 elements, %u nodes, %u boxes, %u texts, %u glyphs, FNV 0x%08X\n",
        (unsigned int)semantic.nodes.count, (unsigned int)frame.layout.boxes.count,
        (unsigned int)frame.layout.texts.count, (unsigned int)frame.layout.glyphs.count,
        athena_test_render_hash(&target));
    HTML10_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    HTML10_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    HTML10_CHECK(athena_text_view_from_z(ATHENA_TEXT("html1.0")).size == 7u);
#endif
    return 0;
}
