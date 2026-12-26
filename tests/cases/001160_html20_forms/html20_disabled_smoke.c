#include "athena.h"
#include <string.h>

int main(void)
{
    athena_semantic_image_t image;
    athena_html20_form_request_t request;
    char output[16];
    memset(&image, 0, sizeof(image));
    memset(&request, 0, sizeof(request));
    return athena_html20_form_encode(&image, 0u, ATHENA_HTML20_FORM_METHOD_GET,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_NOT_COMPILED ? 0 : 1;
}
