#include "../../support/render_test.h"

#define CASCADE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 cascade check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define CASCADE_TARGET_COUNT 12u
#define CASCADE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_cascade_t) == 24u, "CSS3 cascade stride changed");

static const char* const target_ids[CASCADE_TARGET_COUNT] = {
    "specificity", "order", "inline", "inline-important", "all-initial", "all-inherit",
    "all-unset", "all-inline", "animation", "transition", "user-important", "ua-important"
};
static const uint32_t expected_colors[CASCADE_TARGET_COUNT] = {
    0x040506FFu, 0x0A0B0CFFu, 0x363738FFu, 0x393A3BFFu, 0x000000FFu, 0x303132FFu,
    0x303132FFu, 0x3C3D3EFFu, 0x343536FFu, 0x373839FFu, 0x28292AFFu, 0x313233FFu
};
static const uint16_t expected_origins[CASCADE_TARGET_COUNT] = {
    3u, 3u, 3u, 4u, 3u, 3u, 3u, 3u, 5u, 8u, 6u, 7u
};
static const uint16_t expected_flags[CASCADE_TARGET_COUNT] = {
    0u, 0u, 2u, 3u, 12u, 20u, 36u, 2u, 0u, 0u, 1u, 1u
};
static const uint16_t expected_ids[CASCADE_TARGET_COUNT] = {
    1u, 1u, 0u, 0u, 1u, 1u, 1u, 0u, 1u, 1u, 1u, 1u
};
static const uint16_t expected_tags[CASCADE_TARGET_COUNT] = {
    1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u
};

static uint16_t cascade_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t cascade_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static uint8_t cascade_box(const athena_layout_image_t* image, uint16_t node,
    athena_layout_box_t* result)
{
    for (uint16_t index = 0u; index < image->boxes.count; ++index)
    {
        if (!athena_layout_box(image, index, result)) return 0u;
        if (result->node_index == node) return 1u;
    }
    return 0u;
}

