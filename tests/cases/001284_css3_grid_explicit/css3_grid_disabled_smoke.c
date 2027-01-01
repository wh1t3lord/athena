#include "../../support/render_test.h"
#include <stdio.h>

#if ATHENA_GRID1_ENABLED
#error "This test requires ATHENA_GRID1_ENABLED=0"
#endif

int main(void)
{
    athena_css3_grid_container_t container;
    athena_css3_grid_track_t track;
    athena_css3_grid_item_t item;
    athena_css3_grid_alignment_t alignment;
    athena_css3_grid_item_alignment_t item_alignment;
    if (athena_css3_grid_container_at(0, 0u, 0, &container) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_container(0, 0u, 0, &container) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_track_at(0, 0u, 0, &track) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_track(0, 0u, 0u, 0u, 0, &track) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_item_at(0, 0u, 0, &item) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_item(0, 0u, 0, &item) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_alignment_at(0, 0u, 0, &alignment) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_alignment(0, 0u, 0, &alignment) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_item_alignment_at(0, 0u, 0, &item_alignment) != ATHENA_STATUS_NOT_COMPILED ||
        athena_css3_grid_item_alignment(0, 0u, 0, &item_alignment) != ATHENA_STATUS_NOT_COMPILED) return 1;
    printf("CSS Grid disabled: all C99 lookups return NOT_COMPILED: success\n");
    return 0;
}
