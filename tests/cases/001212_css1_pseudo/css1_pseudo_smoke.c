#include "../../support/render_test.h"

#define PSEUDO_CHECK(expression) \
    if (!(expression)) { printf("CSS1 pseudo check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PSEUDO_PACKAGE_CAPACITY 8192u
#define PSEUDO_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#if defined(_MSC_VER) && _MSC_VER < 1900
    #define PSEUDO_SNPRINTF _snprintf
#else
    #define PSEUDO_SNPRINTF snprintf
#endif

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");

static uint16_t pseudo_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t pseudo_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

static int pseudo_run(const char* path, uint8_t state, const char* output_path)
{
    static const char* const ids[] = {"root", "paragraph", "inline", "anchor", "named",
        "class-link", "external"};
    static const uint32_t expected[3][3] = {
        {0x0A0B0CFFu, 0x0A0B0CFFu, 0x0A0B0CFFu},
        {0x0D0E0FFFu, 0x0D0E0FFFu, 0x161718FFu},
        {0x101112FFu, 0x0A0B0CFFu, 0x0A0B0CFFu}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[PSEUDO_PACKAGE_CAPACITY];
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
    uint16_t index;
    PSEUDO_CHECK(state < 3u);
    PSEUDO_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_PSEUDO) != 0u);
    PSEUDO_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(package.read_calls == 2u);
    PSEUDO_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(frame.layout.texts.count == 11u && frame.layout.glyphs.count == 43u &&
        frame.layout.boxes.count == 8u && frame.commands.count == 11u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        PSEUDO_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            PSEUDO_CHECK(requirements.required_features[index] == 0u);
            PSEUDO_CHECK(requirements.optional_features[index] == (index == 0u ? 384u : 0u));
        }
    }
    for (index = 0u; index < 7u; ++index)
    {
        athena_css1_pseudo_t pseudo;
        athena_css1_cascade_t cascade;
        const uint16_t node = pseudo_node(&semantic, ids[index]);
        const uint32_t color = (index < 3u || index == 4u) ? 0x111111FFu :
            index == 3u ? expected[state][0] : index == 5u ? expected[state][1] : expected[state][2];
        PSEUDO_CHECK(node != ATHENA_INVALID_ID16);
        PSEUDO_CHECK(athena_css1_pseudo(&semantic, node, &pseudo) == ATHENA_STATUS_SUCCESS);
        PSEUDO_CHECK(pseudo.node_index == node && pseudo.reserved == 0u);
        if (index >= 3u)
        {
            PSEUDO_CHECK(pseudo.first_line_color == color && pseudo.first_letter_color == color);
        }
        PSEUDO_CHECK(athena_css1_cascade(&semantic, node, &cascade) == ATHENA_STATUS_SUCCESS);
        if (index == 1u)
        {
            PSEUDO_CHECK(pseudo.first_line_color == 0x010203FFu &&
                pseudo.first_letter_color == 0x040506FFu &&
                pseudo.first_line_rule == 3u && pseudo.first_letter_rule == 4u);
        }
        else if (index == 2u)
        {
            PSEUDO_CHECK(pseudo.first_line_color == 0x070809FFu &&
                pseudo.first_letter_color == 0x070809FFu &&
                pseudo.first_line_rule == 5u && pseudo.first_letter_rule == ATHENA_INVALID_ID16);
        }
        else
        {
            PSEUDO_CHECK(pseudo.first_line_rule == ATHENA_INVALID_ID16 &&
                pseudo.first_letter_rule == ATHENA_INVALID_ID16);
        }
        if (index == 0u || index == 2u)
        {
            PSEUDO_CHECK(cascade.rule_index == 1u && cascade.ids == 0u &&
                cascade.classes == 0u && cascade.tags == 0u);
        }
        else if (index == 1u)
        {
            PSEUDO_CHECK(cascade.rule_index == 1u && cascade.ids == 0u &&
                cascade.classes == 0u && cascade.tags == 0u);
        }
        else if (index == 6u)
        {
            PSEUDO_CHECK(cascade.rule_index == (state == 1u ? 10u : 6u) &&
                cascade.ids == 0u && cascade.classes == (state == 1u ? 2u : 1u) && cascade.tags == 1u);
        }
        else if (index == 4u)
        {
            PSEUDO_CHECK(cascade.rule_index == 1u && cascade.ids == 0u &&
                cascade.classes == 0u && cascade.tags == 0u);
        }
        else
        {
            PSEUDO_CHECK(cascade.rule_index == (state == 1u ? 7u :
                state == 2u && index != 3u ? 6u : state == 0u ? 6u : 8u) &&
                cascade.ids == 0u && cascade.classes == 1u &&
                cascade.tags == (state == 1u ? 0u : 1u));
        }
    }
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        PSEUDO_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
        const uint16_t owner = pseudo_text_owner(&semantic, &text);
        if (owner == pseudo_node(&semantic, "paragraph"))
        {
            if (index == 0u) PSEUDO_CHECK(text.color == 0x040506FFu && text.glyph_count == 1u);
            else if (index < 3u) PSEUDO_CHECK(text.color == 0x010203FFu);
            else PSEUDO_CHECK(text.color == 0x111111FFu);
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PSEUDO_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_test_render_allocate(&pixels, PSEUDO_PIXEL_BYTES, 64u));
    PSEUDO_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PSEUDO_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(stats.command_count == 11u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    PSEUDO_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (output_path != 0)
    {
        FILE* output = fopen(output_path, "wb");
        PSEUDO_CHECK(output != 0);
        PSEUDO_CHECK(fwrite(pixels.data, 1u, PSEUDO_PIXEL_BYTES, output) == PSEUDO_PIXEL_BYTES);
        PSEUDO_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_pseudo_t first;
        athena_css1_pseudo_t original;
        athena_css1_pseudo_t second;
        athena_css1_pseudo_t query;
        uint8_t* records;
        PSEUDO_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_PSEUDO, &section) != 0u && section.count == 9u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        PSEUDO_CHECK(athena_css1_pseudo(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.first_line_rule = 0u;
        memcpy(records, &first, sizeof(first));
        PSEUDO_CHECK(athena_css1_pseudo(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        PSEUDO_CHECK(athena_css1_pseudo(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        PSEUDO_CHECK(athena_css1_pseudo(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    PSEUDO_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_PSEUDO, 0u) ==
        ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    PSEUDO_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_PSEUDO, 1u) ==
        ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PSEUDO_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    return 0;
}

int main(int argc, char** argv)
{
    char output[1024];
    static const char* const names[] = {"link", "visited", "active"};
    uint8_t state;
    if (argc < 4 || argc > 5) return 1;
    for (state = 0u; state < 3u; ++state)
    {
        const char* path = 0;
        if (argc == 5)
        {
            const int size = PSEUDO_SNPRINTF(output, sizeof(output), "%s/%s.rgba", argv[4], names[state]);
            if (size < 0 || (size_t)size >= sizeof(output)) return 1;
            path = output;
        }
        if (pseudo_run(argv[state + 1], state, path) != 0) return 1;
    }
    printf("CSS1 pseudo: first-line/first-letter and link/visited/active variants, 11 commands: success\n");
    return 0;
}
