#include "../../../athena.h"
#include <stdio.h>
#include <string.h>

#define DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Content3 disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(void)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_named_string_t named;
    athena_css3_content_t operation;
    athena_text_view_t text;
    DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CONTENT_3));
    memset(&named, 0, sizeof(named));
    memset(&operation, 0, sizeof(operation));
    DISABLED_CHECK(athena_css3_named_string_at(0, 0u, 0, &named) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_named_string(0, 0u, athena_text_view_from_z("heading"), 0,
        &named) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_named_string_text(0, &named, &text) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_content_at(0, 0u, 0, &operation) == ATHENA_STATUS_NOT_COMPILED);
    printf("CSS3 content: compile-disabled feature 106 returns NOT_COMPILED: success\n");
    return 0;
}
