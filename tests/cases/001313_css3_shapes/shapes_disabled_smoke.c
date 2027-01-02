#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_SHAPES1_ENABLED
#error "This test requires ATHENA_SHAPES1_ENABLED=0"
#endif

int main(void)
{
    athena_shape_t record;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_shape_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_shape(0, 0u, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SHAPES_1) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_SHAPES_1, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Shapes disabled: C99 lookups and extension return NOT_COMPILED: success\n");
    return 0;
}
