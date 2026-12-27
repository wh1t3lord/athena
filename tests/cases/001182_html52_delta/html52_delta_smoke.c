#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"
#include "expected-body.h"

#define HTML52_DELTA_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.2 delta check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html52_delta_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html52_delta_find(const athena_semantic_image_t* image,
    const char* id, const char* tag)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_node(image, index, &node) &&
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
            athena_semantic_string(image, node.name_id, &value) &&
            html52_delta_equal(value, tag) &&
            athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html52_delta_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    char output[128];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic = {0};
    athena_layout_image_t layout;
    athena_html50_form_request_t request;
    athena_config_t config = athena_config_create();
    const athena_feature_set_t features = athena_get_compiled_features();
    uint16_t form;
    uint16_t invalid_count = 0u;
    uint8_t valid = 0u;
    uint16_t index;
    uint8_t seen = 0u;
    if (argc != 2) return 1;
    HTML52_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0) != 0u);
    HTML52_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_1) != 0u);
    HTML52_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_2) != 0u);
    HTML52_DELTA_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML52_DELTA_CHECK(package.header.html_profile == ATHENA_HTML_PROFILE_HTML_5_2);
    HTML52_DELTA_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML52_DELTA_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML52_DELTA_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_SUCCESS);
    form = html52_delta_find(&semantic, "delta", "form");
    HTML52_DELTA_CHECK(form != ATHENA_INVALID_ID16);
    HTML52_DELTA_CHECK(html52_delta_find(&semantic, "legacy", "keygen") != ATHENA_INVALID_ID16);
    HTML52_DELTA_CHECK(html52_delta_find(&semantic, "opened", "dialog") != ATHENA_INVALID_ID16);
    HTML52_DELTA_CHECK(html52_delta_find(&semantic, "closed", "dialog") != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        athena_text_view_t value;
        HTML52_DELTA_CHECK(athena_layout_text(&layout, index, &text) != 0u);
        HTML52_DELTA_CHECK(athena_semantic_string(&semantic, text.text_id, &value));
        if (html52_delta_equal(value, "Hidden dialog")) return 1;
        if (html52_delta_equal(value, "Open dialog")) seen = (uint8_t)(seen | 1u);
        else if (html52_delta_equal(value, "After dialog")) seen = (uint8_t)(seen | 2u);
        else return 1;
    }
    HTML52_DELTA_CHECK(seen == 3u);
    HTML52_DELTA_CHECK(athena_html50_form_validate(&semantic, &config, form, 0, 0u,
        &invalid_count, &valid) == ATHENA_STATUS_SUCCESS);
    HTML52_DELTA_CHECK(invalid_count == 0u && valid != 0u);
    HTML52_DELTA_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_SUCCESS);
    HTML52_DELTA_CHECK(html52_delta_equal(request.target, "delta"));
    HTML52_DELTA_CHECK(html52_delta_equal(request.body, expected_body));
    HTML52_DELTA_CHECK(request.field_count == 1u);
    HTML52_DELTA_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_2, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML52_DELTA_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("html5.2 delta: open/closed dialog, removed keygen, feature switch: success\n");
    return 0;
}
