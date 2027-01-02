#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_TRANSITIONS1_ENABLED
#error "This test requires ATHENA_TRANSITIONS1_ENABLED=0"
#endif

int main(void)
{
    athena_transition_t transition;
    athena_transition_event_t event;
    athena_transition_variant_t variant;
    athena_transition_sample_t sample;
    athena_animation_playback_t playback = athena_animation_playback_create();
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (athena_transition_at(0, 0u, 0, &transition) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transition(0, 0u, 0, &transition) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transition_event_at(0, 0u, 0, &event) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transition_resolve(0, 0, 0u, 0u, &sample) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transition_sample(0, 0u, 0u, 0, &sample) != ATHENA_STATUS_NOT_COMPILED ||
        athena_transition_variant_at(0, 0u, 0, &variant) != ATHENA_STATUS_NOT_COMPILED ||
        athena_paint_open_transition(0, 0, &playback, 0, 0) != ATHENA_STATUS_NOT_COMPILED ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TRANSITIONS_1) != 0u ||
        athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_TRANSITIONS_1, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_feature_extension_validate(&extension) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("Transitions disabled: C99 lookups, resolver and extension return NOT_COMPILED: success\n");
    return 0;
}
