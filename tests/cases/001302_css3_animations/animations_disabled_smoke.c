#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_ANIMATIONS1_ENABLED
#error "This test requires ATHENA_ANIMATIONS1_ENABLED=0"
#endif

int main(void)
{
    athena_animation_t animation;
    athena_animation_keyframe_t keyframe;
    athena_animation_variant_t variant;
    athena_animation_sample_t sample;
    athena_animation_playback_t playback = athena_animation_playback_create();
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_animation_at(0, 0u, 0, &animation) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation(0, 0u, 0, &animation) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_keyframe_at(0, 0u, 0, &keyframe) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_resolve(0, 0, 0u, 0u, &sample) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_sample(0, 0u, 0u, 0, &sample) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_variant_at(0, 0u, 0, &variant) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_playback_set_time(&playback, 0u) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_playback_advance(&playback, 1u) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_playback_set_running(&playback, 0u) != ATHENA_STATUS_NOT_COMPILED ||
        athena_animation_playback_set_enabled(&playback, 0u) != ATHENA_STATUS_NOT_COMPILED ||
        athena_paint_open_animation(0, 0, &playback, 0, 0) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_ANIMATIONS_1) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_ANIMATIONS_1, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Animations disabled: C99 lookups, playback and extension return NOT_COMPILED: success\n");
    return 0;
}
