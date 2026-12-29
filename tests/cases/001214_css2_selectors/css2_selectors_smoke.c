#include "../../support/render_test.h"

#define SELECTOR_CHECK(expression) \
    if (!(expression)) { printf("CSS2 selector check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SELECTOR_PACKAGE_CAPACITY 16384u
#define SELECTOR_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define SELECTOR_TARGET_COUNT 22u
#if defined(_MSC_VER) && _MSC_VER < 1900
    #define SELECTOR_SNPRINTF _snprintf
#else
    #define SELECTOR_SNPRINTF snprintf
#endif

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_selector_attribute_t) == 12u, "CSS2 attribute stride changed");

static const char* const target_ids[SELECTOR_TARGET_COUNT] = {
    "first-child", "presence", "exact", "includes", "dash", "empty", "child", "first",
    "adjacent", "descendant", "not-first", "lang-fr", "lang-en", "not-lang", "not-child",
    "not-adjacent", "hover-target", "focus-target", "not-hover", "not-focus", "outside",
    "invalid-recovery"
};
static const uint32_t idle_colors[SELECTOR_TARGET_COUNT] = {
    0x191A1BFFu, 0x010203FFu, 0x040506FFu, 0x070809FFu, 0x0A0B0CFFu, 0x0D0E0FFFu,
    0x101112FFu, 0x111111FFu, 0x131415FFu, 0x161718FFu, 0x111111FFu, 0x1C1D1EFFu,
    0x1F2021FFu, 0x111111FFu, 0x111111FFu, 0x111111FFu, 0x111111FFu, 0x111111FFu,
    0x111111FFu, 0x111111FFu, 0x28292AFFu, 0x2B2C2DFFu
};
static const uint32_t active_colors[SELECTOR_TARGET_COUNT] = {
    0x191A1BFFu, 0x010203FFu, 0x040506FFu, 0x070809FFu, 0x0A0B0CFFu, 0x0D0E0FFFu,
    0x101112FFu, 0x111111FFu, 0x131415FFu, 0x161718FFu, 0x111111FFu, 0x1C1D1EFFu,
    0x1F2021FFu, 0x111111FFu, 0x111111FFu, 0x111111FFu, 0x222324FFu, 0x252627FFu,
    0x111111FFu, 0x111111FFu, 0x28292AFFu, 0x2B2C2DFFu
};

static uint16_t selector_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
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

static int selector_rule(const athena_semantic_image_t* image, const char* selector,
    uint16_t* rule_index)
{
    const size_t size = strlen(selector);
    uint16_t index;
    for (index = 0u; index < image->rules.count; ++index)
    {
        athena_css_rule_t rule;
        athena_text_view_t text;
        SELECTOR_CHECK(athena_css_rule(image, index, &rule) != 0u);
        if (!athena_semantic_string(image, rule.selector_text_id, &text)) continue;
        if (text.size == size && memcmp(text.data, selector, size) == 0)
        {
            *rule_index = index;
            return 1;
        }
    }
    return 0;
}

