#include "../../../athena.h"
#include <stdio.h>
#include <string.h>

#define DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Writing3 disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(void)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_writing_mode_t record;
    DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_WRITING_3));
    memset(&record, 0, sizeof(record));
    DISABLED_CHECK(athena_css3_writing_mode_at(0, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_writing_mode(0, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    printf("CSS3 writing: compile-disabled feature 107 returns NOT_COMPILED: success\n");
    return 0;
}
