#include "../../support/render_test.h"

#define ACCEPT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 acceptance check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ACCEPT_TEXT_COUNT 5u
#define ACCEPT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static const char* const text_ids[ACCEPT_TEXT_COUNT] = {"alpha", "beta", "gamma", "delta", "unconditional"};
static const uint32_t text_colors[ACCEPT_TEXT_COUNT] = {
    0x010203FFu, 0x070809FFu, 0x0A0B0CFFu, 0x111111FFu, 0x101112FFu
};
static const uint16_t group_indices[4] = {0u, 2u, 4u, 6u};
static const uint8_t group_flags[4] = {3u, 3u, 0u, 1u};
static const uint16_t group_rules[4] = {2u, 2u, 6u, 6u};
static const uint16_t group_rule_counts[4] = {4u, 4u, 1u, 1u};

static uint16_t accept_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t accept_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static uint8_t accept_rule_matches(const athena_semantic_image_t* semantic,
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
    ACCEPT_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CSS_CASCADE_3));
    ACCEPT_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SELECTORS_3));
    ACCEPT_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CONDITIONAL_3));
    ACCEPT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ACCEPT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(semantic.nodes.count == 26u && semantic.rules.count == 8u &&
        frame.layout.texts.count == ACCEPT_TEXT_COUNT && frame.layout.glyphs.count == ACCEPT_TEXT_COUNT);
    {
        athena_package_feature_extensions_t requirements;
        ACCEPT_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            ACCEPT_CHECK(requirements.required_features[index] == 0u);
            ACCEPT_CHECK(requirements.optional_features[index] == (index == 1u ? 3584u : 0u));
        }
    }
    for (uint16_t index = 0u; index < ACCEPT_TEXT_COUNT; ++index)
    {
        const uint16_t node = accept_node(&semantic, text_ids[index]);
        uint8_t found = 0u;
        ACCEPT_CHECK(node != ATHENA_INVALID_ID16);
        for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            ACCEPT_CHECK(athena_layout_text(&frame.layout, text_index, &text));
            if (accept_text_owner(&semantic, &text) != node) continue;
            ACCEPT_CHECK(text.color == text_colors[index] && text.glyph_count == 1u);
            found = 1u;
            break;
        }
        ACCEPT_CHECK(found != 0u);
    }
    {
        athena_package_section_t selectors, conditions, cascade;
        uint32_t selector_kinds = 0u;
        uint16_t groups = 0u;
        ACCEPT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SELECTORS_3, &selectors));
        ACCEPT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONDITIONAL_3, &conditions));
        ACCEPT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_CASCADE_3, &cascade));
        ACCEPT_CHECK(selectors.count == 5u && selectors.stride == 16u);
        ACCEPT_CHECK(conditions.count == 9u && conditions.stride == 18u);
        ACCEPT_CHECK(cascade.count == 9u && cascade.stride == 24u);
        for (uint16_t index = 0u; index < selectors.count; ++index)
        {
            athena_css3_selector_record_t record;
            ACCEPT_CHECK(athena_css3_selector_record_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            selector_kinds |= (uint32_t)1u << record.kind;
            if (record.kind == ATHENA_CSS3_SELECTOR_NOT)
            {
                athena_css3_selector_record_t argument;
                ACCEPT_CHECK(athena_css3_selector_record_at(&semantic, record.value_id, 0, &argument) ==
                    ATHENA_STATUS_SUCCESS);
                ACCEPT_CHECK((argument.flags & ATHENA_CSS3_SELECTOR_NOT_ARGUMENT) != 0u);
            }
        }
        ACCEPT_CHECK(selector_kinds == 0x78000u);
        for (uint16_t index = 0u; index < conditions.count; ++index)
        {
            athena_css3_condition_record_t record;
            ACCEPT_CHECK(athena_css3_condition_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            if (record.kind != ATHENA_CSS3_CONDITION_MEDIA_GROUP &&
                record.kind != ATHENA_CSS3_CONDITION_SUPPORTS_GROUP) continue;
            ACCEPT_CHECK(groups < 4u && index == group_indices[groups]);
            ACCEPT_CHECK(record.flags == group_flags[groups]);
            ACCEPT_CHECK(record.first_rule == group_rules[groups] && record.rule_count == group_rule_counts[groups]);
            ++groups;
        }
        ACCEPT_CHECK(groups == 4u);
    }
    {
        athena_css3_cascade_t alpha, beta, gamma, unconditional;
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "alpha"), 0, &alpha) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "beta"), 0, &beta) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "gamma"), 0, &gamma) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "unconditional"), 0,
            &unconditional) == ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(alpha.rule_index == 2u && alpha.ids == 1u && alpha.classes == 1u && alpha.tags == 1u);
        ACCEPT_CHECK(beta.rule_index == 4u && beta.ids == 0u && beta.classes == 2u && beta.tags == 0u);
        ACCEPT_CHECK(gamma.rule_index == 5u && gamma.ids == 1u && gamma.classes == 0u && gamma.tags == 0u);
        ACCEPT_CHECK(unconditional.rule_index == 7u && unconditional.ids == 1u);
        ACCEPT_CHECK(alpha.origin == 3u && beta.origin == 3u && gamma.origin == 3u && unconditional.origin == 3u);
    }
    for (uint16_t index = 0u; index < 8u; ++index)
    {
        athena_css_rule_t rule;
        ACCEPT_CHECK(athena_css_rule(&semantic, index, &rule));
        ACCEPT_CHECK(((rule.flags & ATHENA_CSS_RULE_SUPPRESSED) != 0u) == (index == 6u));
    }
    ACCEPT_CHECK(accept_rule_matches(&semantic, 2u, "screen", 1u));
    ACCEPT_CHECK(accept_rule_matches(&semantic, 2u, "print", 0u));
    ACCEPT_CHECK(accept_rule_matches(&semantic, 6u, "screen", 0u));
    ACCEPT_CHECK(accept_rule_matches(&semantic, 6u, "print", 1u));
    ACCEPT_CHECK(accept_rule_matches(&semantic, 7u, "print", 1u));
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_cascade_t cascade;
        athena_css3_selector_record_t selector;
        athena_css3_condition_record_t condition;
        uint8_t supported = 0u;
        ACCEPT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_CASCADE_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, 0u, &extension, &cascade) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        ACCEPT_CHECK(athena_css3_selector_record_at(&semantic, 0u, &extension, &selector) == ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_condition_at(&semantic, 0u, &extension, &condition) == ATHENA_STATUS_SUCCESS);
        extension = athena_feature_extension_create();
        ACCEPT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_SELECTORS_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_selector_record_at(&semantic, 0u, &extension, &selector) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "alpha"), &extension, &cascade) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_condition_at(&semantic, 0u, &extension, &condition) == ATHENA_STATUS_SUCCESS);
        extension = athena_feature_extension_create();
        ACCEPT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CONDITIONAL_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_condition_at(&semantic, 0u, &extension, &condition) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        ACCEPT_CHECK(athena_css3_supports(athena_text_view_make("display", 7u),
            athena_text_view_make("block", 5u), &extension, &supported) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        ACCEPT_CHECK(athena_css3_cascade_color(&semantic, accept_node(&semantic, "alpha"), &extension, &cascade) ==
            ATHENA_STATUS_SUCCESS);
        ACCEPT_CHECK(athena_css3_selector_record_at(&semantic, 0u, &extension, &selector) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ACCEPT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(athena_test_render_allocate(&pixels, ACCEPT_PIXEL_BYTES, 64u));
    ACCEPT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ACCEPT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(stats.command_count == 5u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ACCEPT_CHECK(output != 0);
        ACCEPT_CHECK(fwrite(pixels.data, 1u, ACCEPT_PIXEL_BYTES, output) == ACCEPT_PIXEL_BYTES);
        ACCEPT_CHECK(fclose(output) == 0);
    }
    ACCEPT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ACCEPT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 acceptance: linked cascade, selectors and conditional sections: success\n");
    return 0;
}
