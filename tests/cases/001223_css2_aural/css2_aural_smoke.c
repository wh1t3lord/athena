#include "../../support/render_test.h"

#define AURAL_CHECK(expression) \
    if (!(expression)) { printf("CSS2 aural check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define AURAL_TARGET_COUNT 9u
#define AURAL_DEFAULT_FLAGS 0x0F00u
#define AURAL_DEFAULT_KEYWORDS 0x2533u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_aural_t) == 40u, "CSS2 aural stride changed");

static const char* const target_ids[AURAL_TARGET_COUNT] = {
    "defaults", "behind-only", "times", "pause-short", "cues", "speech", "child",
    "media-aural", "invalid"
};

static uint16_t aural_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t aural_string(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->string_table.count; ++index)
    {
        athena_text_view_t text;
        if (athena_semantic_string(image, index, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static athena_css2_aural_t aural_defaults(void)
{
    athena_css2_aural_t value;
    memset(&value, 0, sizeof(value));
    value.voice_family_id = ATHENA_INVALID_ID16;
    value.play_during_id = ATHENA_INVALID_ID16;
    value.cue_before_id = ATHENA_INVALID_ID16;
    value.cue_after_id = ATHENA_INVALID_ID16;
    value.volume_q4 = 800u;
    value.value_flags = AURAL_DEFAULT_FLAGS;
    value.keyword_values = AURAL_DEFAULT_KEYWORDS;
    value.pitch_range = 50u;
    value.richness = 50u;
    value.stress = 50u;
    return value;
}

static int aural_check_record(const athena_semantic_image_t* image, uint16_t target,
    const athena_css2_aural_t* expected)
{
    athena_css2_aural_t actual;
    const uint16_t node = aural_node(image, target_ids[target]);
    if (node == ATHENA_INVALID_ID16 || athena_css2_aural(image, node, &actual) != ATHENA_STATUS_SUCCESS)
        return 0;
    if (memcmp(&actual, expected, sizeof(actual)) != 0)
    {
        printf("CSS2 aural record mismatch: %s\n", target_ids[target]);
        return 0;
    }
    return 1;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    athena_config_t session;
    athena_feature_extension_t extension;
    uint16_t index;
    if (argc != 2) return 1;
    AURAL_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_AURAL) != 0u);
    AURAL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    AURAL_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    AURAL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    AURAL_CHECK(semantic.nodes.count == 76u && semantic.rules.count == 33u &&
        frame.layout.boxes.count == 31u && frame.layout.texts.count == 28u &&
        frame.layout.glyphs.count == 28u && frame.commands.count == 28u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        AURAL_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            AURAL_CHECK(requirements.required_features[index] == 0u);
            AURAL_CHECK(requirements.optional_features[index] == (index == 1u ? 8u : 0u));
        }
    }
    {
        athena_package_section_t section;
        AURAL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_AURAL, &section) != 0u);
        AURAL_CHECK(section.count == 32u && section.stride == 40u && section.version == 1u &&
            section.flags == 0u);
    }
    for (index = 0u; index < AURAL_TARGET_COUNT; ++index)
    {
        athena_css2_aural_t expected = aural_defaults();
        expected.node_index = aural_node(&semantic, target_ids[index]);
        AURAL_CHECK(expected.node_index != ATHENA_INVALID_ID16);
        if (index == 1u)
        {
            expected.azimuth_q1 = 1800;
            expected.value_flags = ATHENA_CSS2_AURAL_AZIMUTH_BEHIND |
                ATHENA_CSS2_AURAL_ELEVATION_KEYWORD | ATHENA_CSS2_AURAL_PITCH_KEYWORD |
                ATHENA_CSS2_AURAL_SPEECH_RATE_KEYWORD;
            expected.keyword_values = 0x2033u;
        }
        else if (index == 2u)
        {
            expected.pause_before_q4 = 1600u;
            expected.pause_after_q4 = 24000u;
            expected.pitch_q4 = 32000u;
            expected.speech_rate = 240u;
            expected.volume_q4 = 1200u;
            expected.value_flags = 0x0304u;
            expected.keyword_values = 0x2500u;
        }
        else if (index == 3u)
        {
            expected.pause_before_q4 = 400u;
            expected.pause_after_q4 = 800u;
            expected.value_flags = 0x0F03u;
            expected.pitch_range = 60u;
            expected.richness = 80u;
            expected.stress = 70u;
        }
        else if (index == 4u)
        {
            expected.voice_family_id = aural_string(&semantic, "\"serene\", sans-serif");
            expected.play_during_id = aural_string(&semantic, "url(\"ambient.wav\")");
            expected.cue_before_id = aural_string(&semantic, "url(\"before.wav\")");
            expected.cue_after_id = aural_string(&semantic, "url(\"after.wav\")");
            expected.value_flags = 0x0F30u;
            AURAL_CHECK(expected.voice_family_id != ATHENA_INVALID_ID16 &&
                expected.play_during_id != ATHENA_INVALID_ID16 &&
                expected.cue_before_id != ATHENA_INVALID_ID16 && expected.cue_after_id != ATHENA_INVALID_ID16);
        }
        else if (index == 5u)
        {
            expected.volume_q4 = 0u;
            expected.value_flags = 0x0F80u;
            expected.keyword_values = 0x2544u;
            expected.speak = ATHENA_CSS2_AURAL_SPEAK_SPELL_OUT;
            expected.speak_header = 1u;
            expected.speak_numeral = 1u;
            expected.speak_punctuation = 1u;
        }
        else if (index == 6u)
        {
            expected.voice_family_id = aural_string(&semantic, "parent-voice");
            expected.play_during_id = aural_string(&semantic, "url(\"parent.wav\")");
            expected.cue_before_id = aural_string(&semantic, "url(\"parent-before.wav\")");
            expected.cue_after_id = aural_string(&semantic, "url(\"parent-after.wav\")");
            expected.pause_before_q4 = 160u;
            expected.pause_after_q4 = 320u;
            expected.volume_q4 = 960u;
            expected.value_flags = 0x0F10u;
            expected.keyword_values = 0x5912u;
            expected.pitch_range = 10u;
            expected.richness = 30u;
            expected.stress = 40u;
            expected.speak = ATHENA_CSS2_AURAL_SPEAK_LITERAL_PUNCTUATION;
            expected.speak_header = 1u;
            expected.speak_numeral = 1u;
            expected.speak_punctuation = 1u;
        }
        else if (index == 7u)
        {
            expected.volume_q4 = 160u;
            expected.richness = 90u;
            expected.speak = ATHENA_CSS2_AURAL_SPEAK_NONE;
        }
        else if (index == 8u)
        {
            expected.pause_before_q4 = 160u;
            expected.pause_after_q4 = 320u;
            expected.pitch_q4 = 3200u;
            expected.speech_rate = 180u;
            expected.volume_q4 = 640u;
            expected.azimuth_q1 = 200;
            expected.elevation_q1 = 100;
            expected.value_flags = 0u;
            expected.keyword_values = 0u;
            expected.richness = 60u;
        }
        AURAL_CHECK(aural_check_record(&semantic, index, &expected));
    }
    {
        athena_package_section_t section;
        athena_css2_aural_t original;
        athena_css2_aural_t changed;
        athena_css2_aural_t query;
        uint8_t* records;
        AURAL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_AURAL, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        changed = original;
        changed.reserved = 1u;
        memcpy(records, &changed, sizeof(changed));
        AURAL_CHECK(athena_css2_aural(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        AURAL_CHECK(athena_css2_aural(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
        memcpy(&original, records + sizeof(original), sizeof(original));
        changed = original;
        changed.node_index = 1u;
        memcpy(records + sizeof(changed), &changed, sizeof(changed));
        AURAL_CHECK(athena_css2_aural(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records + sizeof(original), &original, sizeof(original));
        AURAL_CHECK(athena_css2_aural(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    AURAL_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_AURAL, 0u) ==
        ATHENA_STATUS_SUCCESS);
    AURAL_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    AURAL_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_AURAL, 1u) ==
        ATHENA_STATUS_SUCCESS);
    AURAL_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    AURAL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    printf("CSS2 aural: all properties, shorthand, inheritance, media and switches: success\n");
    return 0;
}
