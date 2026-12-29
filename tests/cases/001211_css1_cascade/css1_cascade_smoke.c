#include "../../support/render_test.h"

#define CASCADE_CHECK(expression) \
    if (!(expression)) { printf("CSS1 cascade check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define CASCADE_PACKAGE_CAPACITY 10240u
#define CASCADE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");

typedef struct cascade_case_t
{
    const char* id;
    uint16_t rule;
    uint16_t declaration;
    uint16_t ids;
    uint16_t classes;
    uint16_t tags;
    uint16_t flags;
    uint16_t source;
    uint32_t color;
} cascade_case_t;
static const cascade_case_t cases[] = {
    {"root", 9u, 13u, 0u, 0u, 0u, 0u, 0u, 0x111111FFu},
    {"main", 9u, 13u, 0u, 0u, 0u, 0u, 0u, 0x111111FFu},
    {"target", 10u, 14u, 1u, 2u, 0u, 0u, 0u, 0x010203FFu},
    {"id-only", 12u, 16u, 1u, 0u, 0u, 0u, 0u, 0x040506FFu},
    {"class-pair", 13u, 17u, 0u, 2u, 0u, 0u, 0u, 0x070809FFu},
    {"specificity", 15u, 19u, 1u, 0u, 1u, 0u, 0u, 0x222222FFu},
    {"important", 17u, 21u, 1u, 0u, 0u, 1u, 0u, 0x111111FFu},
    {"order", 20u, 24u, 1u, 0u, 0u, 0u, 0u, 0x222222FFu},
    {"import-order", 21u, 25u, 1u, 0u, 0u, 0u, 0u, 0x020202FFu},
    {"nested-import", 7u, 7u, 1u, 0u, 0u, 0u, 4u, 0x030303FFu},
    {"media-screen", 0u, 0u, 1u, 0u, 0u, 0u, 3u, 0x040405FFu},
    {"media-all", 1u, 1u, 1u, 0u, 0u, 0u, 3u, 0x060607FFu},
    {"media-print", 9u, 13u, 0u, 0u, 0u, 0u, 0u, 0x111111FFu},
    {"media-unknown", 9u, 13u, 0u, 0u, 0u, 0u, 0u, 0x111111FFu},
    {"nested-screen", 4u, 4u, 1u, 0u, 0u, 0u, 3u, 0x090A0BFFu},
    {"nested-print", 9u, 13u, 0u, 0u, 0u, 0u, 0u, 0x111111FFu},
    {"recovery", 22u, 26u, 1u, 0u, 0u, 0u, 0u, 0x0A0B0CFFu},
    {"recovery-after", 23u, 27u, 1u, 0u, 0u, 0u, 0u, 0x0D0E0FFFu}
};

static uint16_t cascade_node(const athena_semantic_image_t* image, const char* id)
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

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[CASCADE_PACKAGE_CAPACITY];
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
    CASCADE_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_CASCADE) != 0u);
    CASCADE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(package.read_calls == 2u);
    CASCADE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(frame.layout.texts.count == 16u && frame.layout.glyphs.count == 16u &&
        frame.layout.boxes.count == 20u && frame.commands.count == 16u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        CASCADE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            CASCADE_CHECK(requirements.required_features[index] == 0u);
            CASCADE_CHECK(requirements.optional_features[index] == (index == 0u ? 128u : 0u));
        }
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_cascade_t value;
        athena_css_rule_t rule;
        athena_layout_box_t box = {0};
        uint16_t box_index = 0u;
        const uint16_t node = cascade_node(&semantic, cases[index].id);
        CASCADE_CHECK(node != ATHENA_INVALID_ID16);
        CASCADE_CHECK(athena_css1_cascade(&semantic, node, &value) == ATHENA_STATUS_SUCCESS);
        CASCADE_CHECK(value.node_index == node && value.rule_index == cases[index].rule &&
            value.declaration_index == cases[index].declaration && value.ids == cases[index].ids &&
            value.classes == cases[index].classes && value.tags == cases[index].tags &&
            value.flags == cases[index].flags && value.reserved == 0u);
        CASCADE_CHECK(athena_css_rule(&semantic, value.rule_index, &rule) != 0u &&
            rule.source_index == cases[index].source);
        for (; box_index < frame.layout.boxes.count; ++box_index)
        {
            if (!athena_layout_box(&frame.layout, box_index, &box)) break;
            if (box.node_index == node) break;
        }
        CASCADE_CHECK(box_index < frame.layout.boxes.count && box.color == cases[index].color);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    CASCADE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_test_render_allocate(&pixels, CASCADE_PIXEL_BYTES, 64u));
    CASCADE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        CASCADE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(stats.command_count == 16u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    CASCADE_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        CASCADE_CHECK(output != 0);
        CASCADE_CHECK(fwrite(pixels.data, 1u, CASCADE_PIXEL_BYTES, output) == CASCADE_PIXEL_BYTES);
        CASCADE_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_cascade_t first;
        athena_css1_cascade_t original;
        athena_css1_cascade_t second;
        athena_css1_cascade_t query;
        uint8_t* records;
        CASCADE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_CASCADE, &section) != 0u && section.count == 21u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        CASCADE_CHECK(athena_css1_cascade(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.declaration_index = ATHENA_INVALID_ID16;
        memcpy(records, &first, sizeof(first));
        CASCADE_CHECK(athena_css1_cascade(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        CASCADE_CHECK(athena_css1_cascade(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        CASCADE_CHECK(athena_css1_cascade(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    CASCADE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_CASCADE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    CASCADE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_CASCADE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CASCADE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 cascade: 18 IDs, 21 records, exact specificity/import/media/recovery, 16 commands: success\n");
    return 0;
}
