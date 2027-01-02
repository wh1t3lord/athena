#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_ANIMATIONS1_ENABLED
#error "This test requires ATHENA_ANIMATIONS1_ENABLED=0"
#endif
#if !ATHENA_TRANSITIONS1_ENABLED
#error "This test requires ATHENA_TRANSITIONS1_ENABLED=1"
#endif

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    uint16_t node;
    if (argc != 2) return 1;
    if (athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_ANIMATIONS_1) != 0u ||
        athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TRANSITIONS_1) == 0u ||
        athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes), &package, &frame, &io) !=
            ATHENA_STATUS_SUCCESS || athena_semantic_open(&package, &semantic) != ATHENA_STATUS_SUCCESS)
        return 1;
    for (node = 0u; node < semantic.nodes.count; ++node)
    {
        athena_transition_t transition;
        if (athena_transition(&semantic, node, 0, &transition) == ATHENA_STATUS_SUCCESS)
        {
            athena_transition_sample_t sample;
            if (athena_transition_sample(&semantic, node, 250u, 0, &sample) != ATHENA_STATUS_SUCCESS ||
                sample.rgba != 0x800080FFu) return 1;
            printf("Transitions without Animations1: independent resolver and package: success\n");
            return 0;
        }
    }
    return 1;
}
