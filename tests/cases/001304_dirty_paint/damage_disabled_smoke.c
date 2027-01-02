#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_DIRTY_PAINT_ENABLED
#error "This test requires ATHENA_DIRTY_PAINT_ENABLED=0"
#endif

int main(void)
{
    athena_damage_t damage;
    athena_damage_rect_t rect;
    athena_render_damage_stats_t stats;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_damage_compute(0, 0, &rect, 1u, 0, &damage) != ATHENA_STATUS_NOT_COMPILED ||
        athena_render_draw_damage(0, 0, 0, 0, &damage, &stats) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_DIRTY_PAINT) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_DIRTY_PAINT, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Dirty paint disabled: compute/draw and extension return NOT_COMPILED: success\n");
    return 0;
}
