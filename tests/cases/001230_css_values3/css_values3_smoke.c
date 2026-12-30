#include "../../support/render_test.h"

#define VALUE_CHECK(expression) \
    if (!(expression)) { printf("CSS Values check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define VALUE_HELPER_CHECK(expression) \
    if (!(expression)) { printf("CSS Values helper check failed at line %d\n", __LINE__); return 0; } \
    else ((void)0)

static int value_eval(const char* text, uint8_t kind, uint8_t unit, float expected)
{
    athena_css_value_t values[32];
    athena_css_value_t result;
    athena_css_value_context_t context = athena_css_value_context_create();
    uint16_t count = 0u;
    VALUE_HELPER_CHECK(athena_css_value_parse(athena_text_view_from_z(text), 0,
        values, 32u, &count) == ATHENA_STATUS_SUCCESS);
    VALUE_HELPER_CHECK(athena_css_value_evaluate(values, count, &context, &result) == ATHENA_STATUS_SUCCESS);
    VALUE_HELPER_CHECK(result.kind == kind && result.unit == unit &&
        fabs(result.number - expected) <= 0.0002);
    return 1;
}

static int value_keyword(const char* text, uint8_t kind)
{
    athena_css_value_t values[2];
    uint16_t count = 0u;
    VALUE_HELPER_CHECK(athena_css_value_parse(athena_text_view_from_z(text), 0,
        values, 2u, &count) == ATHENA_STATUS_SUCCESS);
    VALUE_HELPER_CHECK(count == 1u && values[0].kind == kind && values[0].number == 0.0f);
    return 1;
}

static int value_invalid(const char* text)
{
    athena_css_value_t values[16];
    athena_css_value_t result;
    athena_css_value_context_t context = athena_css_value_context_create();
    uint16_t count = 0u;
    const athena_status_t parsed = athena_css_value_parse(athena_text_view_from_z(text), 0,
        values, 16u, &count);
    if (parsed != ATHENA_STATUS_SUCCESS) return 1;
    VALUE_HELPER_CHECK(athena_css_value_evaluate(values, count, &context, &result) != ATHENA_STATUS_SUCCESS);
    return 1;
}

static int value_standalone(void)
{
    VALUE_HELPER_CHECK(value_eval("2px", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 2.0f));
    VALUE_HELPER_CHECK(value_eval("2em", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 32.0f));
    VALUE_HELPER_CHECK(value_eval("2ex", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 16.0f));
    VALUE_HELPER_CHECK(value_eval("2ch", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 16.0f));
    VALUE_HELPER_CHECK(value_eval("2rem", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 32.0f));
    VALUE_HELPER_CHECK(value_eval("10vw", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 64.0f));
    VALUE_HELPER_CHECK(value_eval("10vh", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 48.0f));
    VALUE_HELPER_CHECK(value_eval("10vmin", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 48.0f));
    VALUE_HELPER_CHECK(value_eval("10vmax", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 64.0f));
    VALUE_HELPER_CHECK(value_eval("1cm", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 37.795276f));
    VALUE_HELPER_CHECK(value_eval("10mm", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 37.795276f));
    VALUE_HELPER_CHECK(value_eval("40q", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 37.795276f));
    VALUE_HELPER_CHECK(value_eval("1in", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 96.0f));
    VALUE_HELPER_CHECK(value_eval("72pt", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 96.0f));
    VALUE_HELPER_CHECK(value_eval("6pc", ATHENA_CSS_VALUE_LENGTH, ATHENA_CSS_VALUE_UNIT_PX, 96.0f));
    VALUE_HELPER_CHECK(value_eval("90deg", ATHENA_CSS_VALUE_ANGLE, ATHENA_CSS_VALUE_UNIT_DEG, 90.0f));
    VALUE_HELPER_CHECK(value_eval("100grad", ATHENA_CSS_VALUE_ANGLE, ATHENA_CSS_VALUE_UNIT_DEG, 90.0f));
    VALUE_HELPER_CHECK(value_eval("1rad", ATHENA_CSS_VALUE_ANGLE, ATHENA_CSS_VALUE_UNIT_DEG, 57.29578f));
    VALUE_HELPER_CHECK(value_eval("0.25turn", ATHENA_CSS_VALUE_ANGLE, ATHENA_CSS_VALUE_UNIT_DEG, 90.0f));
    VALUE_HELPER_CHECK(value_eval("2s", ATHENA_CSS_VALUE_TIME, ATHENA_CSS_VALUE_UNIT_MS, 2000.0f));
    VALUE_HELPER_CHECK(value_eval("2ms", ATHENA_CSS_VALUE_TIME, ATHENA_CSS_VALUE_UNIT_MS, 2.0f));
    VALUE_HELPER_CHECK(value_eval("2hz", ATHENA_CSS_VALUE_FREQUENCY, ATHENA_CSS_VALUE_UNIT_HZ, 2.0f));
    VALUE_HELPER_CHECK(value_eval("2khz", ATHENA_CSS_VALUE_FREQUENCY, ATHENA_CSS_VALUE_UNIT_HZ, 2000.0f));
    VALUE_HELPER_CHECK(value_eval("2dpi", ATHENA_CSS_VALUE_RESOLUTION, ATHENA_CSS_VALUE_UNIT_DPI, 2.0f));
    VALUE_HELPER_CHECK(value_eval("2dpcm", ATHENA_CSS_VALUE_RESOLUTION, ATHENA_CSS_VALUE_UNIT_DPI, 5.08f));
    VALUE_HELPER_CHECK(value_eval("2dppx", ATHENA_CSS_VALUE_RESOLUTION, ATHENA_CSS_VALUE_UNIT_DPI, 192.0f));
    VALUE_HELPER_CHECK(value_eval("50%", ATHENA_CSS_VALUE_PERCENTAGE, ATHENA_CSS_VALUE_UNIT_NONE, 50.0f));
    VALUE_HELPER_CHECK(value_keyword("initial", ATHENA_CSS_VALUE_KEYWORD_INITIAL));
    VALUE_HELPER_CHECK(value_keyword("inherit", ATHENA_CSS_VALUE_KEYWORD_INHERIT));
    VALUE_HELPER_CHECK(value_keyword("unset", ATHENA_CSS_VALUE_KEYWORD_UNSET));
    VALUE_HELPER_CHECK(value_eval("calc(100px + 2em)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 132.0f));
    VALUE_HELPER_CHECK(value_eval("calc(100px - 2em)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 68.0f));
    VALUE_HELPER_CHECK(value_eval("calc(2 * 3px)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 6.0f));
    VALUE_HELPER_CHECK(value_eval("calc(2px * 3)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 6.0f));
    VALUE_HELPER_CHECK(value_eval("calc(100px / 4)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 25.0f));
    VALUE_HELPER_CHECK(value_eval("calc(100px + 2 * 3px)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 106.0f));
    VALUE_HELPER_CHECK(value_eval("calc((100px + 2em) / 2)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 66.0f));
    VALUE_HELPER_CHECK(value_eval("calc(90deg + 100grad)", ATHENA_CSS_VALUE_ANGLE,
        ATHENA_CSS_VALUE_UNIT_DEG, 180.0f));
    VALUE_HELPER_CHECK(value_eval("calc(1s + 500ms)", ATHENA_CSS_VALUE_TIME,
        ATHENA_CSS_VALUE_UNIT_MS, 1500.0f));
    VALUE_HELPER_CHECK(value_eval("calc(1khz + 500hz)", ATHENA_CSS_VALUE_FREQUENCY,
        ATHENA_CSS_VALUE_UNIT_HZ, 1500.0f));
    VALUE_HELPER_CHECK(value_eval("calc(96dpi + 1dpcm)", ATHENA_CSS_VALUE_RESOLUTION,
        ATHENA_CSS_VALUE_UNIT_DPI, 98.54f));
    VALUE_HELPER_CHECK(value_eval("calc(-2em)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, -32.0f));
    VALUE_HELPER_CHECK(value_eval("calc(+2em)", ATHENA_CSS_VALUE_LENGTH,
        ATHENA_CSS_VALUE_UNIT_PX, 32.0f));
    VALUE_HELPER_CHECK(value_eval("calc(50% * 2)", ATHENA_CSS_VALUE_PERCENTAGE,
        ATHENA_CSS_VALUE_UNIT_NONE, 100.0f));
    VALUE_HELPER_CHECK(value_invalid("calc(1px + 1deg)"));
    VALUE_HELPER_CHECK(value_invalid("calc(1px / 0)"));
    VALUE_HELPER_CHECK(value_invalid("calc(2px * 3em)"));
    VALUE_HELPER_CHECK(value_invalid("calc(100px + )"));
    VALUE_HELPER_CHECK(value_invalid("calc((100px)"));
    VALUE_HELPER_CHECK(value_invalid("1foo"));
    {
        athena_css_value_t values[4];
        uint16_t count = 0u;
        athena_feature_extension_t extension = athena_feature_extension_create();
        const athena_feature_set_t features = athena_get_compiled_feature_extensions();
        VALUE_HELPER_CHECK(athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_VALUES_3));
        VALUE_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_VALUES_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(athena_css_value_parse(athena_text_view_from_z("1px"), &extension,
            values, 4u, &count) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        VALUE_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_VALUES_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_SYNTAX_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(athena_css_value_parse(athena_text_view_from_z("1px"), &extension,
            values, 4u, &count) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    return 1;
}

typedef struct value_expected_t
{
    const char* name;
    uint8_t kind;
    uint8_t unit;
    float number;
} value_expected_t;

static const value_expected_t value_expected[] = {
    {"a", 2, 1, 2.0f}, {"b", 2, 1, 32.0f}, {"c", 2, 1, 16.0f},
    {"d", 2, 1, 16.0f}, {"e", 2, 1, 32.0f}, {"f", 2, 1, 64.0f},
    {"g", 2, 1, 48.0f}, {"h", 2, 1, 48.0f}, {"i", 2, 1, 64.0f},
    {"j", 2, 1, 37.795276f}, {"k", 2, 1, 37.795276f}, {"l", 2, 1, 37.795276f},
    {"m", 2, 1, 96.0f}, {"n", 2, 1, 96.0f}, {"o", 2, 1, 96.0f},
    {"p", 3, 16, 90.0f}, {"q", 3, 16, 90.0f}, {"r", 3, 16, 57.29578f},
    {"s", 3, 16, 90.0f}, {"t", 4, 21, 2000.0f}, {"u", 4, 21, 2.0f},
    {"v", 5, 22, 2.0f}, {"w", 5, 22, 2000.0f},
    {"x", 6, 24, 2.0f}, {"y", 6, 24, 5.08f}, {"z", 6, 24, 192.0f},
    {"kw-initial", 8, 0, 0.0f}, {"kw-inherit", 9, 0, 0.0f}, {"kw-unset", 10, 0, 0.0f},
    {"calc-width", 2, 1, 132.0f}, {"calc-angle", 3, 16, 180.0f},
    {"calc-time", 4, 21, 1500.0f}, {"calc-frequency", 5, 22, 1500.0f},
    {"calc-resolution", 6, 24, 98.54f}, {"calc-precedence", 2, 1, 106.0f},
    {"calc-percent", 11, 0, 100.0f}, {"calc-division", 2, 1, 66.0f},
    {"calc-unary", 2, 1, -32.0f}
};

static int value_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_css_value_context_t context = athena_css_value_context_create();
    VALUE_HELPER_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    VALUE_HELPER_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    VALUE_HELPER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (uint16_t expected = 0u; expected < sizeof(value_expected) / sizeof(value_expected[0]); ++expected)
    {
        uint16_t owner = ATHENA_INVALID_ID16;
        for (uint16_t index = 0u; index < semantic.declarations.count; ++index)
        {
            athena_css_declaration_t declaration;
            athena_text_view_t name;
            memcpy(&declaration, semantic.declarations.data + (size_t)index * sizeof(declaration),
                sizeof(declaration));
            if (athena_semantic_string(&semantic, declaration.property_name_id, &name) &&
                name.size == strlen(value_expected[expected].name) &&
                memcmp(name.data, value_expected[expected].name, name.size) == 0)
            {
                owner = index;
                break;
            }
        }
        VALUE_HELPER_CHECK(owner != ATHENA_INVALID_ID16);
        athena_package_section_view_t values;
        athena_css_value_t result;
        VALUE_HELPER_CHECK(athena_css_values(&semantic, owner, 0, &values) == ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(athena_css_value_evaluate((const athena_css_value_t*)values.data,
            values.count, &context, &result) == ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(result.kind == value_expected[expected].kind &&
            result.unit == value_expected[expected].unit &&
            fabs(result.number - value_expected[expected].number) <= 0.0002);
    }
    {
        uint16_t count = 0u;
        for (;; ++count)
        {
            athena_css_value_t value;
            const athena_status_t status = athena_css_value_at(&semantic, count, 0, &value);
            if (status == ATHENA_STATUS_INVALID_ARGUMENT) break;
            VALUE_HELPER_CHECK(status == ATHENA_STATUS_SUCCESS);
            VALUE_HELPER_CHECK(count < 65535u);
        }
        VALUE_HELPER_CHECK(count == 58u);
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_package_section_view_t values;
        athena_css_value_t value;
        VALUE_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_VALUES_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        VALUE_HELPER_CHECK(athena_css_values(&semantic, 0u, &extension, &values) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        VALUE_HELPER_CHECK(athena_css_value_at(&semantic, 0u, &extension, &value) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    return 1;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    VALUE_CHECK(value_standalone());
    VALUE_CHECK(value_package(argv[1]));
    printf("CSS Values 3: all unit classes, calc RPN and section 80: success\n");
    return 0;
}
