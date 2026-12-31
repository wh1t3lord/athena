#include "../../../athena.h"
#include <stdio.h>
#include <string.h>

#define DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Lists disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(void)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_counter_style_t style;
    const athena_css3_counter_symbol_t* symbols = 0;
    athena_css3_counter_symbol_t symbol;
    char output[8];
    uint16_t count = 0u;
    uint16_t size = 0u;
    athena_text_view_t affix;
    DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_LISTS_3));
    memset(&style, 0, sizeof(style));
    DISABLED_CHECK(athena_css3_counter_predefined(athena_text_view_from_z("decimal"),
        &style, &symbols, &count) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_counter_style(0, athena_text_view_from_z("decimal"), 0,
        &style, &symbols, &count) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_counter_style_at(0, 0u, 0, &style, &symbols, &count) ==
        ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_counter_symbol_at(0, &style, symbols, 0u, 0u, &symbol) ==
        ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_counter_affix(0, &style,
        ATHENA_CSS3_COUNTER_AFFIX_SUFFIX, &affix) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_counter_format(0, &style, symbols, 0u, 0, output,
        (uint16_t)sizeof(output), &size) == ATHENA_STATUS_NOT_COMPILED);
    printf("CSS3 lists: compile-disabled feature 105 returns NOT_COMPILED: success\n");
    return 0;
}