static int selector_attribute(const athena_semantic_image_t* image, const char* selector,
    uint16_t kind, const char* name, const char* value)
{
    uint16_t rule_index = 0u;
    athena_css2_selector_attribute_t record;
    athena_text_view_t text;
    SELECTOR_CHECK(selector_rule(image, selector, &rule_index) != 0);
    SELECTOR_CHECK(athena_css2_selector_attribute(image, rule_index, 0u, 0u, &record) ==
        ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(record.rule_index == rule_index && record.part_index == 0u &&
        record.kind == kind && record.reserved == 0u);
    if (kind == ATHENA_CSS2_ATTRIBUTE_LANGUAGE)
    {
        SELECTOR_CHECK(record.name_id == ATHENA_INVALID_ID16);
    }
    else
    {
        SELECTOR_CHECK(athena_semantic_string(image, record.name_id, &text) != 0u);
        SELECTOR_CHECK(text.size == strlen(name) && memcmp(text.data, name, text.size) == 0);
    }
    if (value == 0)
    {
        SELECTOR_CHECK(record.value_id == ATHENA_INVALID_ID16);
    }
    else
    {
        SELECTOR_CHECK(athena_semantic_string(image, record.value_id, &text) != 0u);
        SELECTOR_CHECK(text.size == strlen(value) && memcmp(text.data, value, text.size) == 0);
    }
    return 0;
}

static int selector_run(const char* path, uint8_t active, const char* output_path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[SELECTOR_PACKAGE_CAPACITY];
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
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    const uint32_t* expected = active != 0u ? active_colors : idle_colors;
    uint16_t index;
    SELECTOR_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_SELECTORS) != 0u);
    SELECTOR_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(package.read_calls == 2u);
    SELECTOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(semantic.nodes.count == 80u && frame.layout.boxes.count == 26u &&
        frame.layout.texts.count == SELECTOR_TARGET_COUNT && frame.layout.glyphs.count == 22u &&
        frame.commands.count == SELECTOR_TARGET_COUNT && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        SELECTOR_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            SELECTOR_CHECK(requirements.required_features[index] == 0u);
            SELECTOR_CHECK(requirements.optional_features[index] == (index == 0u ? 512u : 0u));
        }
    }
    {
        athena_package_section_t section;
        SELECTOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_SELECTOR_ATTRIBUTES, &section) != 0u);
        SELECTOR_CHECK(section.count == 9u && section.stride == 12u && section.version == 1u);
    }
    SELECTOR_CHECK(selector_attribute(&semantic, "#presence[data-presence]",
        ATHENA_CSS2_ATTRIBUTE_PRESENT, "data-presence", 0) == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#exact[data-mode=\"alpha\"]",
        ATHENA_CSS2_ATTRIBUTE_EXACT, "data-mode", "alpha") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#includes[data-tags~=\"two\"]",
        ATHENA_CSS2_ATTRIBUTE_INCLUDES, "data-tags", "two") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#dash[data-lang|=\"en\"]",
        ATHENA_CSS2_ATTRIBUTE_DASH, "data-lang", "en") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#empty[data-empty=\"\"]",
        ATHENA_CSS2_ATTRIBUTE_EXACT, "data-empty", "") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#lang-fr:lang(fr)",
        ATHENA_CSS2_ATTRIBUTE_LANGUAGE, 0, "fr") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#lang-en:lang(en)",
        ATHENA_CSS2_ATTRIBUTE_LANGUAGE, 0, "en") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#not-lang:lang(fr)",
        ATHENA_CSS2_ATTRIBUTE_LANGUAGE, 0, "fr") == 0);
    SELECTOR_CHECK(selector_attribute(&semantic, "#outside[data-mode=\"alpha\"]",
        ATHENA_CSS2_ATTRIBUTE_EXACT, "data-mode", "alpha") == 0);
    for (index = 0u; index < SELECTOR_TARGET_COUNT; ++index)
    {
        const uint16_t node = selector_node(&semantic, target_ids[index]);
        uint16_t text_index;
        uint8_t found = 0u;
        SELECTOR_CHECK(node != ATHENA_INVALID_ID16);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            SELECTOR_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            if (selector_text_owner(&semantic, &text) != node) continue;
            SELECTOR_CHECK(text.color == expected[index] && text.glyph_count != 0u);
            found = 1u;
            break;
        }
        SELECTOR_CHECK(found != 0u);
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
    SELECTOR_CHECK(stats.command_count == SELECTOR_TARGET_COUNT && stats.batch_count == 1u &&
        stats.draw_call_count == 1u);
    SELECTOR_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (output_path != 0)
    {
        FILE* output = fopen(output_path, "wb");
        SELECTOR_CHECK(output != 0);
        SELECTOR_CHECK(fwrite(pixels.data, 1u, SELECTOR_PIXEL_BYTES, output) == SELECTOR_PIXEL_BYTES);
        SELECTOR_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css2_selector_attribute_t first;
        athena_css2_selector_attribute_t original;
        athena_css2_selector_attribute_t query;
        uint8_t* records;
        SELECTOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_SELECTOR_ATTRIBUTES, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        SELECTOR_CHECK(athena_css2_selector_attribute(&semantic, original.rule_index,
            original.part_index, 0u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        SELECTOR_CHECK(athena_css2_selector_attribute(&semantic, original.rule_index,
            original.part_index, 1u, &query) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    SELECTOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_SELECTORS, 0u) ==
        ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    SELECTOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_SELECTORS, 1u) ==
        ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SELECTOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    return 0;
}

int main(int argc, char** argv)
{
    char output[1024];
    static const char* const names[] = {"idle", "active"};
    uint8_t state;
    if (argc < 3 || argc > 4) return 1;
    for (state = 0u; state < 2u; ++state)
    {
        const char* path = 0;
        if (argc == 4)
        {
            const int size = SELECTOR_SNPRINTF(output, sizeof(output), "%s/%s.rgba", argv[3], names[state]);
            if (size < 0 || (size_t)size >= sizeof(output)) return 1;
            path = output;
        }
        if (selector_run(argv[state + 1], state, path) != 0) return 1;
    }
    printf("CSS2 selectors: attributes, combinators, first-child, lang, hover/focus variants: success\n");
    return 0;
}
