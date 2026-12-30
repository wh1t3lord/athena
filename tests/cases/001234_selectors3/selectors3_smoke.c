#include "../../support/render_test.h"

#define SELECTOR_CHECK(expression) \
    if (!(expression)) { printf("Selectors3 check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SELECTOR_TEXT_COUNT 9u
#define SELECTOR_RECORD_COUNT 36u
#define SELECTOR_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_selector_record_t) == 16u, "Selectors3 record stride changed");

static const char* const text_ids[SELECTOR_TEXT_COUNT] = {
    "first", "second", "third", "only-child", "nth1", "nth2", "nth3", "nth4", "target"
};
static const uint32_t text_colors[SELECTOR_TEXT_COUNT] = {
    0x4A4B4CFFu, 0x4A4B4CFFu, 0x111111FFu, 0x171819FFu, 0x1A1B1CFFu,
    0x202122FFu, 0x1D1E1FFFu, 0x232425FFu, 0x38393AFFu
};

static uint16_t selector_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t selector_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static uint8_t selector_box(const athena_layout_image_t* image, uint16_t node,
    athena_layout_box_t* result)
{
    for (uint16_t index = 0u; index < image->boxes.count; ++index)
    {
        if (!athena_layout_box(image, index, result)) return 0u;
        if (result->node_index == node) return 1u;
    }
    return 0u;
}

static uint8_t selector_box_color_ex(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, const char* id, uint32_t color)
{
    athena_layout_box_t box;
    const uint16_t node = selector_node(semantic, id);
    if (node == ATHENA_INVALID_ID16 || !selector_box(layout, node, &box)) return 0u;
    return box.color == color;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc < 2 || argc > 3) return 1;
    SELECTOR_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SELECTORS_3));
    SELECTOR_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    SELECTOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(semantic.nodes.count == 47u && semantic.rules.count == 32u &&
        frame.layout.texts.count == SELECTOR_TEXT_COUNT && frame.layout.glyphs.count == SELECTOR_TEXT_COUNT);
    {
        athena_package_feature_extensions_t requirements;
        SELECTOR_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            SELECTOR_CHECK(requirements.required_features[index] == 0u);
            SELECTOR_CHECK(requirements.optional_features[index] == (index == 1u ? 1024u : 0u));
        }
    }
    for (uint16_t index = 0u; index < SELECTOR_TEXT_COUNT; ++index)
    {
        const uint16_t node = selector_node(&semantic, text_ids[index]);
        uint8_t found = 0u;
        SELECTOR_CHECK(node != ATHENA_INVALID_ID16);
        for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            SELECTOR_CHECK(athena_layout_text(&frame.layout, text_index, &text));
            if (selector_text_owner(&semantic, &text) != node) continue;
            SELECTOR_CHECK(text.color == text_colors[index] && text.glyph_count == 1u);
            found = 1u;
            break;
        }
        SELECTOR_CHECK(found != 0u);
    }
    SELECTOR_CHECK(selector_box_color_ex(&semantic, &frame.layout, "empty", 0x4A4B4CFFu));
    SELECTOR_CHECK(selector_box_color_ex(&semantic, &frame.layout, "many", 0x4A4B4CFFu));
    SELECTOR_CHECK(selector_box_color_ex(&semantic, &frame.layout, "enabled", 0x3B3C3DFFu));
    SELECTOR_CHECK(selector_box_color_ex(&semantic, &frame.layout, "disabled", 0x3E3F40FFu));
    SELECTOR_CHECK(selector_box_color_ex(&semantic, &frame.layout, "checked", 0x414243FFu));
    {
        uint32_t kinds = 0u;
        uint8_t empty_substrings = 0u;
        uint8_t not_universal = 0u, not_type = 0u, not_class = 0u, not_id = 0u, not_attribute = 0u;
        athena_package_section_t section;
        SELECTOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SELECTORS_3, &section));
        SELECTOR_CHECK(section.count == SELECTOR_RECORD_COUNT && section.stride == 16u && section.version == 1u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_selector_record_t record;
            athena_package_section_view_t view;
            SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            SELECTOR_CHECK(record.kind > 0u && record.kind <= ATHENA_CSS3_SELECTOR_KIND_MAX);
            kinds |= (uint32_t)1u << record.kind;
            if (record.kind >= ATHENA_CSS3_SELECTOR_ATTRIBUTE_PREFIX &&
                record.kind <= ATHENA_CSS3_SELECTOR_ATTRIBUTE_SUBSTRING)
            {
                athena_text_view_t value;
                if (athena_semantic_string(&semantic, record.value_id, &value) && value.size == 0u)
                    empty_substrings = (uint8_t)(empty_substrings |
                        (uint8_t)(1u << (record.kind - ATHENA_CSS3_SELECTOR_ATTRIBUTE_PREFIX)));
            }
            SELECTOR_CHECK(athena_css3_selector_records(&semantic, record.rule_index, record.part_index,
                0, &view) == ATHENA_STATUS_SUCCESS);
            SELECTOR_CHECK(view.count != 0u && view.stride == 16u);
            if (record.kind == ATHENA_CSS3_SELECTOR_NOT)
            {
                athena_css3_selector_record_t argument;
                SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, record.value_id, 0, &argument) ==
                    ATHENA_STATUS_SUCCESS);
                SELECTOR_CHECK((argument.flags & ATHENA_CSS3_SELECTOR_NOT_ARGUMENT) != 0u);
                if (argument.kind == ATHENA_CSS3_SELECTOR_UNIVERSAL) not_universal = 1u;
                else if (argument.kind == ATHENA_CSS3_SELECTOR_TYPE) not_type = 1u;
                else if (argument.kind == ATHENA_CSS3_SELECTOR_CLASS) not_class = 1u;
                else if (argument.kind == ATHENA_CSS3_SELECTOR_ID) not_id = 1u;
                else if (argument.kind == ATHENA_CSS3_SELECTOR_ATTRIBUTE_PRESENT) not_attribute = 1u;
            }
            if (record.kind == ATHENA_CSS3_SELECTOR_NTH_CHILD)
            {
                SELECTOR_CHECK(record.argument_a == 2 && record.argument_b == 1);
            }
            else if (record.kind == ATHENA_CSS3_SELECTOR_NTH_LAST_CHILD)
            {
                SELECTOR_CHECK(record.argument_a == 0 && record.argument_b == 2);
            }
            else if (record.kind == ATHENA_CSS3_SELECTOR_NTH_OF_TYPE)
            {
                SELECTOR_CHECK(record.argument_a == 0 && record.argument_b == 2);
            }
            else if (record.kind == ATHENA_CSS3_SELECTOR_NTH_LAST_OF_TYPE)
            {
                SELECTOR_CHECK(record.argument_a == 0 && record.argument_b == 1);
            }
        }
        SELECTOR_CHECK(kinds == 0x1FFFFFFEu && empty_substrings == 7u);
        SELECTOR_CHECK(not_universal && not_type && not_class && not_id && not_attribute);
    }
    {
        athena_package_section_t section;
        athena_css3_selector_record_t first;
        athena_css3_selector_record_t original;
        athena_css3_selector_record_t query;
        uint8_t* records;
        SELECTOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SELECTORS_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        SELECTOR_CHECK(original.kind == ATHENA_CSS3_SELECTOR_NOT && original.value_id == 1u);
        first.kind = 0u;
        memcpy(records, &first, sizeof(first));
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.rule_index = ATHENA_INVALID_ID16;
        memcpy(records, &first, sizeof(first));
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.value_id = 0u;
        memcpy(records, &first, sizeof(first));
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_selector_record_t record;
        SELECTOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_SELECTORS_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        SELECTOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_SELECTORS_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        SELECTOR_CHECK(athena_css3_selector_record_at(&semantic, 0u, &extension, &record) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    SELECTOR_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_test_render_allocate(&pixels, SELECTOR_PIXEL_BYTES, 64u));
    SELECTOR_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        SELECTOR_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(stats.command_count == 9u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        SELECTOR_CHECK(output != 0);
        SELECTOR_CHECK(fwrite(pixels.data, 1u, SELECTOR_PIXEL_BYTES, output) == SELECTOR_PIXEL_BYTES);
        SELECTOR_CHECK(fclose(output) == 0);
    }
    SELECTOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Selectors3: structural pseudo-classes, substring attributes, not and section 85: success\n");
    return 0;
}
