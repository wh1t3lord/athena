#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_CONSTRAINTS_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 constraints check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_constraints_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_constraints_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_constraints_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html50_constraints_id(const athena_semantic_image_t* image, uint16_t index,
    athena_text_view_t* id)
{
    athena_dom_attribute_t attribute;
    if (!athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute))
        return 0;
    return athena_semantic_string(image, attribute.value_id, id) != 0;
}

static int html50_constraints_check(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* id, uint16_t validity, uint16_t flags)
{
    const uint16_t index = html50_constraints_find(image, id);
    athena_html50_form_validity_t state = {0u, 0u, 0u, 0u, 0u};
    if (index == ATHENA_INVALID_ID16 ||
        athena_html50_form_control_state(image, config, index, &state) != ATHENA_STATUS_SUCCESS ||
        state.validity != validity || state.flags != flags)
    {
        printf("html5.0 state mismatch: %s, actual validity=%04X flags=%04X, expected validity=%04X flags=%04X\n",
            id, (unsigned int)state.validity, (unsigned int)state.flags,
            (unsigned int)validity, (unsigned int)flags);
        return 0;
    }
    return 1;
}

static int html50_constraints_form(const athena_semantic_image_t* image,
    const athena_config_t* config, uint16_t form, uint16_t capacity,
    athena_status_t expected_status, uint16_t expected_count, uint8_t expected_valid)
{
    uint16_t invalid[64];
    uint16_t count = 0u;
    uint8_t valid = 0u;
    const athena_status_t status = athena_html50_form_validate(image, config, form,
        capacity == 65535u ? 0 : invalid, capacity == 65535u ? 0u : capacity,
        &count, &valid);
    static const char* const ids[] = {
        "required_text", "required_checkbox", "required_radio_none_a", "required_radio_none_b",
        "required_select", "required_multiple", "required_area", "disabled_legend",
        "email_bad", "email_multiple_bad", "url_bad", "number_under", "number_over",
        "number_step", "date_under", "time_step"
    };
    if (status != expected_status || count != expected_count || valid != expected_valid)
    {
        printf("html5.0 form mismatch: status=%d count=%u valid=%u, expected status=%d count=%u valid=%u\n",
            (int)status, (unsigned int)count, (unsigned int)valid,
            (int)expected_status, (unsigned int)expected_count, (unsigned int)expected_valid);
        return 0;
    }
    if (capacity == 65535u) return 1;
    for (uint16_t index = 0u; index < expected_count && index < capacity && index < 16u; ++index)
        if (invalid[index] != html50_constraints_find(image, ids[index])) return 0;
    return 1;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_config_t config = athena_config_create();
    athena_html50_form_validity_t state;
    uint16_t form;
    uint16_t pattern;
    uint16_t empty;
    uint16_t index;
    if (argc != 2) return 1;
    HTML50_CONSTRAINTS_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_CONSTRAINTS_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_CONSTRAINTS_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    form = html50_constraints_find(&semantic, "constraints");
    pattern = html50_constraints_find(&semantic, "pattern");
    empty = html50_constraints_find(&semantic, "valid_empty");
    HTML50_CONSTRAINTS_CHECK(form != ATHENA_INVALID_ID16 && pattern != ATHENA_INVALID_ID16 &&
        empty != ATHENA_INVALID_ID16);
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_text",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_radio_none_a",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_radio_a", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_select",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_select_value", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_multiple",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED |
        ATHENA_HTML50_FORM_CONTROL_MULTIPLE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "required_area",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "readonly_text", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED | ATHENA_HTML50_FORM_CONTROL_READONLY |
        ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "checkbox_readonly", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED | ATHENA_HTML50_FORM_CONTROL_READONLY));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "hidden_required", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "disabled_field", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED | ATHENA_HTML50_FORM_CONTROL_DISABLED |
        ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "disabled_legend",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "datalist_required",
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING,
        ATHENA_HTML50_FORM_CONTROL_BARRED | ATHENA_HTML50_FORM_CONTROL_REQUIRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "email_bad",
        ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "email_good", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "email_multiple_bad",
        ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE | ATHENA_HTML50_FORM_CONTROL_MULTIPLE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "url_bad",
        ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "url_good", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "number_under",
        ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "number_over",
        ATHENA_HTML50_FORM_VALIDITY_RANGE_OVERFLOW, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "number_step",
        ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "number_step_base", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "range_under", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "date_under",
        ATHENA_HTML50_FORM_VALIDITY_RANGE_UNDERFLOW, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "time_step",
        ATHENA_HTML50_FORM_VALIDITY_STEP_MISMATCH, ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "time_step_valid", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "length_default", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "button_submit", 0u,
        ATHENA_HTML50_FORM_CONTROL_CANDIDATE));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "button_reset", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_check(&semantic, &config, "button_plain", 0u,
        ATHENA_HTML50_FORM_CONTROL_BARRED));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_form(&semantic, &config, form, 65535u,
        ATHENA_STATUS_SUCCESS, 16u, 0u));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_form(&semantic, &config, form, 64u,
        ATHENA_STATUS_SUCCESS, 16u, 0u));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_form(&semantic, &config, form, 4u,
        ATHENA_STATUS_OUT_OF_MEMORY, 16u, 0u));
    HTML50_CONSTRAINTS_CHECK(html50_constraints_form(&semantic, &config, empty, 0u,
        ATHENA_STATUS_SUCCESS, 0u, 1u));
    HTML50_CONSTRAINTS_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_constraints_find(&semantic, "pattern_text"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_CONSTRAINTS_CHECK(athena_html50_form_validate(&semantic, &config, pattern, 0, 0u,
        &index, &state.reserved) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_CONSTRAINTS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_CONSTRAINTS_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_constraints_find(&semantic, "required_text"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_CONSTRAINTS_CHECK(athena_html50_form_validate(&semantic, &config, empty, 0, 0u,
        &index, &state.reserved) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_CONSTRAINTS_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) ==
        ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < semantic.nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t id;
        athena_status_t status;
        if (!athena_dom_node(&semantic, index, &node)) return 1;
        if (!html50_constraints_id(&semantic, index, &id)) continue;
        if (athena_semantic_string(&semantic, node.name_id, &id) &&
            html50_constraints_equal(id, "form"))
        {
            HTML50_CONSTRAINTS_CHECK(html50_constraints_id(&semantic, index, &id));
            printf("form|%.*s|%u\n", (int)id.size, id.data, (unsigned int)index);
            continue;
        }
        status = athena_html50_form_control_state(&semantic, &config, index, &state);
        if (status == ATHENA_STATUS_INVALID_ARGUMENT) continue;
        HTML50_CONSTRAINTS_CHECK(html50_constraints_id(&semantic, index, &id));
        if (status != ATHENA_STATUS_SUCCESS)
        {
            HTML50_CONSTRAINTS_CHECK(status == ATHENA_STATUS_UNSUPPORTED_FEATURE &&
                html50_constraints_equal(id, "pattern_text"));
            printf("unsupported|%.*s|%d\n", (int)id.size, id.data, (int)status);
            continue;
        }
        printf("state|%.*s|%u|%04X|%04X|%u|%u\n", (int)id.size, id.data,
            (unsigned int)index, (unsigned int)state.validity, (unsigned int)state.flags,
            (unsigned int)state.control_kind, (unsigned int)state.form_node);
    }
    printf("validation|constraints|16|0\n");
    printf("validation|valid_empty|0|1\n");
    printf("html5.0 constraints: 16 invalid controls, required/email/URL/number/date/time and bounded form validation: success\n");
    return 0;
}