static uint8_t cascade_custom_property(const athena_semantic_image_t* image)
{
    for (uint16_t rule_index = 0u; rule_index < image->rules.count; ++rule_index)
    {
        athena_package_section_view_t declarations;
        if (athena_css_declarations(image, rule_index, &declarations) != ATHENA_STATUS_SUCCESS)
            return 0u;
        for (uint16_t index = 0u; index < declarations.count; ++index)
        {
            athena_css_declaration_t declaration;
            athena_text_view_t property;
            athena_text_view_t value;
            memcpy(&declaration, declarations.data + (size_t)index * sizeof(declaration),
                sizeof(declaration));
            if (!athena_semantic_string(image, declaration.property_name_id, &property) ||
                property.size != 6u || memcmp(property.data, "--keep", 6u) != 0) continue;
            if ((declaration.flags & ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY) == 0u) return 0u;
            if (!athena_semantic_string(image, declaration.value_id, &value)) return 0u;
            return value.size == 7u && memcmp(value.data, "#010203", 7u) == 0;
        }
    }
    return 0u;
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
    CASCADE_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CSS_CASCADE_3));
    CASCADE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    CASCADE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(semantic.nodes.count == 47u && semantic.rules.count == 27u &&
        frame.layout.texts.count == CASCADE_TARGET_COUNT && frame.layout.glyphs.count == 13u);
    {
        athena_package_feature_extensions_t requirements;
        CASCADE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            CASCADE_CHECK(requirements.required_features[index] == 0u);
            CASCADE_CHECK(requirements.optional_features[index] == (index == 1u ? 512u : 0u));
        }
    }
    for (uint16_t index = 0u; index < CASCADE_TARGET_COUNT; ++index)
    {
        const uint16_t node = cascade_node(&semantic, target_ids[index]);
        athena_css3_cascade_t winner;
        athena_text_view_t property;
        uint8_t found = 0u;
        CASCADE_CHECK(node != ATHENA_INVALID_ID16);
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, node, 0, &winner) == ATHENA_STATUS_SUCCESS);
        CASCADE_CHECK(winner.node_index == node && winner.origin == expected_origins[index] &&
            winner.flags == expected_flags[index] && winner.ids == expected_ids[index] &&
            winner.classes == 0u && winner.tags == expected_tags[index]);
        CASCADE_CHECK(winner.style_flags == (index == 4u ? 34u : 1u));
        CASCADE_CHECK(athena_semantic_string(&semantic, winner.property_name_id, &property) &&
            property.size == 5u && memcmp(property.data, "color", 5u) == 0);
        if (index == 4u || index == 5u || index == 6u)
        {
            athena_css_rule_t rule;
            athena_package_section_view_t declarations;
            athena_css_declaration_t declaration;
            CASCADE_CHECK(athena_css_rule(&semantic, winner.rule_index, &rule));
            CASCADE_CHECK(athena_css_declarations(&semantic, winner.rule_index, &declarations) ==
                ATHENA_STATUS_SUCCESS);
            memcpy(&declaration, declarations.data + (size_t)(winner.declaration_index -
                rule.first_declaration) * sizeof(declaration), sizeof(declaration));
            CASCADE_CHECK(athena_semantic_string(&semantic, declaration.property_name_id, &property) &&
                property.size == 3u && memcmp(property.data, "all", 3u) == 0);
        }
        for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            CASCADE_CHECK(athena_layout_text(&frame.layout, text_index, &text));
            if (cascade_text_owner(&semantic, &text) != node) continue;
            CASCADE_CHECK(text.color == expected_colors[index] && text.glyph_count == (index == 4u ? 2u : 1u));
            if (index == 4u)
            {
                athena_package_section_view_t glyphs;
                athena_layout_glyph_t first;
                athena_layout_glyph_t second;
                CASCADE_CHECK(athena_layout_glyphs(&frame.layout, text_index, &glyphs) == ATHENA_STATUS_SUCCESS);
                CASCADE_CHECK(glyphs.count == 2u);
                memcpy(&first, glyphs.data, sizeof(first));
                memcpy(&second, glyphs.data + sizeof(first), sizeof(second));
                CASCADE_CHECK(first.codepoint == 102u && second.codepoint == 101u &&
                    first.x > 600.0f && second.x > first.x);
            }
            found = 1u;
            break;
        }
        CASCADE_CHECK(found != 0u);
        if (index >= 4u && index <= 6u)
        {
            athena_layout_box_t box;
            CASCADE_CHECK(cascade_box(&frame.layout, node, &box));
            if (index == 5u)
            {
                CASCADE_CHECK(box.background == 0x333435FFu);
                for (uint8_t side = 0u; side < 4u; ++side) CASCADE_CHECK(box.margin[side] == 7.0f);
            }
            else
            {
                CASCADE_CHECK(box.background == 0u);
                for (uint8_t side = 0u; side < 4u; ++side) CASCADE_CHECK(box.margin[side] == 0.0f);
            }
        }
    }
    CASCADE_CHECK(cascade_custom_property(&semantic));
    {
        athena_package_section_t section;
        athena_css3_cascade_t first;
        athena_css3_cascade_t original;
        athena_css3_cascade_t query;
        uint8_t* records;
        CASCADE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_CASCADE_3, &section));
        CASCADE_CHECK(section.count == 16u && section.stride == 24u && section.version == 1u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.flags |= 0x0040u;
        memcpy(records, &first, sizeof(first));
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, original.node_index, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.style_flags = 0u;
        memcpy(records, &first, sizeof(first));
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, original.node_index, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, original.node_index, 0, &query) ==
            ATHENA_STATUS_SUCCESS);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_cascade_t winner;
        const uint16_t node = cascade_node(&semantic, "inline");
        CASCADE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_CASCADE_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, node, &extension, &winner) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CASCADE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_CASCADE_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        CASCADE_CHECK(athena_css3_cascade_color(&semantic, node, &extension, &winner) ==
            ATHENA_STATUS_SUCCESS && (winner.flags & ATHENA_CSS3_CASCADE_INLINE) != 0u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    CASCADE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_test_render_allocate(&pixels, CASCADE_PIXEL_BYTES, 64u));
    CASCADE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        CASCADE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(stats.command_count == 14u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        CASCADE_CHECK(output != 0);
        CASCADE_CHECK(fwrite(pixels.data, 1u, CASCADE_PIXEL_BYTES, output) == CASCADE_PIXEL_BYTES);
        CASCADE_CHECK(fclose(output) == 0);
    }
    CASCADE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 cascade: origins, inline specificity, all defaulting and section 84: success\n");
    return 0;
}
