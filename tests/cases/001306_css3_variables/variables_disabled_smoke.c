#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_VARIABLES1_ENABLED
#error "This test requires ATHENA_VARIABLES1_ENABLED=0"
#endif

int main(void)
{
    athena_variable_t record;
    athena_text_view_t name, fallback;
    uint8_t has_fallback = 0u;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_variable_parse(athena_text_view_make("var(--a)", 8u), &name, &fallback,
        &has_fallback) != ATHENA_STATUS_NOT_COMPILED ||
        athena_variable_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_variable(0, 0u, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_variable_use_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_VARIABLES_1) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_VARIABLES_1, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Variables disabled: parser and C99 lookups return NOT_COMPILED: success\n");
    return 0;
}
