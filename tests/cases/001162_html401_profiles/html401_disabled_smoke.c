#include "athena.h"
#include <string.h>

int main(void)
{
    const athena_feature_set_t features = athena_get_compiled_features();
    athena_semantic_image_t image;
    athena_html20_form_request_t request;
    char output[16];
    memset(&image, 0, sizeof(image));
    memset(&request, 0, sizeof(request));
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_4_01) != 0u) return 1;
    return athena_html20_form_encode(&image, 0u, ATHENA_HTML20_FORM_METHOD_GET,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_NOT_COMPILED ? 0 : 1;
}
