#include "../../support/render_test.h"

#define ORIGIN_CHECK(expression) \
    if (!(expression)) { printf("CSS2 origin check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ORIGIN_PACKAGE_CAPACITY 8192u
#define ORIGIN_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define ORIGIN_TARGET_COUNT 9u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_cascade_origin_t) == 16u, "CSS2 origin stride changed");

static const char* const target_ids[ORIGIN_TARGET_COUNT] = {
    "normal", "important", "specificity", "order", "user-important", "ua-important",
    "import-order", "media", "invalid-recovery"
};
static const uint32_t expected_colors[ORIGIN_TARGET_COUNT] = {
    0x010203FFu, 0x1F2021FFu, 0x0A0B0CFFu, 0x28292AFFu, 0x1F2021FFu,
    0x2B2C2DFFu, 0x131415FFu, 0x161718FFu, 0x191A1BFFu
};
static const uint16_t expected_origins[ORIGIN_TARGET_COUNT] = {
    ATHENA_CSS2_ORIGIN_AUTHOR_NORMAL, ATHENA_CSS2_ORIGIN_USER_IMPORTANT,
    ATHENA_CSS2_ORIGIN_AUTHOR_NORMAL, ATHENA_CSS2_ORIGIN_UA_IMPORTANT,
    ATHENA_CSS2_ORIGIN_USER_IMPORTANT, ATHENA_CSS2_ORIGIN_UA_IMPORTANT,
    ATHENA_CSS2_ORIGIN_AUTHOR_NORMAL, ATHENA_CSS2_ORIGIN_AUTHOR_NORMAL,
    ATHENA_CSS2_ORIGIN_AUTHOR_NORMAL
};
static const uint16_t expected_tags[ORIGIN_TARGET_COUNT] = {0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u};

static uint16_t origin_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t origin_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ORIGIN_PACKAGE_CAPACITY];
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
    if (argc < 2 || argc > 3) return 1;
    ORIGIN_CHECK(athena_feature_set_contains_extension(&extensions,
        ATHENA_FEATURE_CSS_2_CASCADE_ORIGINS) != 0u);
    ORIGIN_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(package.read_calls == 2u);
    ORIGIN_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(semantic.nodes.count == 38u && semantic.rules.count == 21u &&
        frame.layout.boxes.count == 12u && frame.layout.texts.count == ORIGIN_TARGET_COUNT &&
        frame.layout.glyphs.count == ORIGIN_TARGET_COUNT && frame.commands.count == ORIGIN_TARGET_COUNT &&
        frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        ORIGIN_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            ORIGIN_CHECK(requirements.required_features[index] == 0u);
            ORIGIN_CHECK(requirements.optional_features[index] == (index == 0u ? 1024u : 0u));
        }
    }
    for (index = 0u; index < ORIGIN_TARGET_COUNT; ++index)
    {
        const uint16_t node = origin_node(&semantic, target_ids[index]);
        athena_css2_cascade_origin_t origin;
        uint16_t text_index;
        uint8_t found = 0u;
        ORIGIN_CHECK(node != ATHENA_INVALID_ID16);
        ORIGIN_CHECK(athena_css2_cascade_origin(&semantic, node, &origin) == ATHENA_STATUS_SUCCESS);
        ORIGIN_CHECK(origin.node_index == node && origin.origin == expected_origins[index] &&
            origin.ids == 1u && origin.classes == 0u && origin.tags == expected_tags[index]);
        if (expected_origins[index] >= ATHENA_CSS2_ORIGIN_AUTHOR_IMPORTANT)
        {
            ORIGIN_CHECK(origin.flags == ATHENA_CSS1_CASCADE_IMPORTANT);
        }
        else
        {
            ORIGIN_CHECK(origin.flags == 0u);
        }
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            ORIGIN_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            if (origin_text_owner(&semantic, &text) != node) continue;
            ORIGIN_CHECK(text.color == expected_colors[index] && text.glyph_count == 1u);
            found = 1u;
            break;
        }
        ORIGIN_CHECK(found != 0u);
    }
    {
        athena_package_section_t section;
        athena_css2_cascade_origin_t first;
        athena_css2_cascade_origin_t original;
        athena_css2_cascade_origin_t second;
        athena_css2_cascade_origin_t query;
        uint8_t* records;
        ORIGIN_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_CASCADE_ORIGINS, &section) != 0u);
        ORIGIN_CHECK(section.count == 13u && section.stride == 16u && section.version == 1u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.origin = 7u;
        memcpy(records, &first, sizeof(first));
        ORIGIN_CHECK(athena_css2_cascade_origin(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        ORIGIN_CHECK(athena_css2_cascade_origin(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        ORIGIN_CHECK(athena_css2_cascade_origin(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ORIGIN_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_test_render_allocate(&pixels, ORIGIN_PIXEL_BYTES, 64u));
    ORIGIN_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ORIGIN_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(stats.command_count == ORIGIN_TARGET_COUNT && stats.batch_count == 1u &&
        stats.draw_call_count == 1u);
    ORIGIN_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        ORIGIN_CHECK(output != 0);
        ORIGIN_CHECK(fwrite(pixels.data, 1u, ORIGIN_PIXEL_BYTES, output) == ORIGIN_PIXEL_BYTES);
        ORIGIN_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    ORIGIN_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_2_CASCADE_ORIGINS, 0u) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    ORIGIN_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_2_CASCADE_ORIGINS, 1u) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ORIGIN_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 cascade origins: author/user/UA important, specificity, imports, media, recovery: success\n");
    return 0;
}
