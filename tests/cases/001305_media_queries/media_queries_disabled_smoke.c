#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_MEDIAQUERIES3_ENABLED
#error "This test requires ATHENA_MEDIAQUERIES3_ENABLED=0"
#endif

int main(void)
{
    athena_media_query_t record;
    athena_media_variant_t variant;
    athena_paint_frame_t frame;
    athena_media_environment_t environment = {640u, 480u, 256u, ATHENA_MEDIA_TYPE_SCREEN};
    uint8_t matches = 0u;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_media_query_matches(&record, &environment, &matches) != ATHENA_STATUS_NOT_COMPILED ||
        athena_media_query_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_media_query_evaluate(0, 0u, &environment, 0, &matches) != ATHENA_STATUS_NOT_COMPILED ||
        athena_media_variant_at(0, 0u, 0, &variant) != ATHENA_STATUS_NOT_COMPILED ||
        athena_paint_open_media(0, 0, &environment, 0, &frame) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_MEDIA_QUERIES_3) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_MEDIA_QUERIES_3, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Media Queries disabled: C99 lookup/evaluator and extension return NOT_COMPILED: success\n");
    return 0;
}
