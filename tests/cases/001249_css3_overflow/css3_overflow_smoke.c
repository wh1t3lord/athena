#include "../../../athena.h"
#include <stdio.h>
#include <string.h>

#define OVERFLOW_CHECK(expression) \
    if (!(expression)) { printf("CSS3 overflow check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_overflow_t) == 14u,
    "Overflow3 record size must remain 14 bytes");

static int overflow_close(float left, float right)
{
    const float delta = left > right ? left - right : right - left;
    return delta < 0.0001f;
}

static int overflow_rect(const float actual[4], float x, float y, float width, float height)
{
    return overflow_close(actual[0], x) && overflow_close(actual[1], y) &&
        overflow_close(actual[2], width) && overflow_close(actual[3], height);
}

int main(void)
{
    const float border[4] = {10.0f, 20.0f, 120.0f, 140.0f};
    const float padding[4] = {20.0f, 30.0f, 100.0f, 120.0f};
    const float content[4] = {30.0f, 40.0f, 80.0f, 100.0f};
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_overflow_t record;
    athena_css3_overflow_t query;
    athena_feature_extension_t extension;
    float clip[4];
    float x = 0.0f, y = 0.0f;
    uint8_t axes = 0u;
    OVERFLOW_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_OVERFLOW_3));
    memset(&record, 0, sizeof(record));
    record.overflow_x = ATHENA_CSS3_OVERFLOW_CLIP;
    record.overflow_y = ATHENA_CSS3_OVERFLOW_CLIP;
    record.clip_origin = ATHENA_CSS3_OVERFLOW_ORIGIN_BORDER_BOX;
    record.flags = ATHENA_CSS3_OVERFLOW_SCROLL_SMOOTH | ATHENA_CSS3_OVERFLOW_GUTTER_STABLE |
        ATHENA_CSS3_OVERFLOW_GUTTER_BOTH_EDGES;
    record.clip_margin_q4 = 80;
    record.text_overflow_end = ATHENA_CSS3_TEXT_OVERFLOW_ELLIPSIS;
    OVERFLOW_CHECK(athena_css3_overflow_clip(&record, border, padding, content, &axes, clip) ==
        ATHENA_STATUS_SUCCESS && axes == ATHENA_CSS3_OVERFLOW_CLIP_BOTH &&
        overflow_rect(clip, 5.0f, 15.0f, 130.0f, 150.0f));
    OVERFLOW_CHECK(athena_css3_overflow_scroll(&record, 240.0f, 300.0f, 100.0f, 80.0f,
        -10.0f, 300.0f, &x, &y) == ATHENA_STATUS_SUCCESS && overflow_close(x, 0.0f) &&
        overflow_close(y, 0.0f));
    record.overflow_y = ATHENA_CSS3_OVERFLOW_HIDDEN;
    record.clip_margin_q4 = -80;
    OVERFLOW_CHECK(athena_css3_overflow_clip(&record, border, padding, content, &axes, clip) ==
        ATHENA_STATUS_SUCCESS && axes == ATHENA_CSS3_OVERFLOW_CLIP_BOTH &&
        overflow_rect(clip, 20.0f, 30.0f, 100.0f, 120.0f));
    OVERFLOW_CHECK(athena_css3_overflow_scroll(&record, 240.0f, 300.0f, 100.0f, 80.0f,
        -10.0f, 300.0f, &x, &y) == ATHENA_STATUS_SUCCESS && overflow_close(x, 0.0f) &&
        overflow_close(y, 220.0f));
    record.overflow_x = ATHENA_CSS3_OVERFLOW_AUTO;
    OVERFLOW_CHECK(athena_css3_overflow_scroll(&record, 240.0f, 300.0f, 100.0f, 80.0f,
        200.0f, 300.0f, &x, &y) == ATHENA_STATUS_SUCCESS && overflow_close(x, 140.0f) &&
        overflow_close(y, 220.0f));
    OVERFLOW_CHECK(athena_css3_overflow_scroll(&record, 50.0f, 300.0f, 100.0f, 80.0f,
        200.0f, 300.0f, &x, &y) == ATHENA_STATUS_SUCCESS && overflow_close(x, 0.0f) &&
        overflow_close(y, 220.0f));
    record.overflow_x = ATHENA_CSS3_OVERFLOW_VISIBLE;
    record.overflow_y = ATHENA_CSS3_OVERFLOW_VISIBLE;
    record.clip_origin = ATHENA_CSS3_OVERFLOW_ORIGIN_PADDING_BOX;
    record.clip_margin_q4 = 80;
    OVERFLOW_CHECK(athena_css3_overflow_clip(&record, border, padding, content, &axes, clip) ==
        ATHENA_STATUS_SUCCESS && axes == 0u && overflow_rect(clip, 15.0f, 25.0f, 110.0f, 130.0f));
    record.clip_origin = ATHENA_CSS3_OVERFLOW_ORIGIN_CONTENT_BOX;
    OVERFLOW_CHECK(athena_css3_overflow_clip(&record, border, padding, content, &axes, clip) ==
        ATHENA_STATUS_SUCCESS && overflow_rect(clip, 25.0f, 35.0f, 90.0f, 110.0f));
    record.flags = ATHENA_CSS3_OVERFLOW_GUTTER_BOTH_EDGES;
    OVERFLOW_CHECK(athena_css3_overflow_clip(&record, border, padding, content, &axes, clip) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    record.flags = ATHENA_CSS3_OVERFLOW_SCROLL_SMOOTH;
    record.reserved = 1u;
    OVERFLOW_CHECK(athena_css3_overflow_scroll(&record, 1.0f, 1.0f, 1.0f, 1.0f,
        0.0f, 0.0f, &x, &y) == ATHENA_STATUS_INVALID_ARGUMENT);
    extension = athena_feature_extension_create();
    OVERFLOW_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_OVERFLOW_3, 0u) ==
        ATHENA_STATUS_SUCCESS);
    OVERFLOW_CHECK(athena_css3_overflow_at(0, 0u, &extension, &query) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    OVERFLOW_CHECK(athena_css3_overflow(0, 0u, &extension, &query) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 overflow: compact records, clip origins, axes and bounded scrolling: success\n");
    return 0;
}
