#include "../../support/render_test.h"

#define CONDITION_CHECK(expression) \
    if (!(expression)) { printf("Conditional3 check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define CONDITION_TEXT_COUNT 11u
#define CONDITION_RECORD_COUNT 36u
#define CONDITION_GROUP_COUNT 13u
#define CONDITION_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_condition_record_t) == 18u, "Conditional3 record stride changed");

static const char* const text_ids[CONDITION_TEXT_COUNT] = {
    "media", "media-off", "supports", "not", "and", "or", "precedence",
    "nested", "nested-off", "unsupported", "unconditional"
};
static const uint32_t text_colors[CONDITION_TEXT_COUNT] = {
    0x010203FFu, 0x111111FFu, 0x070809FFu, 0x0D0E0FFFu, 0x101112FFu, 0x131415FFu,
    0x111111FFu, 0x161718FFu, 0x111111FFu, 0x111111FFu, 0x1A1B1CFFu
};
static const uint16_t group_indices[CONDITION_GROUP_COUNT] = {
    0u, 2u, 4u, 6u, 9u, 13u, 17u, 23u, 25u, 27u, 29u, 31u, 34u
};
static const uint8_t group_flags[CONDITION_GROUP_COUNT] = {
    3u, 0u, 3u, 3u, 3u, 3u, 0u, 3u, 3u, 3u, 0u, 1u, 0u
};
static const uint16_t group_operations[CONDITION_GROUP_COUNT] = {
    1u, 1u, 1u, 2u, 3u, 3u, 5u, 1u, 1u, 1u, 1u, 2u, 1u
};
static const uint16_t group_rules[CONDITION_GROUP_COUNT] = {
    2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 9u, 9u, 10u, 10u, 11u
};
static const uint8_t rule_suppressed[13] = {
    0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 1u, 0u, 1u, 1u, 0u
};

static uint16_t condition_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t condition_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static uint8_t condition_rule_matches(const athena_semantic_image_t* semantic,
    uint16_t rule, const char* media, uint8_t expected)
{
    uint8_t matches = 0u;
    return athena_css3_condition_rule_active(semantic, rule,
        athena_text_view_make(media, (uint32_t)strlen(media)), 0, &matches) == ATHENA_STATUS_SUCCESS &&
        matches == expected;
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
    CONDITION_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CONDITIONAL_3));
    CONDITION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    CONDITION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(semantic.rules.count == 13u && frame.layout.texts.count == CONDITION_TEXT_COUNT &&
        frame.layout.glyphs.count == CONDITION_TEXT_COUNT);
    {
        athena_package_feature_extensions_t requirements;
        CONDITION_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            CONDITION_CHECK(requirements.required_features[index] == 0u);
            CONDITION_CHECK(requirements.optional_features[index] == (index == 1u ? 2048u : 0u));
        }
    }
    for (uint16_t index = 0u; index < CONDITION_TEXT_COUNT; ++index)
    {
        const uint16_t node = condition_node(&semantic, text_ids[index]);
        uint8_t found = 0u;
        CONDITION_CHECK(node != ATHENA_INVALID_ID16);
        for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            CONDITION_CHECK(athena_layout_text(&frame.layout, text_index, &text));
            if (condition_text_owner(&semantic, &text) != node) continue;
            CONDITION_CHECK(text.color == text_colors[index] && text.glyph_count == 1u);
            found = 1u;
            break;
        }
        CONDITION_CHECK(found != 0u);
    }
    for (uint16_t index = 0u; index < 13u; ++index)
    {
        athena_css_rule_t rule;
        CONDITION_CHECK(athena_css_rule(&semantic, index, &rule));
        CONDITION_CHECK(((rule.flags & ATHENA_CSS_RULE_SUPPRESSED) != 0u) == rule_suppressed[index]);
    }
    {
        uint32_t kinds = 0u;
        uint16_t groups = 0u, operations = 0u;
        athena_package_section_t section;
        CONDITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONDITIONAL_3, &section));
        CONDITION_CHECK(section.count == CONDITION_RECORD_COUNT && section.stride == 18u && section.version == 1u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_condition_record_t record;
            CONDITION_CHECK(athena_css3_condition_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            CONDITION_CHECK(record.kind > 0u && record.kind <= ATHENA_CSS3_CONDITION_KIND_MAX);
            kinds |= (uint32_t)1u << record.kind;
            if (record.kind == ATHENA_CSS3_CONDITION_MEDIA_GROUP ||
                record.kind == ATHENA_CSS3_CONDITION_SUPPORTS_GROUP)
            {
                ++groups;
                CONDITION_CHECK(index == group_indices[groups - 1u]);
                CONDITION_CHECK(record.flags == group_flags[groups - 1u]);
                CONDITION_CHECK(record.first_operation == index + 1u);
                CONDITION_CHECK(record.operation_count == group_operations[groups - 1u]);
                CONDITION_CHECK(record.first_rule == group_rules[groups - 1u] && record.rule_count == 1u);
            }
            else ++operations;
        }
        CONDITION_CHECK(kinds == 0xFEu && groups == CONDITION_GROUP_COUNT && operations == 23u);
    }
    {
        uint8_t matches = 0u;
        CONDITION_CHECK(athena_css3_condition_evaluate(&semantic, 27u,
            athena_text_view_make("screen", 6u), 0, &matches) == ATHENA_STATUS_SUCCESS && matches == 1u);
        CONDITION_CHECK(athena_css3_condition_evaluate(&semantic, 27u,
            athena_text_view_make("print", 5u), 0, &matches) == ATHENA_STATUS_SUCCESS && matches == 0u);
        CONDITION_CHECK(athena_css3_condition_evaluate(&semantic, 2u,
            athena_text_view_make("print", 5u), 0, &matches) == ATHENA_STATUS_SUCCESS && matches == 1u);
        CONDITION_CHECK(condition_rule_matches(&semantic, 2u, "screen", 1u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 2u, "print", 0u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 3u, "screen", 0u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 3u, "print", 1u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 9u, "screen", 1u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 9u, "print", 0u));
        CONDITION_CHECK(condition_rule_matches(&semantic, 12u, "print", 1u));
    }
    {
        static const char* const properties[] = {
            "color", "color", "color", "display", "display", "width", "width", "width",
            "position", "unknown", "background-color", "height"
        };
        static const char* const values[] = {
            "green", "#010203", "bogus", "block", "bogus", "16px", "0", "12",
            "absolute", "x", "rgba(0,0,0,0.5)", "auto"
        };
        static const uint8_t expected[] = {1u, 1u, 0u, 1u, 0u, 1u, 1u, 0u, 1u, 0u, 1u, 1u};
        for (uint16_t index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
        {
            uint8_t supported = 0u;
            CONDITION_CHECK(athena_css3_supports(
                athena_text_view_make(properties[index], (uint32_t)strlen(properties[index])),
                athena_text_view_make(values[index], (uint32_t)strlen(values[index])),
                0, &supported) == ATHENA_STATUS_SUCCESS && supported == expected[index]);
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_condition_record_t record;
        uint8_t matches = 0u;
        CONDITION_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CONDITIONAL_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        CONDITION_CHECK(athena_css3_supports(athena_text_view_make("display", 7u),
            athena_text_view_make("block", 5u), &extension, &matches) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CONDITION_CHECK(athena_css3_condition_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CONDITION_CHECK(athena_css3_condition_evaluate(&semantic, 0u,
            athena_text_view_make("screen", 6u), &extension, &matches) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CONDITION_CHECK(athena_css3_condition_rule_active(&semantic, 0u,
            athena_text_view_make("screen", 6u), &extension, &matches) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CONDITION_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CONDITIONAL_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        CONDITION_CHECK(athena_css3_condition_at(&semantic, 0u, &extension, &record) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css3_condition_record_t first, original, query;
        uint8_t* records;
        CONDITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONDITIONAL_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        CONDITION_CHECK(original.kind == ATHENA_CSS3_CONDITION_MEDIA_GROUP);
        first.kind = 0u;
        memcpy(records, &first, sizeof(first));
        CONDITION_CHECK(athena_css3_condition_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.operation_count = 0u;
        memcpy(records, &first, sizeof(first));
        CONDITION_CHECK(athena_css3_condition_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        CONDITION_CHECK(athena_css3_condition_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    CONDITION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(athena_test_render_allocate(&pixels, CONDITION_PIXEL_BYTES, 64u));
    CONDITION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        CONDITION_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(stats.command_count == 11u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        CONDITION_CHECK(output != 0);
        CONDITION_CHECK(fwrite(pixels.data, 1u, CONDITION_PIXEL_BYTES, output) == CONDITION_PIXEL_BYTES);
        CONDITION_CHECK(fclose(output) == 0);
    }
    CONDITION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CONDITION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("Conditional3: nested media, postfix supports, invalidation and section 86: success\n");
    return 0;
}
