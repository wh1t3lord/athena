#include "../../support/render_test.h"

#define ALIGN_CHECK(expression) \
    if (!(expression)) { printf("CSS1 align check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ALIGN_PACKAGE_CAPACITY 16384u

typedef struct align_case_t
{
    const char* id;
    uint16_t flags;
    uint16_t width;
    uint16_t first_count;
    uint16_t second_count;
    uint16_t runs;
} align_case_t;

static const align_case_t cases[] = {
    {"root", 0u, 0u, 5u, 0u, 3u},
    {"align-left", 0u, 96u, 5u, 0u, 3u},
    {"align-center", 1u, 96u, 5u, 0u, 3u},
    {"align-right", 2u, 96u, 5u, 0u, 3u},
    {"align-justify", 3u, 80u, 9u, 5u, 9u},
    {"align-justify-last", 3u, 96u, 5u, 0u, 3u},
    {"align-justify-no-space", 3u, 96u, 4u, 0u, 1u},
    {"align-parent", 1u, 96u, 5u, 0u, 3u},
    {"align-child-default", 1u, 96u, 5u, 0u, 3u},
    {"align-child-left", 0u, 96u, 5u, 0u, 3u},
    {"align-child-right", 2u, 96u, 5u, 0u, 3u},
    {"align-child-inherit", 1u, 96u, 5u, 0u, 3u},
    {"align-invalid", 1u, 96u, 5u, 0u, 3u},
    {"align-keyword-case", 3u, 80u, 9u, 5u, 9u}
};

static const uint32_t normal_input[] = {97u, 97u, 32u, 98u, 98u};
static const uint32_t justify_input[] = {
    97u, 97u, 32u, 98u, 98u, 32u, 99u, 99u, 32u, 101u, 101u, 32u, 102u, 102u
};
static const uint32_t no_space_input[] = {97u, 97u, 97u, 97u};

static uint16_t align_index(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) &&
            text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t align_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

static int align_visible(const athena_render_target_t* target, const athena_layout_glyph_t* glyph)
{
    const uint16_t left = (uint16_t)(glyph->x + 0.5f);
    const uint16_t top = (uint16_t)(glyph->y + 0.5f);
    uint16_t row;
    for (row = 0u; row < 14u; ++row)
    {
        uint16_t column;
        for (column = 0u; column < 10u; ++column)
        {
            const uint8_t* pixel = target->pixels + (size_t)(top + row) * target->stride_bytes +
                (size_t)(left + column) * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ALIGN_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_config_t session;
    const athena_feature_set_t features = athena_get_compiled_features();
    uint16_t visible = 0u;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    ALIGN_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_ALIGN) != 0u);
    ALIGN_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(semantic.nodes.count == 41u && frame.layout.texts.count == 52u &&
        frame.layout.glyphs.count == 87u && frame.commands.count == 52u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ALIGN_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ALIGN_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(stats.command_count == 52u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_text_align_t align;
        athena_layout_box_t box;
        const uint16_t node = align_index(&semantic, cases[index].id);
        const uint32_t* input = cases[index].flags == 3u && cases[index].second_count != 0u ?
            justify_input : cases[index].runs == 1u ? no_space_input : normal_input;
        uint16_t text_index;
        uint16_t runs = 0u;
        uint16_t position = 0u;
        float first_y = 0.0f;
        ALIGN_CHECK(node != ATHENA_INVALID_ID16 && align_box(&frame.layout, node, &box) != 0u);
        ALIGN_CHECK(cases[index].width == 0u || box.width == (float)cases[index].width);
        ALIGN_CHECK(athena_css1_text_align(&semantic, node, &align) == ATHENA_STATUS_SUCCESS);
        ALIGN_CHECK(align.node_index == node && align.flags == cases[index].flags &&
            align.reserved[0] == 0u && align.reserved[1] == 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t source;
            athena_package_section_view_t glyphs;
            athena_paint_command_t command;
            uint16_t glyph_index;
            ALIGN_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            ALIGN_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent != node) continue;
            if (runs >= cases[index].runs)
            {
                printf("%s: unexpected extra text run %u\n", cases[index].id,
                    (unsigned int)text_index);
                return 1;
            }
            ALIGN_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) ==
                ATHENA_STATUS_SUCCESS && glyphs.count == text.glyph_count);
            for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                const uint16_t line_position = position < cases[index].first_count ? position :
                    position - cases[index].first_count;
                float start = box.x;
                float shift = 0.0f;
                memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
                if (position == 0u) first_y = glyph.y;
                if (cases[index].flags == 1u)
                    start += (box.width - (float)(line_position < 5u ? 5u : 5u) * 8.0f) * 0.5f;
                else if (cases[index].flags == 2u)
                    start += box.width - 40.0f;
                else if (cases[index].flags == 3u && position < cases[index].first_count &&
                    cases[index].second_count != 0u)
                {
                    if (line_position >= 3u) shift += 8.0f;
                    if (line_position >= 6u) shift += 8.0f;
                }
                if (cases[index].second_count == 0u && cases[index].flags == 1u)
                    start = box.x + (box.width - 40.0f) * 0.5f;
                if (cases[index].second_count == 0u && cases[index].flags == 2u)
                    start = box.x + box.width - 40.0f;
                ALIGN_CHECK(glyph.codepoint == input[position] && glyph.x == start +
                    (float)(line_position * 8u) + shift);
                if (glyph.codepoint != 32u)
                {
                    ALIGN_CHECK(align_visible(&target, &glyph) != 0);
                    ++visible;
                }
                if (glyph_index == 0u)
                {
                    const uint16_t expected_width = glyph.codepoint == 32u &&
                        cases[index].flags == 3u && cases[index].second_count != 0u &&
                        (position == 2u || position == 5u) ? 256u : text.glyph_count * 128u;
                    ALIGN_CHECK(text.x == glyph.x && text.reserved == expected_width);
                    ALIGN_CHECK(athena_paint_command(&frame, text_index, &command) != 0u &&
                        command.kind == ATHENA_PAINT_TEXT && command.source_index == text_index &&
                        command.width == (float)expected_width / 16.0f && command.x == text.x);
                }
                ++position;
            }
            ++runs;
        }
        ALIGN_CHECK(runs == cases[index].runs && position == cases[index].first_count +
            cases[index].second_count);
        (void)first_y;
    }
    ALIGN_CHECK(visible == 68u);
    ALIGN_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ALIGN_CHECK(output != 0);
        ALIGN_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        ALIGN_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_text_align_t first;
        athena_css1_text_align_t original;
        athena_css1_text_align_t second;
        athena_css1_text_align_t query;
        uint8_t* records;
        ALIGN_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_TEXT_ALIGN, &section) != 0u && section.count == 16u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved[0] = 1u;
        memcpy(records, &first, sizeof(first));
        ALIGN_CHECK(athena_css1_text_align(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 4u;
        memcpy(records, &first, sizeof(first));
        ALIGN_CHECK(athena_css1_text_align(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        ALIGN_CHECK(athena_css1_text_align(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        ALIGN_CHECK(athena_css1_text_align(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        ALIGN_CHECK(athena_css1_text_align(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        ALIGN_CHECK(athena_css1_text_align(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    ALIGN_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_ALIGN, 0u) ==
        ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    ALIGN_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_ALIGN, 1u) ==
        ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ALIGN_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 align: 14 cases, 52 runs, 87 glyphs, 68 visible glyphs, one draw call: success\n");
    return 0;
}
