#include "../../support/render_test.h"

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    athena_html50_form_request_t request;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0) != 0u) return 1;
    if (athena_html50_form_encode_snapshot(&semantic, &config, 0u, 0, 0,
        ATHENA_HTML20_FORM_METHOD_POST, 0, 0u, &request) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_html50_form_encode_submission(&semantic, &config, 0u, 0,
        ATHENA_HTML20_FORM_METHOD_POST, 0, 0u, &request) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_html50_form_encode(&semantic, &config, 0u, ATHENA_HTML20_FORM_METHOD_POST,
        0, 0u, &request) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) != ATHENA_STATUS_SUCCESS || package.read_calls != 2u) return 1;
    if (athena_semantic_open(&package, &semantic) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_config_validate(&config) != ATHENA_STATUS_NOT_COMPILED) return 1;
    return 0;
}
