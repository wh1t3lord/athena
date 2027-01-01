#include "../../../athena.h"
#include <stdio.h>

int main(void)
{
    athena_semantic_image_t image;
    athena_css3_logical_keyword_t record;
    memset(&image, 0, sizeof(image));
    if (athena_css3_logical_keyword_at(&image, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_logical_keyword(&image, 0u, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    printf("CSS3 logical keywords: compile-disabled feature 109 returns NOT_COMPILED: success\n");
    return 0;
}
