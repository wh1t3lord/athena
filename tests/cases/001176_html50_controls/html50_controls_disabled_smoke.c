#include "../../support/render_test.h"

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_layout_image_t layout;
    athena_config_t config = athena_config_create();
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0_CONTROLS) != 0u) return 1;
    if (athena_html50_controls_open(&package, &config, &layout) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) != ATHENA_STATUS_UNSUPPORTED_FORMAT ||
        package.read_calls != 2u || io.read_calls != 2u) return 1;
    if (athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_CONTROLS, 1u) !=
        ATHENA_STATUS_SUCCESS || athena_config_validate(&config) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    return 0;
}
