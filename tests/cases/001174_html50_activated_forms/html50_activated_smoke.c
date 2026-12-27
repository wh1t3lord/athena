#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_ACTIVATED_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 activated check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_activated_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_activated_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_activated_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static athena_html50_form_submission_t html50_activated_descriptor(uint16_t submitter,
    uint16_t x, uint16_t y)
{
    athena_html50_form_submission_t result;
    result.struct_size = (uint16_t)sizeof(result);
    result.struct_version = ATHENA_HTML50_FORM_SUBMISSION_VERSION;
    result.submitter_node = submitter;
    result.image_x = x;
    result.image_y = y;
    result.flags = 0u;
    return result;
}

static int html50_activated_request(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* form_id, const char* submitter_id,
    uint16_t x, uint16_t y, athena_html50_form_method_t method,
    athena_html50_form_method_t expected_method, const char* target, const char* body,
    uint16_t fields)
{
    char output[2048];
    athena_html50_form_request_t request;
    const uint16_t form = html50_activated_find(image, form_id);
    const uint16_t submitter = html50_activated_find(image, submitter_id);
    const athena_html50_form_submission_t submission = html50_activated_descriptor(
        submitter, x, y);
    const athena_status_t status = athena_html50_form_encode_submission(image, config,
        form, &submission, method, output, (uint32_t)sizeof(output), &request);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html5.0 activated status: %s/%s = %d\n", form_id, submitter_id, (int)status);
        return 0;
    }
    if (!html50_activated_equal(request.target, target) ||
        !html50_activated_equal(request.body, body) || request.method != expected_method ||
        request.field_count != fields)
    {
        printf("html5.0 activated mismatch: %s/%s, target=%.*s body=%.*s fields=%u method=%d\n",
            form_id, submitter_id, (int)request.target.size, request.target.data,
            (int)request.body.size, request.body.data, (unsigned int)request.field_count,
            (int)request.method);
        return 0;
    }
    printf("request|%s|%s|%s|%.*s|%.*s|%u\n", form_id, submitter_id,
        expected_method == ATHENA_HTML20_FORM_METHOD_GET ? "GET" : "POST",
        (int)request.target.size, request.target.data, (int)request.body.size,
        request.body.data, (unsigned int)request.field_count);
    return 1;
}

static athena_status_t html50_activated_status(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* form_id, const char* submitter_id)
{
    char output[2048];
    athena_html50_form_request_t request;
    const athena_html50_form_submission_t submission = html50_activated_descriptor(
        html50_activated_find(image, submitter_id), 0u, 0u);
    return athena_html50_form_encode_submission(image, config,
        html50_activated_find(image, form_id), &submission, ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request);
}

int main(int argc, char** argv)
{
    static const char initial[] = "field=value";
    static const char cp_body[] =
        "caf%E9=A%E9%80%26%23128512%3B&area=line1%0D%0Aline2&_charset_=windows-1252";
    static const char cp_activated[] =
        "cp1252?caf%E9=A%E9%80%26%23128512%3B&area=line1%0D%0Aline2&"
        "_charset_=windows-1252&go=%E9";
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    char output[2048];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_config_t config = athena_config_create();
    athena_html50_form_request_t request;
    athena_html50_form_submission_t submission;
    uint16_t activated;
    uint16_t cp1252;
    uint16_t alias;
    if (argc != 2) return 1;
    HTML50_ACTIVATED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_ACTIVATED_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_ACTIVATED_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    activated = html50_activated_find(&semantic, "activated");
    cp1252 = html50_activated_find(&semantic, "cp1252");
    alias = html50_activated_find(&semantic, "latin_alias");
    HTML50_ACTIVATED_CHECK(activated != ATHENA_INVALID_ID16 && cp1252 != ATHENA_INVALID_ID16 &&
        alias != ATHENA_INVALID_ID16);
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode(&semantic, &config, activated,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_ACTIVATED_CHECK(html50_activated_equal(request.body, initial) &&
        request.field_count == 1u);
    printf("request|activated|-|POST|%.*s|%.*s|%u\n", (int)request.target.size,
        request.target.data, (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "first",
        0u, 0u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        "form-action?field=value&first=one", "", 2u));
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "second",
        0u, 0u, ATHENA_HTML20_FORM_METHOD_GET, ATHENA_HTML20_FORM_METHOD_POST,
        "second-action", "field=value&second=two", 2u));
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "button",
        0u, 0u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        "button-action?field=value&button=three", "", 2u));
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "image",
        7u, 9u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        "image-action?field=value&image.x=7&image.y=9", "", 3u));
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "image_plain",
        2u, 3u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        "plain-action?field=value&x=2&y=3", "", 3u));
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "activated", "external",
        0u, 0u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        "external-action?field=value&external=outside", "", 2u));
    {
        const athena_status_t cp_status = athena_html50_form_encode(&semantic, &config, cp1252,
            ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request);
        if (cp_status != ATHENA_STATUS_SUCCESS)
            printf("html5.0 cp1252 status=%d\n", (int)cp_status);
        HTML50_ACTIVATED_CHECK(cp_status == ATHENA_STATUS_SUCCESS);
    }
    if (!html50_activated_equal(request.body, cp_body) || request.field_count != 3u)
        printf("html5.0 cp1252 body=%.*s fields=%u\n", (int)request.body.size,
            request.body.data, (unsigned int)request.field_count);
    HTML50_ACTIVATED_CHECK(html50_activated_equal(request.body, cp_body) &&
        request.field_count == 3u);
    printf("request|cp1252|-|POST|%.*s|%.*s|%u\n", (int)request.target.size,
        request.target.data, (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    HTML50_ACTIVATED_CHECK(html50_activated_request(&semantic, &config, "cp1252", "cp_button",
        0u, 0u, ATHENA_HTML20_FORM_METHOD_POST, ATHENA_HTML20_FORM_METHOD_GET,
        cp_activated, "", 4u));
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode(&semantic, &config, alias,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_ACTIVATED_CHECK(html50_activated_equal(request.body, "currency=%80") &&
        request.field_count == 1u);
    printf("request|latin_alias|-|POST|%.*s|%.*s|%u\n", (int)request.target.size,
        request.target.data, (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode(&semantic, &config,
        html50_activated_find(&semantic, "unsupported_charset"), ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode(&semantic, &config,
        html50_activated_find(&semantic, "unsupported_enctype"), ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "enctype_override") ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "wrong") ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "other_submit") ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "disabled_submit") ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "missing") ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    submission = html50_activated_descriptor(html50_activated_find(&semantic, "first"), 1u, 0u);
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode_submission(&semantic, &config, activated,
        &submission, ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    submission = html50_activated_descriptor(html50_activated_find(&semantic, "first"), 0u, 0u);
    submission.struct_size = 0u;
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode_submission(&semantic, &config, activated,
        &submission, ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_ACTIVATED_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_ACTIVATED_CHECK(html50_activated_status(&semantic, &config, "activated", "first") ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_ACTIVATED_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) ==
        ATHENA_STATUS_SUCCESS);
    submission = html50_activated_descriptor(html50_activated_find(&semantic, "image"), 7u, 9u);
    HTML50_ACTIVATED_CHECK(athena_html50_form_encode_submission(&semantic, &config, activated,
        &submission, ATHENA_HTML20_FORM_METHOD_GET, output, 1u,
        &request) == ATHENA_STATUS_OUT_OF_MEMORY);
    printf("html5.0 activated: submit/button/image coordinates, overrides, windows-1252 and NCR: success\n");
    return 0;
}
