#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"
#include "expected-body.h"
#include "expected-validity.h"

#define HTML53_DELTA_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.3 delta check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html53_delta_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html53_delta_find(const athena_semantic_image_t* image,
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
            html53_delta_equal(value, tag) &&
            athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html53_delta_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    char output[4096];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic = {0};
    athena_html50_form_request_t request;
    athena_config_t config = athena_config_create();
    const athena_feature_set_t features = athena_get_compiled_features();
    uint16_t form;
    uint16_t invalid_nodes[16];
    uint16_t invalid_count = 0u;
    uint8_t valid = 1u;
    uint16_t index;
    if (argc != 2) return 1;
    HTML53_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0) != 0u);
    HTML53_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_1) != 0u);
    HTML53_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_2) != 0u);
    HTML53_DELTA_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_3) != 0u);
    HTML53_DELTA_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML53_DELTA_CHECK(package.header.html_profile == ATHENA_HTML_PROFILE_HTML_5_3);
    HTML53_DELTA_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML53_DELTA_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    form = html53_delta_find(&semantic, "delta", "form");
    HTML53_DELTA_CHECK(form != ATHENA_INVALID_ID16);
    HTML53_DELTA_CHECK(html53_delta_find(&semantic, "legacy", "object") != ATHENA_INVALID_ID16);
    HTML53_DELTA_CHECK(html53_delta_find(&semantic, "oldplugin", "applet") != ATHENA_INVALID_ID16);
    for (index = 0u; index < sizeof(expected_validity) / sizeof(expected_validity[0]); ++index)
    {
        const uint16_t node = html53_delta_find(&semantic, expected_validity[index].id, "input");
        athena_html50_form_validity_t state;
        HTML53_DELTA_CHECK(node != ATHENA_INVALID_ID16);
        HTML53_DELTA_CHECK(athena_html50_form_control_state(&semantic, &config, node, &state) ==
            ATHENA_STATUS_SUCCESS);
        if (state.validity != expected_validity[index].flags ||
            state.control_kind != ATHENA_HTML50_CONTROL_EMAIL)
        {
            printf("html5.3 validity mismatch: %s, flags=%u kind=%u\n",
                expected_validity[index].id, (unsigned int)state.validity,
                (unsigned int)state.control_kind);
            return 1;
        }
    }
    HTML53_DELTA_CHECK(athena_html50_form_validate(&semantic, &config, form, invalid_nodes,
        (uint16_t)(sizeof(invalid_nodes) / sizeof(invalid_nodes[0])), &invalid_count, &valid) ==
        ATHENA_STATUS_SUCCESS);
    HTML53_DELTA_CHECK(invalid_count == 9u && valid == 0u);
    HTML53_DELTA_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_SUCCESS);
    HTML53_DELTA_CHECK(html53_delta_equal(request.target, "delta"));
    HTML53_DELTA_CHECK(html53_delta_equal(request.body, expected_body));
    HTML53_DELTA_CHECK(request.field_count == sizeof(expected_validity) / sizeof(expected_validity[0]));
    HTML53_DELTA_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_3, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML53_DELTA_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("html5.3 delta: object removal, international email, feature switch: success\n");
    return 0;
}
