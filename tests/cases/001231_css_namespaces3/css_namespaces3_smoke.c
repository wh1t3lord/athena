#include "../../support/render_test.h"

#define NAMESPACE_CHECK(expression) \
    if (!(expression)) { printf("CSS Namespaces check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define NAMESPACE_HELPER_CHECK(expression) \
    if (!(expression)) { printf("CSS Namespaces helper check failed at line %d\n", __LINE__); return 0; } \
    else ((void)0)

static int namespace_match(const athena_semantic_image_t* image, const char* selector,
    const char* local, const char* expected_uri)
{
    for (uint16_t index = 0u; index < image->rules.count; ++index)
    {
        athena_css_rule_t rule;
        athena_text_view_t text;
        memcpy(&rule, image->rules.data + (size_t)index * sizeof(rule), sizeof(rule));
        if (!athena_semantic_string(image, rule.selector_text_id, &text) ||
            text.size != strlen(selector) || memcmp(text.data, selector, text.size) != 0) continue;
        athena_css_namespace_t value;
        athena_text_view_t uri;
        NAMESPACE_HELPER_CHECK(athena_css_namespace_match(image, index,
            athena_text_view_from_z(local), 0, &value) == ATHENA_STATUS_SUCCESS);
        NAMESPACE_HELPER_CHECK(athena_semantic_string(image, value.uri_id, &uri));
        NAMESPACE_HELPER_CHECK(uri.size == strlen(expected_uri) &&
            memcmp(uri.data, expected_uri, uri.size) == 0);
        return 1;
    }
    return 0;
}

static int namespace_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    NAMESPACE_HELPER_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    NAMESPACE_HELPER_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    NAMESPACE_HELPER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    NAMESPACE_HELPER_CHECK(namespace_match(&semantic, "svg|rect", "rect", "http://www.w3.org/2000/svg"));
    NAMESPACE_HELPER_CHECK(namespace_match(&semantic, "ext|*", "anything", "http://example.com/ext2"));
    NAMESPACE_HELPER_CHECK(namespace_match(&semantic, "a\\62|th\\69 ng", "thing", "http://example.com/ab"));
    NAMESPACE_HELPER_CHECK(namespace_match(&semantic, "--custom|x", "x", "http://example.com/custom"));
    NAMESPACE_HELPER_CHECK(namespace_match(&semantic, "main", "main", "http://example.com/default"));
    for (uint16_t index = 0u; index < semantic.rules.count; ++index)
    {
        athena_css_rule_t rule;
        athena_text_view_t text;
        memcpy(&rule, semantic.rules.data + (size_t)index * sizeof(rule), sizeof(rule));
        if (!athena_semantic_string(&semantic, rule.selector_text_id, &text)) continue;
        if (text.size == 8u && memcmp(text.data, "*|circle", 8u) == 0)
        {
            athena_css_namespace_t value;
            NAMESPACE_HELPER_CHECK(athena_css_namespace_match(&semantic, index,
                athena_text_view_from_z("circle"), 0, &value) == ATHENA_STATUS_SUCCESS);
            NAMESPACE_HELPER_CHECK(value.uri_id == ATHENA_INVALID_ID16);
        }
        if (text.size == 6u && memcmp(text.data, "|local", 6u) == 0)
        {
            athena_css_namespace_t value;
            NAMESPACE_HELPER_CHECK(athena_css_namespace_match(&semantic, index,
                athena_text_view_from_z("local"), 0, &value) == ATHENA_STATUS_SUCCESS);
            NAMESPACE_HELPER_CHECK(value.uri_id == ATHENA_INVALID_ID16);
        }
        if (text.size == 11u && memcmp(text.data, "[ext|href]", 11u) == 0)
        {
            athena_package_section_view_t selectors;
            athena_css_namespace_selector_t selector;
            NAMESPACE_HELPER_CHECK(athena_css_namespace_selectors(&semantic, index, 0, &selectors) ==
                ATHENA_STATUS_SUCCESS);
            NAMESPACE_HELPER_CHECK(selectors.count == 1u);
            memcpy(&selector, selectors.data, sizeof(selector));
            NAMESPACE_HELPER_CHECK((selector.flags & ATHENA_CSS_NAMESPACE_ATTRIBUTE) != 0u);
        }
    }
    {
        athena_css_namespace_t value;
        athena_text_view_t uri;
        NAMESPACE_HELPER_CHECK(athena_css_namespace(&semantic, athena_text_view_make(0, 0u), 0, &value) ==
            ATHENA_STATUS_SUCCESS);
        NAMESPACE_HELPER_CHECK(athena_css_namespace_uri(&semantic, 1u, 0, &uri) == ATHENA_STATUS_SUCCESS);
        NAMESPACE_HELPER_CHECK(uri.size == strlen("http://example.com/default") &&
            memcmp(uri.data, "http://example.com/default", uri.size) == 0);
        NAMESPACE_HELPER_CHECK(athena_css_namespace(&semantic,
            athena_text_view_from_z("missing"), 0, &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        athena_feature_extension_t extension = athena_feature_extension_create();
        NAMESPACE_HELPER_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_CSS_NAMESPACES_3, 0u) == ATHENA_STATUS_SUCCESS);
        NAMESPACE_HELPER_CHECK(athena_css_namespace(&semantic, athena_text_view_make(0, 0u),
            &extension, &value) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        athena_package_section_view_t selectors;
        NAMESPACE_HELPER_CHECK(athena_css_namespace_selectors(&semantic, 0u, &extension,
            &selectors) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    return 1;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    NAMESPACE_CHECK(namespace_package(argv[1]));
    printf("CSS Namespaces 3: declarations, selectors and section 81/82: success\n");
    return 0;
}
