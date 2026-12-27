#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_FORMS_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 forms check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_forms_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_forms_find(const athena_semantic_image_t* image, const char* id)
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
            html50_forms_equal(value, "form") &&
            athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_forms_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    static const char expected[] =
        "text=+A%26B%7E*C+&text.dir=ltr&hidden=H&search=+query+&tel=%2B7+123&"
        "url=http%3A%2F%2Fhost%2Fab&email=a%40example.com&"
        "multiple_email=first%40example.com%2Csecond%40example.com&password=secret&"
        "checkbox=on&radio=b&file=&select=b&multiple=a&multiple=b&default_select=a&"
        "area=A%26B%0D%0Anext&area.dir=ltr&legend=yes&external=outside";
    static const char expected_states[] =
        "datetime=2026-02-03T04%3A05Z&date=2026-02-03&month=2026-02&week=2026-W05&"
        "time=04%3A05&datetime_local=2026-02-03T04%3A05&number=1e2&range=50&color=%23000000";
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    char output[2048];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_html50_form_request_t request;
    athena_config_t config = athena_config_create();
    uint16_t core;
    uint16_t empty;
    uint16_t states;
    uint16_t charset;
    uint16_t non_utf8;
    if (argc != 2) return 1;
    HTML50_FORMS_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_FORMS_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    core = html50_forms_find(&semantic, "core");
    empty = html50_forms_find(&semantic, "empty");
    states = html50_forms_find(&semantic, "states");
    charset = html50_forms_find(&semantic, "charset");
    non_utf8 = html50_forms_find(&semantic, "non_utf8");
    HTML50_FORMS_CHECK(core != ATHENA_INVALID_ID16 && empty != ATHENA_INVALID_ID16 &&
        states != ATHENA_INVALID_ID16 && charset != ATHENA_INVALID_ID16 &&
        non_utf8 != ATHENA_INVALID_ID16);
    {
        const athena_status_t status = athena_html50_form_encode(&semantic, &config, core,
            ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request);
        if (status != ATHENA_STATUS_SUCCESS) printf("html5.0 core form status: %d\n", (int)status);
        HTML50_FORMS_CHECK(status == ATHENA_STATUS_SUCCESS);
    }
    HTML50_FORMS_CHECK(html50_forms_equal(request.target, "submit"));
    HTML50_FORMS_CHECK(html50_forms_equal(request.body, expected));
    HTML50_FORMS_CHECK(html50_forms_equal(request.content_type,
        "application/x-www-form-urlencoded"));
    HTML50_FORMS_CHECK(request.field_count == 20u && request.method == ATHENA_HTML20_FORM_METHOD_POST);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, core,
        ATHENA_HTML20_FORM_METHOD_GET, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(request.target.size == sizeof(expected) + 6u);
    HTML50_FORMS_CHECK(memcmp(request.target.data, "submit?", 7u) == 0);
    HTML50_FORMS_CHECK(memcmp(request.target.data + 7u, expected, sizeof(expected) - 1u) == 0);
    HTML50_FORMS_CHECK(request.body.size == 0u && request.field_count == 20u);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, empty,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(html50_forms_equal(request.body, "empty_name=skip") &&
        request.field_count == 1u);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, states,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(html50_forms_equal(request.target, "states"));
    HTML50_FORMS_CHECK(html50_forms_equal(request.body, expected_states) &&
        request.field_count == 9u);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, charset,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(html50_forms_equal(request.body, "_charset_=UTF-8") &&
        request.field_count == 1u);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, non_utf8,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(html50_forms_equal(request.body, "ascii=ascii") &&
        request.field_count == 1u);
    HTML50_FORMS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, core,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_FORMS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, core,
        ATHENA_HTML20_FORM_METHOD_POST, output, 1u, &request) == ATHENA_STATUS_OUT_OF_MEMORY);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, 0u,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_FORMS_CHECK(athena_html50_form_encode(&semantic, &config, core, 0u,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    printf("html5.0 forms: two reads, 20 core fields, owner/disabled/dirname/select/file/CRLF, GET/POST: success\n");
    return 0;
}
