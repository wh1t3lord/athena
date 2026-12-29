#include "../../support/render_test.h"

#define FLOAT_CHECK(expression) \
    if (!(expression)) { printf("CSS1 float check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FLOAT_PACKAGE_CAPACITY 16384u
#define FLOAT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");

typedef struct float_case_t { const char* id; uint8_t flags; } float_case_t;
static const float_case_t cases[] = {
    {"root", 0u}, {"case-left", 12u}, {"float-left", 1u}, {"flow-left", 0u},
    {"case-right", 12u}, {"float-right", 2u}, {"flow-right", 0u},
    {"case-auto-left", 12u}, {"float-auto-left", 1u}, {"flow-auto-left", 0u},
    {"case-auto-right", 12u}, {"float-auto-right", 2u}, {"flow-auto-right", 0u},
    {"case-clear-left", 12u}, {"clear-left-float", 1u}, {"clear-left", 4u},
    {"case-clear-right", 12u}, {"clear-right-float", 2u}, {"clear-right", 8u},
    {"case-clear-both", 12u}, {"clear-both-left", 1u}, {"clear-both-right", 2u},
    {"clear-both", 12u}, {"case-float-none", 12u}, {"float-none", 0u},
    {"flow-float-none", 0u}, {"case-clear-none", 12u}, {"clear-none-float", 1u},
    {"clear-none", 0u}, {"case-float-default", 12u}, {"float-parent", 1u},
    {"float-default", 0u}, {"case-clear-inherit", 4u}, {"clear-inherit-float", 1u},
    {"clear-inherit", 4u}, {"case-invalid", 12u}, {"float-invalid", 1u},
    {"clear-invalid", 4u}
};

typedef struct float_geometry_t
{
    const char* id;
    float x;
    float y;
    float width;
    float height;
} float_geometry_t;
static const float_geometry_t geometry[] = {
    {"root", 0.0f, 0.0f, 640.0f, 540.0f},
    {"float-left", 0.0f, 0.0f, 80.0f, 40.0f},
    {"flow-left", 0.0f, 0.0f, 200.0f, 40.0f},
    {"float-right", 120.0f, 40.0f, 80.0f, 40.0f},
    {"flow-right", 0.0f, 40.0f, 200.0f, 40.0f},
    {"float-auto-left", 0.0f, 80.0f, 8.0f, 20.0f},
    {"float-auto-right", 192.0f, 100.0f, 8.0f, 20.0f},
    {"clear-left", 0.0f, 160.0f, 200.0f, 20.0f},
    {"clear-right", 0.0f, 220.0f, 200.0f, 20.0f},
    {"clear-both", 0.0f, 280.0f, 200.0f, 20.0f},
    {"float-none", 0.0f, 300.0f, 80.0f, 40.0f},
    {"clear-none", 0.0f, 360.0f, 200.0f, 20.0f},
    {"float-default", 0.0f, 400.0f, 200.0f, 20.0f},
    {"clear-inherit", 0.0f, 460.0f, 200.0f, 20.0f},
    {"clear-invalid", 0.0f, 520.0f, 200.0f, 20.0f}
};

static uint16_t float_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t float_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[FLOAT_PACKAGE_CAPACITY];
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
    uint16_t wrapped = 0u;
    if (argc < 2 || argc > 3) return 1;
    FLOAT_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_FLOAT) != 0u);
    FLOAT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(package.read_calls == 2u);
    FLOAT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(frame.layout.texts.count == 41u && frame.layout.glyphs.count == 80u &&
        frame.layout.boxes.count == 39u && frame.commands.count == 41u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        FLOAT_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            FLOAT_CHECK(requirements.required_features[index] == 0u);
            FLOAT_CHECK(requirements.optional_features[index] == (index == 0u ? 8u : 0u));
        }
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_float_t value;
        athena_layout_box_t box;
        const uint16_t node = float_node(&semantic, cases[index].id);
        FLOAT_CHECK(node != ATHENA_INVALID_ID16);
        FLOAT_CHECK(athena_css1_float(&semantic, node, &value) == ATHENA_STATUS_SUCCESS);
        FLOAT_CHECK(value.node_index == node && value.flags == cases[index].flags && value.reserved == 0u);
        FLOAT_CHECK(float_box(&frame.layout, node, &box) != 0u);
        FLOAT_CHECK((box.flags & (ATHENA_LAYOUT_FLOAT_LEFT | ATHENA_LAYOUT_FLOAT_RIGHT |
            ATHENA_LAYOUT_CLEAR_LEFT | ATHENA_LAYOUT_CLEAR_RIGHT)) ==
            (uint16_t)((uint16_t)cases[index].flags << 3));
    }
    for (index = 0u; index < sizeof(geometry) / sizeof(geometry[0]); ++index)
    {
        athena_layout_box_t box;
        FLOAT_CHECK(float_box(&frame.layout, float_node(&semantic, geometry[index].id), &box) != 0u);
        FLOAT_CHECK(box.x == geometry[index].x && box.y == geometry[index].y &&
            box.width == geometry[index].width && box.height == geometry[index].height);
    }
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (glyph.codepoint == 99u && (glyph.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) != 0u)
        {
            ++wrapped;
            FLOAT_CHECK((wrapped == 1u && glyph.x == 80.0f && glyph.y == 20.0f) ||
                (wrapped == 2u && glyph.x == 0.0f && glyph.y == 60.0f));
        }
    }
    FLOAT_CHECK(wrapped == 2u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FLOAT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_test_render_allocate(&pixels, FLOAT_PIXEL_BYTES, 64u));
    FLOAT_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        FLOAT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(stats.command_count == 41u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    FLOAT_CHECK(athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        FLOAT_CHECK(output != 0);
        FLOAT_CHECK(fwrite(pixels.data, 1u, FLOAT_PIXEL_BYTES, output) == FLOAT_PIXEL_BYTES);
        FLOAT_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_float_t first;
        athena_css1_float_t original;
        athena_css1_float_t second;
        athena_css1_float_t query;
        uint8_t* records;
        FLOAT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_FLOAT, &section) != 0u && section.count == 40u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        FLOAT_CHECK(athena_css1_float(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = ATHENA_CSS1_FLOAT_LEFT | ATHENA_CSS1_FLOAT_RIGHT;
        memcpy(records, &first, sizeof(first));
        FLOAT_CHECK(athena_css1_float(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        FLOAT_CHECK(athena_css1_float(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        FLOAT_CHECK(athena_css1_float(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    FLOAT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_FLOAT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    FLOAT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_FLOAT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FLOAT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 float: 38 IDs, 40 records, 80 glyphs, two wrapped lines, 41 commands, one draw call: success\n");
    return 0;
}
