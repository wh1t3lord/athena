#include "../../../athena.h"
#include <stdio.h>

int main(void)
{
    athena_semantic_image_t image;
    athena_css3_flex_container_t record;
    memset(&image, 0, sizeof(image));
    if (athena_css3_flex_container_at(&image, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_flex_container(&image, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    printf("CSS3 flexbox: compile-disabled feature 110 returns NOT_COMPILED: success\n");
    return 0;
}
