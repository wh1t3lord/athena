#include "../../support/render_test.h"
#include <math.h>
#include <stdio.h>

#define FLEX_CHECK(expression) \
    if (!(expression)) { printf("CSS3 flex writing check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLEX_PACKAGE_CAPACITY 131072u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t flex_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_box(const athena_layout_image_t* layout, const athena_semantic_image_t* semantic,
    const char* id, float x, float y, float width, float height)
{
    athena_layout_box_t box;
    const uint16_t node = flex_node(semantic, id);
    uint16_t index;
    FLEX_CHECK(node != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, &box) != 0u && box.node_index == node)
        {
            FLEX_CHECK(fabsf(box.x - x) <= 0.0001f && fabsf(box.y - y) <= 0.0001f &&
                fabsf(box.width - width) <= 0.0001f && fabsf(box.height - height) <= 0.0001f);
            return 0;
        }
    return 1;
}

int main(int argc, char** argv)
{
    struct expected_box { const char* id; float x, y, width, height; };
    const struct expected_box expected[] = {
        {"rtl-row",0,0,200,50}, {"rtl-a",180,0,20,20}, {"rtl-b",150,0,30,20}, {"rtl-c",110,0,40,20},
        {"rtl-row-reverse",220,0,200,50}, {"rtl-reverse-a",220,0,20,20},
        {"rtl-reverse-b",240,0,30,20}, {"rtl-reverse-c",270,0,40,20},
        {"vertical-lr",0,80,180,100}, {"vlr-a",0,80,20,10}, {"vlr-b",0,90,30,20}, {"vlr-c",0,110,40,30},
        {"vertical-rl",140,80,180,100}, {"vrl-a",300,80,20,10}, {"vrl-b",290,90,30,20}, {"vrl-c",280,110,40,30},
        {"vertical-rtl-row",280,80,180,100}, {"vrtl-a",280,170,20,10},
        {"vrtl-b",280,150,30,20}, {"vrtl-c",280,120,40,30},
        {"vertical-rtl-row-reverse",420,80,180,100}, {"vrtl-reverse-a",420,80,20,10},
        {"vrtl-reverse-b",420,90,30,20}, {"vrtl-reverse-c",420,110,40,30},
        {"vertical-column",0,320,100,80}, {"vcol-a",0,320,20,10},
        {"vcol-b",20,320,30,20}, {"vcol-c",50,320,40,30},
        {"vertical-column-reverse",120,320,100,80}, {"vcol-reverse-a",200,320,20,10},
        {"vcol-reverse-b",170,320,30,20}, {"vcol-reverse-c",130,320,40,30},
        {"baseline",440,0,180,50}, {"baseline-small",440,8,20,10}, {"baseline-large",460,0,20,20},
        {"text-row",240,50,80,16}, {"text-row-a",240,50,32,16}, {"text-row-b",272,50,48,16},
        {"text-column",420,50,64,32}, {"text-column-a",420,50,64,16}, {"text-column-b",420,66,64,16},
        {"vertical-text",540,80,100,50}, {"vertical-text-a",540,80,100,16},
        {"intrinsic-container",300,320,80,16}, {"intrinsic-a",300,320,32,16}, {"intrinsic-b",332,320,48,16}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[FLEX_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    if (argc != 3) return 1;
    FLEX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    FLEX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t containers, items;
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1, &containers) != 0u);
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FLEX_ITEM_1, &items) != 0u);
        FLEX_CHECK(containers.count == 13u && containers.stride == 12u &&
            items.count == 33u && items.stride == 18u);
        for (index = 0u; index < items.count; ++index)
        {
            athena_css3_flex_item_t current, previous;
            FLEX_CHECK(athena_css3_flex_item_at(&semantic, index, 0, &current) == ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                FLEX_CHECK(athena_css3_flex_item_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS && previous.node_index < current.node_index);
            }
        }
    }
    for (index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        FLEX_CHECK(check_box(&frame.layout, &semantic, expected[index].id, expected[index].x,
            expected[index].y, expected[index].width, expected[index].height) == 0);
    {
        athena_css3_writing_mode_t writing;
        athena_css3_flex_container_t container;
        FLEX_CHECK(athena_css3_writing_mode(&semantic, flex_node(&semantic, "vertical-lr"), 0,
            &writing) == ATHENA_STATUS_SUCCESS && writing.writing_mode == ATHENA_CSS3_WRITING_VERTICAL_LR &&
            writing.direction == ATHENA_CSS2_DIRECTION_LTR);
        FLEX_CHECK(athena_css3_writing_mode(&semantic, flex_node(&semantic, "vertical-rtl-row"), 0,
            &writing) == ATHENA_STATUS_SUCCESS && writing.writing_mode == ATHENA_CSS3_WRITING_VERTICAL_LR &&
            writing.direction == ATHENA_CSS2_DIRECTION_RTL);
        FLEX_CHECK(athena_css3_flex_container(&semantic, flex_node(&semantic, "vertical-rl"), 0,
            &container) == ATHENA_STATUS_SUCCESS && container.direction == ATHENA_CSS3_FLEX_DIRECTION_ROW);
    }
    FLEX_CHECK(frame.layout.texts.count == 9u && frame.layout.glyphs.count == 20u);
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        athena_dom_node_t text_node;
        uint16_t glyph;
        FLEX_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
        FLEX_CHECK(athena_dom_node(&semantic, text.node_index, &text_node) != 0u);
        if (text_node.parent == flex_node(&semantic, "vertical-text-a"))
        {
            FLEX_CHECK(text.reserved == (uint16_t)(text.font_size * 16u));
        }
        else
        {
            FLEX_CHECK(text.reserved == (uint16_t)(text.glyph_count * text.font_size * 16u));
        }
        for (glyph = 0u; glyph < text.glyph_count; ++glyph)
        {
            athena_package_section_view_t glyphs;
            const athena_layout_glyph_t* current;
            FLEX_CHECK(athena_layout_glyphs(&frame.layout, index, &glyphs) == ATHENA_STATUS_SUCCESS);
            current = (const athena_layout_glyph_t*)(glyphs.data + (size_t)glyph * sizeof(*current));
            if (text_node.parent == flex_node(&semantic, "vertical-text-a"))
            {
                FLEX_CHECK((current->flags & (ATHENA_LAYOUT_GLYPH_VERTICAL | ATHENA_LAYOUT_GLYPH_SIDEWAYS)) ==
                    (ATHENA_LAYOUT_GLYPH_VERTICAL | ATHENA_LAYOUT_GLYPH_SIDEWAYS));
                if (glyph == 1u)
                {
                    FLEX_CHECK((current->flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) != 0u);
                }
            }
        }
    }
    {
        athena_feature_extension_t disabled = athena_feature_extension_create();
        athena_css3_flex_item_t item;
        FLEX_CHECK(athena_feature_extension_set_feature(&disabled, ATHENA_FEATURE_FLEXBOX_1, 0u) ==
            ATHENA_STATUS_SUCCESS);
        FLEX_CHECK(athena_css3_flex_item_at(&semantic, 0u, &disabled, &item) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_layout_image_t layout;
        uint16_t required, optional;
        uint8_t* feature_bytes;
        const uint16_t word = (ATHENA_FEATURE_FLEXBOX_1 - ATHENA_FEATURE_EXTENSION_BASE) /
            ATHENA_FEATURE_BITS_PER_WORD;
        const uint16_t mask = (uint16_t)(1u << ((ATHENA_FEATURE_FLEXBOX_1 -
            ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
        FLEX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FEATURE_EXTENSIONS, &section) != 0u);
        feature_bytes = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&required, feature_bytes + word * 2u, sizeof(required));
        memcpy(&optional, feature_bytes + (word + ATHENA_FEATURE_EXTENSION_WORD_COUNT) * 2u,
            sizeof(optional));
        required = (uint16_t)(required & (uint16_t)~mask);
        optional = (uint16_t)(optional & (uint16_t)~mask);
        memcpy(feature_bytes + word * 2u, &required, sizeof(required));
        memcpy(feature_bytes + (word + ATHENA_FEATURE_EXTENSION_WORD_COUNT) * 2u,
            &optional, sizeof(optional));
        FLEX_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        required = (uint16_t)(required | mask);
        memcpy(feature_bytes + word * 2u, &required, sizeof(required));
        FLEX_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLEX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    FLEX_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        FLEX_CHECK(output != 0);
        FLEX_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        FLEX_CHECK(fclose(output) == 0);
    }
    FLEX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FLEX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 flex writing: 13 containers, 33 items, 46 DOMRects and Ahem text sizing: success\n");
    return 0;
}
