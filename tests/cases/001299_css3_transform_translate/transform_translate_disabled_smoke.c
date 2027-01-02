#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_TRANSFORMS1_ENABLED
#error "This test requires ATHENA_TRANSFORMS1_ENABLED=0"
#endif

int main(void)
{
    athena_transform_2d_t record;
    athena_transform_2d_world_t world;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_transform_2d_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transform_2d(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transform_2d_world_at(0, 0u, 0, &world) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transform_2d_world(0, 0u, 0, &world) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TRANSFORMS_1) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_TRANSFORMS_1, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Transforms 2D disabled: C99 lookups and extension return NOT_COMPILED: success\n");
    return 0;
}
