#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML20_CHECK(expression) \
    if (!(expression)) { \
        printf("html2.0 check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html20_text_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && memcmp(text.data, expected, size) == 0;
}

static uint16_t html20_find(const athena_semantic_image_t* image, const char* name)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
            continue;
        if (athena_semantic_string(image, node.name_id, &text) && html20_text_equal(text, name))
            return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html20_parent_is(const athena_semantic_image_t* image,
    uint16_t index, const char* parent_name)
{
    athena_dom_node_t node;
    athena_dom_node_t parent;
    athena_text_view_t name;
    if (!athena_dom_node(image, index, &node) ||
        !athena_dom_node(image, node.parent, &parent) ||
        !athena_semantic_string(image, parent.name_id, &name)) return 0;
    return html20_text_equal(name, parent_name);
}

static uint16_t html20_find_input(const athena_semantic_image_t* image,
    const char* attribute_name, const char* expected)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
            continue;
        if (!athena_semantic_string(image, node.name_id, &value) ||
            !html20_text_equal(value, "input")) continue;
        if (!athena_dom_attribute_find(image, index, athena_text_view_from_z(attribute_name),
            &attribute)) continue;
        if (athena_semantic_string(image, attribute.value_id, &value) &&
            html20_text_equal(value, expected)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html20_write_rgba(const char* path, const uint8_t* pixels)
{
    FILE* file = fopen(path, "wb");
    int result;
    if (file == 0) return 0;
    result = fwrite(pixels, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, file) ==
        ATHENA_TEST_RENDER_PIXEL_BYTES;
    if (fclose(file) != 0) result = 0;
    return result;
}

static athena_status_t html20_open(const char* path, uint8_t* bytes, uint32_t capacity,
    athena_package_t* package, athena_paint_frame_t* frame, athena_test_render_io_t* io,
    athena_semantic_image_t* semantic)
{
    FILE* file = fopen(path, "rb");
    size_t size;
    athena_package_reader_t reader;
    athena_status_t status;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    size = fread(bytes, 1u, capacity, file);
    fclose(file);
    if (size <= ATHENA_BINARY_HEADER_SIZE) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = (uint32_t)size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    status = athena_package_load(&reader, package);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html2.0 package load: %s\n", athena_status_string(status));
        return status;
    }
    status = athena_paint_open(package, 0, frame);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html2.0 paint open: %s\n", athena_status_string(status));
        return status;
    }
    status = athena_semantic_open(package, semantic);
    if (status != ATHENA_STATUS_SUCCESS)
        printf("html2.0 semantic open: %s\n", athena_status_string(status));
    return status;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t package_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t fallback_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t html5_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t render_storage[64];
    athena_package_t package;
    athena_package_t fallback;
    athena_package_t html5;
    athena_semantic_image_t semantic;
    athena_semantic_image_t fallback_semantic;
    athena_semantic_image_t html5_semantic;
    athena_paint_frame_t frame;
    athena_paint_frame_t fallback_frame;
    athena_paint_frame_t html5_frame;
    athena_test_render_io_t io;
    athena_test_render_io_t fallback_io;
    athena_test_render_io_t html5_io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_html20_form_request_t request;
    char output[2048];
    uint16_t form;
    uint16_t password;
    uint16_t select;
    uint16_t index;
    uint32_t rgba_hash;
    uint32_t fallback_hash;
    uint32_t draw_calls;
    if (argc < 4 || argc > 6) return 1;
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        HTML20_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_2_0) != 0u);
    }
    HTML20_CHECK(html20_open(argv[1], package_bytes, (uint32_t)sizeof(package_bytes),
        &package, &frame, &io, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(package.read_calls == 2u && io.read_calls == 2u && semantic.nodes.count == 65u);
    HTML20_CHECK(html20_parent_is(&semantic, html20_find(&semantic, "head"), "html"));
    HTML20_CHECK(html20_parent_is(&semantic, html20_find(&semantic, "body"), "html"));
    HTML20_CHECK(html20_parent_is(&semantic, html20_find(&semantic, "title"), "head"));
    form = html20_find(&semantic, "form");
    HTML20_CHECK(form != ATHENA_INVALID_ID16 && html20_parent_is(&semantic, form, "body"));
    HTML20_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(html20_text_equal(request.target, "http://www.w3.org/sample"));
    HTML20_CHECK(html20_text_equal(request.body,
        "name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&password=secret&nickname="));
    HTML20_CHECK(html20_text_equal(request.content_type, "application/x-www-form-urlencoded"));
    HTML20_CHECK(request.method == ATHENA_HTML20_FORM_METHOD_POST && request.field_count == 7u);
    HTML20_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_GET,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(html20_text_equal(request.target,
        "http://www.w3.org/sample?name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&password=secret&nickname="));
    HTML20_CHECK(request.body.size == 0u && request.field_count == 7u);
    HTML20_CHECK(athena_html20_form_encode(&semantic, form, 0u, output,
        (uint32_t)sizeof(output), &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML20_CHECK(athena_html20_form_encode(&semantic, form, ATHENA_HTML20_FORM_METHOD_GET,
        output, 8u, &request) == ATHENA_STATUS_OUT_OF_MEMORY);
    HTML20_CHECK(athena_html20_form_encode(&semantic, 0u, ATHENA_HTML20_FORM_METHOD_GET,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_INVALID_ARGUMENT);

    HTML20_CHECK(html20_open(argv[2], fallback_bytes, (uint32_t)sizeof(fallback_bytes),
        &fallback, &fallback_frame, &fallback_io, &fallback_semantic) == ATHENA_STATUS_SUCCESS);
    form = html20_find(&fallback_semantic, "form");
    HTML20_CHECK(form != ATHENA_INVALID_ID16);
    HTML20_CHECK(athena_html20_form_encode(&fallback_semantic, form,
        ATHENA_HTML20_FORM_METHOD_GET, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(html20_text_equal(request.target,
        "http://host/base?q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&lines=one%0D%0Atwo"));
    HTML20_CHECK(athena_html20_form_encode(&fallback_semantic, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(html20_text_equal(request.target, "http://host/base"));
    HTML20_CHECK(html20_text_equal(request.body,
        "q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&lines=one%0D%0Atwo"));
    HTML20_CHECK(request.field_count == 6u);

    HTML20_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    {
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        HTML20_CHECK(athena_render_init(&context, render_storage,
            (uint32_t)sizeof(render_storage), &config) == ATHENA_STATUS_SUCCESS);
    }
    HTML20_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    rgba_hash = athena_test_render_hash(&target);
    draw_calls = stats.draw_call_count;
    if (argc >= 5) { HTML20_CHECK(html20_write_rgba(argv[4], pixels.data)); }
    HTML20_CHECK(athena_render_draw(&context, &fallback_frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    fallback_hash = athena_test_render_hash(&target);
    if (argc >= 6) { HTML20_CHECK(html20_write_rgba(argv[5], pixels.data)); }
    HTML20_CHECK(rgba_hash == 0x34870B45u);
    HTML20_CHECK(fallback_hash == 0xC8D915C5u);
    HTML20_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);

    password = html20_find_input(&semantic, "type", "password");
    select = html20_find(&semantic, "select");
    HTML20_CHECK(password != ATHENA_INVALID_ID16 && select != ATHENA_INVALID_ID16);
    {
        athena_layout_image_t layout;
        athena_layout_text_t text;
        uint8_t password_glyphs = 0u;
        uint8_t select_text = 0u;
        const uint16_t male = html20_find_input(&semantic, "value", "male");
        const uint16_t female = html20_find_input(&semantic, "value", "female");
        const uint16_t family = html20_find_input(&semantic, "name", "family");
        HTML20_CHECK(male != ATHENA_INVALID_ID16 && female != ATHENA_INVALID_ID16 &&
            family != ATHENA_INVALID_ID16);
        HTML20_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < layout.texts.count; ++index)
        {
            athena_package_section_view_t glyphs;
            uint16_t glyph_index;
            HTML20_CHECK(athena_layout_text(&layout, index, &text) != 0u);
            if (text.node_index == password)
            {
                HTML20_CHECK(athena_layout_glyphs(&layout, index, &glyphs) == ATHENA_STATUS_SUCCESS);
                HTML20_CHECK(glyphs.count == 6u);
                for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
                {
                    const athena_layout_glyph_t* glyph = (const athena_layout_glyph_t*)(
                        glyphs.data + (size_t)glyph_index * sizeof(athena_layout_glyph_t));
                    HTML20_CHECK(glyph->codepoint == (uint32_t)'*');
                }
                password_glyphs = 1u;
            }
            else if (text.node_index == select)
            {
                athena_text_view_t value;
                HTML20_CHECK(athena_semantic_string(&semantic, text.text_id, &value));
                HTML20_CHECK(html20_text_equal(value, "Peach and Orange\n"));
                HTML20_CHECK(athena_layout_glyphs(&layout, index, &glyphs) == ATHENA_STATUS_SUCCESS);
                HTML20_CHECK(glyphs.count == 16u);
                for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
                {
                    const athena_layout_glyph_t* glyph = (const athena_layout_glyph_t*)(
                        glyphs.data + (size_t)glyph_index * sizeof(athena_layout_glyph_t));
                    HTML20_CHECK(glyph->codepoint != 0x0Au &&
                        (glyph->flags & ATHENA_LAYOUT_GLYPH_FALLBACK) == 0u);
                }
                select_text = 1u;
            }
            else if (text.node_index == male || text.node_index == female ||
                text.node_index == family)
            {
                HTML20_CHECK(text.node_index == ATHENA_INVALID_ID16);
            }
        }
        HTML20_CHECK(password_glyphs != 0u && select_text != 0u);
        {
            athena_layout_image_t fallback_layout;
            const uint16_t hidden = html20_find_input(&fallback_semantic, "type", "hidden");
            uint8_t verified = 0u;
            HTML20_CHECK(male != ATHENA_INVALID_ID16 && female != ATHENA_INVALID_ID16 &&
                hidden != ATHENA_INVALID_ID16);
            HTML20_CHECK(athena_layout_open(&fallback, 0, &fallback_layout) == ATHENA_STATUS_SUCCESS);
            for (index = 0u; index < layout.boxes.count; ++index)
            {
                athena_layout_box_t box;
                HTML20_CHECK(athena_layout_box(&layout, index, &box) != 0u);
                if (box.node_index == male)
                {
                    HTML20_CHECK(box.background == 0x202020FFu);
                    verified |= 1u;
                }
                else if (box.node_index == female)
                {
                    HTML20_CHECK(box.background == 0xA0A0A0FFu);
                    verified |= 2u;
                }
            }
            for (index = 0u; index < fallback_layout.boxes.count; ++index)
            {
                athena_layout_box_t box;
                HTML20_CHECK(athena_layout_box(&fallback_layout, index, &box) != 0u);
                HTML20_CHECK(box.node_index != hidden);
            }
            verified |= 4u;
            {
                const uint16_t textarea = html20_find(&fallback_semantic, "textarea");
                athena_dom_node_t area;
                uint16_t runs = 0u;
                HTML20_CHECK(textarea != ATHENA_INVALID_ID16 &&
                    athena_dom_node(&fallback_semantic, textarea, &area) != 0u);
                {
                    athena_dom_node_t area_text;
                    athena_text_view_t initial;
                    HTML20_CHECK(athena_dom_node(&fallback_semantic, area.first_child,
                        &area_text) != 0u);
                    HTML20_CHECK(athena_semantic_string(&fallback_semantic,
                        area_text.text_id, &initial));
                    HTML20_CHECK(html20_text_equal(initial, "one\ntwo"));
                }
                for (index = 0u; index < fallback_layout.texts.count; ++index)
                {
                    athena_package_section_view_t area_glyphs;
                    uint16_t glyph_index;
                    HTML20_CHECK(athena_layout_text(&fallback_layout, index, &text) != 0u);
                    if (text.node_index != area.first_child) continue;
                    HTML20_CHECK(athena_layout_glyphs(&fallback_layout, index, &area_glyphs) ==
                        ATHENA_STATUS_SUCCESS);
                    {
                        uint16_t visible = 0u;
                        for (glyph_index = 0u; glyph_index < area_glyphs.count; ++glyph_index)
                        {
                            const athena_layout_glyph_t* glyph = (const athena_layout_glyph_t*)(
                                area_glyphs.data + (size_t)glyph_index * sizeof(athena_layout_glyph_t));
                            HTML20_CHECK(glyph->codepoint != 0x0Au &&
                                (glyph->flags & ATHENA_LAYOUT_GLYPH_FALLBACK) == 0u);
                            if ((glyph->flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) == 0u) ++visible;
                        }
                        HTML20_CHECK(visible == 3u);
                    }
                    ++runs;
                }
                HTML20_CHECK(runs == 2u);
                verified |= 8u;
            }
            HTML20_CHECK(verified == 15u);
        }
    }
    HTML20_CHECK(html20_open(argv[3], html5_bytes, (uint32_t)sizeof(html5_bytes),
        &html5, &html5_frame, &html5_io, &html5_semantic) == ATHENA_STATUS_SUCCESS);
    HTML20_CHECK(athena_html20_form_encode(&html5_semantic, 0u,
        ATHENA_HTML20_FORM_METHOD_GET, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_PROFILE_MISMATCH);
    printf("html2.0: 65 nodes, POST/GET fields=7, password bullets, RGBA 0x%08X/0x%08X, draw calls %u: success\n",
        (unsigned int)rgba_hash, (unsigned int)fallback_hash, (unsigned int)draw_calls);
    return 0;
}
