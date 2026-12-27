#include "../../support/render_test.h"

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image;
    athena_feature_set_t features = athena_get_compiled_features();
    athena_config_t config = athena_config_create();
    athena_html20_form_request_t request;
    athena_text_view_t language;
    char output[16];
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_XHTML) != 0u) return 1;
    if (athena_config_set_feature(&config, ATHENA_FEATURE_XHTML, 1u) != ATHENA_STATUS_SUCCESS ||
        athena_config_validate(&config) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes), &package, &frame, &io) !=
        ATHENA_STATUS_SUCCESS || package.read_calls != 2u) return 1;
    if (athena_semantic_open(&package, &image) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_dom_language(&image, 1u, &language) != ATHENA_STATUS_NOT_COMPILED) return 1;
    memset(&request, 0, sizeof(request));
    return athena_html20_form_encode(&image, 0u, ATHENA_HTML20_FORM_METHOD_GET,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_NOT_COMPILED ? 0 : 1;
}
