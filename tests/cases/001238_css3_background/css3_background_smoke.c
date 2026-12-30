#include "../../support/render_test.h"

#define BACKGROUND_CHECK(expression) \
    if (!(expression)) { printf("CSS3 background check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BACKGROUND_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_background_layer_t) == 32u, "CSS3 background layer stride changed");

static uint16_t background_node(const athena_semantic_image_t* image, const char* id)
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

static uint8_t gradient_channel(uint8_t start, uint8_t end, float amount)
{
    float value = (float)start + ((float)end - (float)start) * amount;
    if (value < 0.0f) value = 0.0f;
    if (value > 255.0f) value = 255.0f;
    return (uint8_t)(value + 0.5f);
}

static uint8_t blend_channel(uint8_t source, uint8_t destination, uint8_t alpha)
{
    return (uint8_t)(((uint16_t)source * alpha + (uint16_t)destination * (255u - alpha) + 127u) / 255u);
}

static uint32_t expected_gradient(const athena_css3_background_layer_t* layer,
    const athena_paint_command_t* command, uint16_t x, uint16_t y)
{
    const float nx = ((float)x + 0.5f - command->x) / command->width;
    const float ny = ((float)y + 0.5f - command->y) / command->height;
    float amount = layer->direction == ATHENA_CSS3_BACKGROUND_TO_RIGHT ? nx :
        layer->direction == ATHENA_CSS3_BACKGROUND_TO_BOTTOM ? ny :
        layer->direction == ATHENA_CSS3_BACKGROUND_TO_BOTTOM_RIGHT ? (nx + ny) * 0.5f :
            (nx + 1.0f - ny) * 0.5f;
    if (amount < 0.0f) amount = 0.0f;
    if (amount > 1.0f) amount = 1.0f;
    return ((uint32_t)gradient_channel((uint8_t)(layer->start_rgba >> 24u),
        (uint8_t)(layer->end_rgba >> 24u), amount) << 24u) |
        ((uint32_t)gradient_channel((uint8_t)(layer->start_rgba >> 16u),
            (uint8_t)(layer->end_rgba >> 16u), amount) << 16u) |
        ((uint32_t)gradient_channel((uint8_t)(layer->start_rgba >> 8u),
            (uint8_t)(layer->end_rgba >> 8u), amount) << 8u) |
        gradient_channel((uint8_t)layer->start_rgba, (uint8_t)layer->end_rgba, amount);
}

static uint32_t blend_backdrop(uint32_t color)
{
    const uint8_t alpha = (uint8_t)color;
    return ((uint32_t)blend_channel((uint8_t)(color >> 24u), 17u, alpha) << 24u) |
        ((uint32_t)blend_channel((uint8_t)(color >> 16u), 17u, alpha) << 16u) |
        ((uint32_t)blend_channel((uint8_t)(color >> 8u), 17u, alpha) << 8u) |
        blend_channel(255u, 255u, alpha);
}

static uint32_t pixel_at(const athena_test_render_buffer_t* pixels, uint16_t x, uint16_t y)
{
    const uint8_t* data = pixels->data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
    return ((uint32_t)data[0] << 24u) | ((uint32_t)data[1] << 16u) |
        ((uint32_t)data[2] << 8u) | data[3];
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
    BACKGROUND_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BACKGROUND_3));
    BACKGROUND_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    BACKGROUND_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(semantic.nodes.count == 26u && semantic.rules.count == 8u &&
        frame.layout.texts.count == 5u && frame.layout.glyphs.count == 5u);
    {
        athena_package_feature_extensions_t requirements;
        BACKGROUND_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            BACKGROUND_CHECK(requirements.required_features[index] == 0u);
            BACKGROUND_CHECK(requirements.optional_features[index] == (index == 1u ? 8192u : 0u));
        }
    }
    {
        static const char* const ids[] = {"root", "right", "bottom", "diagonal", "layers", "alpha"};
        static const uint16_t counts[] = {1u, 1u, 1u, 1u, 3u, 1u};
        for (uint16_t index = 0u; index < 6u; ++index)
        {
            athena_package_section_view_t layers;
            BACKGROUND_CHECK(athena_css3_background_layers(&semantic, background_node(&semantic, ids[index]),
                0, &layers) == ATHENA_STATUS_SUCCESS);
            BACKGROUND_CHECK(layers.count == counts[index] && layers.stride == 32u);
        }
    }
    {
        athena_package_section_t section;
        BACKGROUND_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BACKGROUND_3, &section));
        BACKGROUND_CHECK(section.count == 8u && section.stride == 32u && section.version == 1u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_background_layer_t layer;
            BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, index, 0, &layer) == ATHENA_STATUS_SUCCESS);
            static const uint16_t expected_layers[] = {0u, 0u, 0u, 0u, 0u, 1u, 2u, 0u};
            BACKGROUND_CHECK(layer.layer_index == expected_layers[index]);
            if ((layer.flags & ATHENA_CSS3_BACKGROUND_SOLID) == 0u)
            {
                BACKGROUND_CHECK((layer.flags & ATHENA_CSS3_BACKGROUND_LINEAR_GRADIENT) != 0u);
            }
            if (index == 1u)
            {
                BACKGROUND_CHECK(layer.origin == 2u && layer.clip == 0u && layer.direction == 0u);
            }
            else if (index == 2u)
            {
                BACKGROUND_CHECK(layer.size_kind == 1u && layer.direction == 1u);
            }
            else if (index == 3u)
            {
                BACKGROUND_CHECK(layer.size_kind == 3u && layer.size_width == 64.0f &&
                    layer.size_height == 64.0f && layer.direction == 2u);
            }
            else if (index >= 4u && index <= 6u)
            {
                BACKGROUND_CHECK(layer.origin == 2u && layer.clip == 2u);
            }
            else if (index == 7u)
            {
                BACKGROUND_CHECK((layer.flags & ATHENA_CSS3_BACKGROUND_ALPHA) != 0u &&
                    layer.size_kind == ATHENA_CSS3_BACKGROUND_SIZE_CONTAIN &&
                    layer.direction == ATHENA_CSS3_BACKGROUND_TO_TOP_RIGHT);
            }
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_background_layer_t layer;
        athena_package_section_view_t layers;
        BACKGROUND_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_BACKGROUND_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, 0u, &extension, &layer) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BACKGROUND_CHECK(athena_css3_background_layers(&semantic, 0u, &extension, &layers) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BACKGROUND_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_BACKGROUND_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, 0u, &extension, &layer) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css3_background_layer_t first, original, query;
        uint8_t* records;
        BACKGROUND_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BACKGROUND_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.flags = 0u;
        memcpy(records, &first, sizeof(first));
        BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BACKGROUND_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_test_render_allocate(&pixels, BACKGROUND_PIXEL_BYTES, 64u));
    BACKGROUND_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        BACKGROUND_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(stats.command_count == 13u && stats.batch_count == 12u && stats.draw_call_count == 12u);
    for (uint16_t index = 0u; index < frame.commands.count; ++index)
    {
        athena_paint_command_t command;
        athena_css3_background_layer_t layer;
        BACKGROUND_CHECK(athena_paint_command(&frame, index, &command));
        if (command.kind != ATHENA_PAINT_LINEAR_GRADIENT || command.source_index == 6u) continue;
        BACKGROUND_CHECK(athena_css3_background_layer_at(&semantic, command.source_index, 0, &layer) ==
            ATHENA_STATUS_SUCCESS);
        const uint16_t x0 = (uint16_t)command.x;
        const uint16_t y0 = (uint16_t)command.y;
        const uint16_t x1 = (uint16_t)(command.x + command.width - 1.0f);
        const uint16_t y1 = (uint16_t)(command.y + command.height - 1.0f);
        const uint32_t first = expected_gradient(&layer, &command, x0, y0);
        const uint32_t last = expected_gradient(&layer, &command, x1, y1);
        BACKGROUND_CHECK(pixel_at(&pixels, x0, y0) == ((layer.flags & ATHENA_CSS3_BACKGROUND_ALPHA) != 0u ?
            blend_backdrop(first) : first));
        BACKGROUND_CHECK(pixel_at(&pixels, x1, y1) == ((layer.flags & ATHENA_CSS3_BACKGROUND_ALPHA) != 0u ?
            blend_backdrop(last) : last));
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BACKGROUND_CHECK(output != 0);
        BACKGROUND_CHECK(fwrite(pixels.data, 1u, BACKGROUND_PIXEL_BYTES, output) == BACKGROUND_PIXEL_BYTES);
        BACKGROUND_CHECK(fclose(output) == 0);
    }
    BACKGROUND_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 background: gradients, layers, origin/clip/size and section 88: success\n");
    return 0;
}
