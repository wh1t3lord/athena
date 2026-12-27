#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_VALUES_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 values check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_values_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_values_form(const athena_semantic_image_t* image, const char* id)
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
            html50_values_equal(value, "form") &&
            athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_values_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    static const char expected[] =
        "datetime_utc=2026-02-03T04%3A05Z&"
        "datetime_offset=2026-02-03T04%3A05%3A06.007%2B02%3A30&"
        "datetime_previous=2024-03-01T01%3A15%2B02%3A00&"
        "datetime_next=2024-12-31T23%3A30-01%3A00&datetime_invalid=2026-02-30T04%3A05Z&"
        "date_leap=2024-02-29&date_invalid_leap=&date_zero_year=&"
        "month_valid=2026-02&month_invalid=2026-13&"
        "week_53=2020-W53&week_invalid_53=2021-W53&week_zero=2020-W00&"
        "time_fraction=23%3A59%3A59.009&time_trailing=04%3A05%3A06.500&"
        "time_hour=&time_minute=&time_second=&"
        "local_space=2024-02-29+23%3A59%3A01.500&local_zero_seconds=2024-02-29T23%3A59%3A00.000&"
        "number_exponent=1e2&number_decimal=.5&number_signed=-0.25e%2B2&"
        "number_nan=&number_exponent_invalid=&number_space=&"
        "range_default=50&range_invalid=50&range_underflow=0&range_overflow=100&"
        "range_step=60&range_clamp=20&range_midpoint=15&range_reversed=20&"
        "range_fraction=0.3&range_zero_exponent=0e999&range_any=0.26&"
        "color_default=%23000000&color_named=%23000000&color_upper=%23a0b1c2&color_short=%23000000";
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    char output[4096];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_html50_form_request_t request;
    athena_config_t config = athena_config_create();
    uint16_t form;
    if (argc != 2) return 1;
    HTML50_VALUES_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_VALUES_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_VALUES_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    form = html50_values_form(&semantic, "values");
    HTML50_VALUES_CHECK(form != ATHENA_INVALID_ID16);
    HTML50_VALUES_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_VALUES_CHECK(html50_values_equal(request.target, "values"));
    if (!html50_values_equal(request.body, expected))
    {
        printf("html5.0 expected body:\n%s\nactual body:\n%.*s\n", expected,
            (int)request.body.size, request.body.data);
        return 1;
    }
    HTML50_VALUES_CHECK(request.field_count == 41u);
    HTML50_VALUES_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_VALUES_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("html5.0 values: 41 sanitized fields, date/leap/range/color and runtime switch: success\n");
    return 0;
}
