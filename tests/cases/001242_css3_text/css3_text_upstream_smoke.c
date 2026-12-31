#include "../../support/render_test.h"

#define UPSTREAM_TEXT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 text upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static uint16_t upstream_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t upstream_owner(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, uint16_t text_index)
{
    athena_layout_text_t text;
    athena_dom_node_t node;
    if (!athena_layout_text(layout, text_index, &text) ||
        !athena_dom_node(semantic, text.node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static void upstream_glyph(const athena_paint_frame_t* frame, uint16_t index,
    athena_layout_glyph_t* glyph)
{
    memcpy(glyph, frame->layout.glyphs.data + (size_t)index * sizeof(*glyph), sizeof(*glyph));
}

static uint16_t upstream_open(const char* path, uint8_t* bytes, uint32_t capacity,
    athena_package_t* package, athena_semantic_image_t* semantic, athena_paint_frame_t* frame,
    athena_test_render_io_t* io)
{
    if (athena_test_render_open(path, bytes, capacity, package, frame, io) != ATHENA_STATUS_SUCCESS)
        return 0u;
    if (package->read_calls != 2u || io->read_calls != 2u ||
        athena_semantic_open(package, semantic) != ATHENA_STATUS_SUCCESS) return 0u;
    return frame->layout.glyphs.count;
}

static int upstream_tab(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    const uint16_t count = upstream_open(path, bytes, (uint32_t)sizeof(bytes), &package,
        &semantic, &frame, &io);
    uint16_t found = 0u;
    UPSTREAM_TEXT_CHECK(count != 0u);
    for (uint16_t index = 0u; index < count; ++index)
    {
        athena_layout_glyph_t tab;
        upstream_glyph(&frame, index, &tab);
        if (tab.codepoint != 0x09u) continue;
        ++found;
        UPSTREAM_TEXT_CHECK(index + 4u < count);
        for (uint16_t offset = 0u; offset < 4u; ++offset)
        {
            athena_layout_glyph_t space;
            upstream_glyph(&frame, (uint16_t)(index + 1u + offset), &space);
            UPSTREAM_TEXT_CHECK(space.codepoint == 0x20u && space.x == tab.x + (float)offset * 8.0f &&
                space.y == tab.y);
        }
        {
            athena_layout_text_t text;
            athena_css3_text_t record;
            UPSTREAM_TEXT_CHECK(athena_layout_text(&frame.layout, tab.text_index, &text));
            UPSTREAM_TEXT_CHECK(athena_css3_text(&semantic,
                upstream_owner(&semantic, &frame.layout, tab.text_index), 0, &record) == ATHENA_STATUS_SUCCESS);
            UPSTREAM_TEXT_CHECK(record.tab_kind == ATHENA_CSS3_TAB_NUMBER && record.tab_value == 4.0f);
        }
    }
    UPSTREAM_TEXT_CHECK(found == 1u);
    return 0;
}

static int upstream_nowrap(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    const uint16_t count = upstream_open(path, bytes, (uint32_t)sizeof(bytes), &package,
        &semantic, &frame, &io);
    const uint16_t reference = upstream_id(&semantic, "ref");
    const uint16_t nowrap = upstream_id(&semantic, "test");
    uint16_t seen = 0u;
    UPSTREAM_TEXT_CHECK(reference != ATHENA_INVALID_ID16 && nowrap != ATHENA_INVALID_ID16);
    for (uint16_t index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        const uint16_t owner = upstream_owner(&semantic, &frame.layout, index);
        if (owner != reference && owner != nowrap) continue;
        UPSTREAM_TEXT_CHECK(athena_layout_text(&frame.layout, index, &text) && text.glyph_count == 40u);
        for (uint16_t offset = 0u; offset < text.glyph_count; ++offset)
        {
            athena_layout_glyph_t glyph;
            upstream_glyph(&frame, (uint16_t)(text.first_glyph + offset), &glyph);
            if (owner == nowrap)
            {
                UPSTREAM_TEXT_CHECK((glyph.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) == 0u && glyph.y == text.y);
            }
            else if (offset == 25u)
            {
                if ((glyph.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) == 0u ||
                    glyph.y != text.y + 16.0f)
                {
                    printf("nowrap reference mismatch: flags=%u glyph-y=%f text-y=%f\n",
                        (unsigned int)glyph.flags, (double)glyph.y, (double)text.y);
                    return 1;
                }
            }
        }
        ++seen;
    }
    UPSTREAM_TEXT_CHECK(seen == 2u && count > 0u);
    return 0;
}

static int upstream_inline(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    UPSTREAM_TEXT_CHECK(upstream_open(path, bytes, (uint32_t)sizeof(bytes), &package,
        &semantic, &frame, &io) != 0u);
    float first_x[3] = {0.0f, 0.0f, 0.0f};
    float first_y[3] = {0.0f, 0.0f, 0.0f};
    uint16_t counts[3] = {0u, 0u, 0u};
    for (uint16_t index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        UPSTREAM_TEXT_CHECK(athena_layout_text(&frame.layout, index, &text));
        if (text.glyph_count != 10u && text.glyph_count != 6u && text.glyph_count != 4u) continue;
        uint16_t slot = text.glyph_count == 10u ? 0u : text.glyph_count == 6u ? 1u : 2u;
        if (counts[slot] != 0u) continue;
        athena_layout_glyph_t glyph;
        upstream_glyph(&frame, text.first_glyph, &glyph);
        if (glyph.codepoint != 0x62u) continue;
        counts[slot] = text.glyph_count;
        first_x[slot] = glyph.x;
        first_y[slot] = glyph.y;
        for (uint16_t offset = 0u; offset < text.glyph_count; ++offset)
        {
            upstream_glyph(&frame, (uint16_t)(text.first_glyph + offset), &glyph);
            const uint16_t line = slot == 0u && offset >= 6u ? 1u : 0u;
            const uint16_t column = slot == 0u && offset >= 6u ? (uint16_t)(offset - 6u) : offset;
            if (glyph.codepoint != 0x62u || glyph.x != first_x[slot] + (float)column * 8.0f ||
                glyph.y != first_y[slot] + (float)line * 16.0f)
            {
                printf("inline mismatch: slot=%u offset=%u cp=%u x=%f y=%f base-x=%f base-y=%f\n",
                    (unsigned int)slot, (unsigned int)offset, (unsigned int)glyph.codepoint,
                    (double)glyph.x, (double)glyph.y, (double)first_x[slot], (double)first_y[slot]);
                return 1;
            }
        }
    }
    UPSTREAM_TEXT_CHECK(counts[0] == 10u && counts[1] == 6u && counts[2] == 4u &&
        first_x[0] == first_x[1] && first_x[0] == first_x[2] &&
        first_y[2] == first_y[1] + 16.0f);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    if (upstream_tab(argv[1]) != 0 || upstream_nowrap(argv[2]) != 0 || upstream_inline(argv[3]) != 0)
        return 1;
    printf("CSS3 text upstream: tab-size, nowrap overflow and inline break-all: success\n");
    return 0;
}
