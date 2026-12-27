#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_PATTERN_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 pattern check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

typedef struct html50_pattern_expected_t
{
    const char* id;
    uint16_t validity;
    uint16_t flags;
} html50_pattern_expected_t;

static int html50_pattern_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_pattern_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_pattern_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int html50_pattern_id(const athena_semantic_image_t* image, uint16_t index,
    athena_text_view_t* id)
{
    athena_dom_attribute_t attribute;
    if (!athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute))
        return 0;
    return athena_semantic_string(image, attribute.value_id, id) != 0;
}

static int html50_pattern_check(const athena_semantic_image_t* image,
    const athena_config_t* config, const html50_pattern_expected_t* expected)
{
    const uint16_t index = html50_pattern_find(image, expected->id);
    athena_html50_form_validity_t state = {0u, 0u, 0u, 0u, 0u};
    if (index == ATHENA_INVALID_ID16 ||
        athena_html50_form_control_state(image, config, index, &state) != ATHENA_STATUS_SUCCESS ||
        state.validity != expected->validity || state.flags != expected->flags)
    {
        printf("html5.0 pattern state mismatch: %s, validity=%04X flags=%04X, expected=%04X/%04X\n",
            expected->id, (unsigned int)state.validity, (unsigned int)state.flags,
            (unsigned int)expected->validity, (unsigned int)expected->flags);
        return 0;
    }
    return 1;
}

int main(int argc, char** argv)
{
    static const html50_pattern_expected_t expected[] = {
        {"part", 0u, 1u}, {"part_bad", 4u, 1u}, {"alt", 0u, 1u}, {"alt_bad", 4u, 1u},
        {"empty_plus", 0u, 1u}, {"empty_star", 0u, 1u}, {"empty_question", 0u, 1u},
        {"star", 0u, 1u}, {"star_bad", 4u, 1u},
        {"question", 0u, 1u}, {"question_bad", 4u, 1u},
        {"repeat", 0u, 1u}, {"repeat_short", 4u, 1u}, {"repeat_long", 4u, 1u},
        {"class_email", 0u, 0x41u}, {"class_email_bad", 4u, 0x41u},
        {"escape_digit", 0u, 1u}, {"escape_digit_bad", 4u, 1u},
        {"escape_word", 0u, 1u}, {"escape_space", 0u, 1u}, {"escape_hex", 0u, 1u},
        {"escape_unicode", 0u, 1u}, {"escape_unicode_brace", 0u, 1u},
        {"unicode_class", 0u, 1u}, {"unicode_class_bad", 4u, 1u},
        {"anchored", 0u, 1u}, {"anchored_bad", 4u, 1u},
        {"class_escape", 0u, 1u}, {"class_escape_bad", 4u, 1u},
        {"negated_escape", 0u, 1u}, {"escaped_dot", 0u, 1u},
        {"escaped_dot_bad", 4u, 1u}, {"invalid_pattern", 0u, 1u}, {"group", 0u, 1u}, {"group_bad", 4u, 1u},
        {"negated", 0u, 1u}, {"negated_bad", 4u, 1u}, {"dot", 0u, 1u}, {"dot_newline", 4u, 1u}
    };
    static const char* const invalid_ids[] = {
        "part_bad", "alt_bad", "star_bad", "question_bad", "repeat_short", "repeat_long",
        "class_email_bad", "escape_digit_bad", "unicode_class_bad", "anchored_bad",
        "class_escape_bad", "escaped_dot_bad", "group_bad", "negated_bad", "dot_newline"
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_config_t config = athena_config_create();
    athena_html50_form_validity_t state;
    uint16_t form;
    uint16_t unsupported;
    uint16_t invalid[15];
    uint16_t count = 0u;
    uint8_t valid = 0u;
    uint16_t index;
    if (argc != 2) return 1;
    HTML50_PATTERN_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_PATTERN_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_PATTERN_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    form = html50_pattern_find(&semantic, "patterns");
    unsupported = html50_pattern_find(&semantic, "unsupported");
    HTML50_PATTERN_CHECK(form != ATHENA_INVALID_ID16 && unsupported != ATHENA_INVALID_ID16);
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        HTML50_PATTERN_CHECK(html50_pattern_check(&semantic, &config, expected + index));
    HTML50_PATTERN_CHECK(athena_html50_form_validate(&semantic, &config, form, invalid, 15u,
        &count, &valid) == ATHENA_STATUS_SUCCESS && count == 15u && valid == 0u);
    for (index = 0u; index < 15u; ++index)
        HTML50_PATTERN_CHECK(invalid[index] == html50_pattern_find(&semantic, invalid_ids[index]));
    HTML50_PATTERN_CHECK(athena_html50_form_validate(&semantic, &config, form, invalid, 4u,
        &count, &valid) == ATHENA_STATUS_OUT_OF_MEMORY && count == 15u && valid == 0u);
    HTML50_PATTERN_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_pattern_find(&semantic, "backref"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_pattern_find(&semantic, "lookahead"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_pattern_find(&semantic, "anchor_middle"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_pattern_find(&semantic, "lazy_quantifier"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_html50_form_validate(&semantic, &config, unsupported, 0, 0u,
        &count, &valid) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_PATTERN_CHECK(athena_html50_form_control_state(&semantic, &config,
        html50_pattern_find(&semantic, "part"), &state) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_PATTERN_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) ==
        ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < semantic.nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t id;
        athena_status_t status;
        if (!athena_dom_node(&semantic, index, &node)) return 1;
        if (athena_semantic_string(&semantic, node.name_id, &id) &&
            html50_pattern_equal(id, "form"))
        {
            HTML50_PATTERN_CHECK(html50_pattern_id(&semantic, index, &id));
            printf("form|%.*s|%u\n", (int)id.size, id.data, (unsigned int)index);
            continue;
        }
        status = athena_html50_form_control_state(&semantic, &config, index, &state);
        if (status == ATHENA_STATUS_INVALID_ARGUMENT) continue;
        HTML50_PATTERN_CHECK(html50_pattern_id(&semantic, index, &id));
        if (status != ATHENA_STATUS_SUCCESS)
        {
            HTML50_PATTERN_CHECK(status == ATHENA_STATUS_UNSUPPORTED_FEATURE);
            printf("unsupported|%.*s|%d\n", (int)id.size, id.data, (int)status);
            continue;
        }
        printf("state|%.*s|%u|%04X|%04X|%u|%u\n", (int)id.size, id.data,
            (unsigned int)index, (unsigned int)state.validity, (unsigned int)state.flags,
            (unsigned int)state.control_kind, (unsigned int)state.form_node);
    }
    printf("validation|patterns|15|0\n");
    printf("html5.0 pattern: 39 states, 15 invalid controls, bounded NFA and unsupported JS constructs: success\n");
    return 0;
}
