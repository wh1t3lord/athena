#include "../../support/render_test.h"

#define FONT_CHECK(expression) \
    if (!(expression)) { printf("CSS1 font check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FONT_PACKAGE_CAPACITY 40960u

static athena_status_t font_load(const char* path, athena_package_t* package,
    athena_semantic_image_t* image, uint8_t* bytes)
{
    athena_test_render_io_t io;
    athena_package_reader_t reader;
    FILE* file = fopen(path, "rb");
    size_t file_size;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    file_size = fread(bytes, 1u, FONT_PACKAGE_CAPACITY, file);
    fclose(file);
    if (file_size == 0u || file_size > FONT_PACKAGE_CAPACITY)
        return ATHENA_STATUS_IO_ERROR;
    memset(&io, 0, sizeof(io));
    io.bytes = bytes;
    io.size = (uint32_t)file_size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = &io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    {
        const athena_status_t status = athena_package_load(&reader, package);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (package->read_calls != 2u) return ATHENA_STATUS_IO_ERROR;
    return athena_semantic_open(package, image);
}

static int font_view(athena_text_view_t view, const char* expected)
{
    const size_t size = strlen(expected);
    return view.size == size && memcmp(view.data, expected, size) == 0;
}

static uint16_t font_index(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    const size_t size = strlen(id);
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) &&
            text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int font_case(const athena_semantic_image_t* image, const char* id,
    const char* family, uint16_t weight)
{
    athena_css1_font_t font;
    athena_text_view_t text;
    const uint16_t index = font_index(image, id);
    FONT_CHECK(index != ATHENA_INVALID_ID16);
    FONT_CHECK(athena_css1_font(image, index, &font) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(font.weight == weight && font.reserved == 0u);
    FONT_CHECK(athena_css1_font_family(image, index, &text) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(font_view(text, family));
    return 0;
}

static int font_size_case(const athena_semantic_image_t* image, const char* id,
    uint16_t expected_q4)
{
    athena_css1_font_size_t size;
    const uint16_t index = font_index(image, id);
    FONT_CHECK(index != ATHENA_INVALID_ID16);
    FONT_CHECK(athena_css1_font_size(image, index, &size) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(size.size_q4 == expected_q4 && size.reserved[0] == 0u &&
        size.reserved[1] == 0u);
    return 0;
}

static int font_style_case(const athena_semantic_image_t* image, const char* id,
    uint16_t style, uint16_t variant)
{
    uint16_t actual_style, actual_variant;
    const uint16_t index = font_index(image, id);
    FONT_CHECK(index != ATHENA_INVALID_ID16);
    FONT_CHECK(athena_css1_font_style(image, index, &actual_style, &actual_variant) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(actual_style == style && actual_variant == variant);
    return 0;
}

static int shorthand_case(const athena_semantic_image_t* image, const char* id,
    const char* family, uint16_t weight, uint16_t style, uint16_t variant,
    uint16_t size_q4, uint16_t height_q4, uint16_t number_q8, uint16_t flags)
{
    athena_css1_font_t font;
    athena_css1_font_size_t size;
    athena_css1_line_height_t height;
    athena_text_view_t text;
    const uint16_t index = font_index(image, id);
    FONT_CHECK(index != ATHENA_INVALID_ID16);
    FONT_CHECK(athena_css1_font(image, index, &font) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(font.weight == weight && font.reserved == (style | variant));
    FONT_CHECK(athena_css1_font_family(image, index, &text) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(font_view(text, family));
    FONT_CHECK(athena_css1_font_size(image, index, &size) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(size.size_q4 == size_q4);
    FONT_CHECK(athena_css1_line_height(image, index, &height) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(height.node_index == index && height.height_q4 == height_q4 &&
        height.number_q8 == number_q8 && height.flags == flags);
    return 0;
}

static int layout_height_case(const athena_layout_image_t* layout,
    const athena_semantic_image_t* image, const char* id, float expected)
{
    const uint16_t node_index = font_index(image, id);
    uint16_t index;
    FONT_CHECK(node_index != ATHENA_INVALID_ID16);
    for (index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        FONT_CHECK(athena_layout_box(layout, index, &box) != 0u);
        if (box.node_index == node_index)
        {
            FONT_CHECK(box.height == expected);
            return 0;
        }
    }
    return 1;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[FONT_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_semantic_image_t image = {0};
    athena_layout_image_t layout = {0};
    athena_css1_font_t font;
    athena_config_t config;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    FONT_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_FONT) != 0u);
    FONT_CHECK(font_load(argv[1], &package, &image, bytes) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_layout_open(&package, 0, &layout) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_css1_font(&image, 0u, &font) == ATHENA_STATUS_INVALID_ARGUMENT);
    FONT_CHECK(font_case(&image, "root", "\"Times New Roman\"", 400u) == 0);
    FONT_CHECK(font_case(&image, "numeric", "Arial, sans-serif", 600u) == 0);
    FONT_CHECK(font_case(&image, "bold", "\"Times New Roman\"", 700u) == 0);
    FONT_CHECK(font_case(&image, "child-bolder", "\"Times New Roman\"", 500u) == 0);
    FONT_CHECK(font_case(&image, "child-lighter", "\"Times New Roman\"", 400u) == 0);
    FONT_CHECK(font_case(&image, "child-bolder-700", "\"Times New Roman\"", 800u) == 0);
    FONT_CHECK(font_case(&image, "child-lighter-700", "\"Times New Roman\"", 700u) == 0);
    FONT_CHECK(font_case(&image, "child-bolder-900", "\"Times New Roman\"", 900u) == 0);
    FONT_CHECK(font_case(&image, "family", "\"Courier New\", monospace", 400u) == 0);
    FONT_CHECK(font_case(&image, "generic", "monospace", 400u) == 0);
    FONT_CHECK(font_case(&image, "inherited", "Georgia, serif", 800u) == 0);
    FONT_CHECK(font_case(&image, "inherited-child", "Georgia, serif", 800u) == 0);
    FONT_CHECK(font_style_case(&image, "style-parent", ATHENA_CSS1_FONT_STYLE_ITALIC,
        ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS) == 0);
    FONT_CHECK(font_style_case(&image, "style-inherit", ATHENA_CSS1_FONT_STYLE_ITALIC,
        ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS) == 0);
    FONT_CHECK(font_style_case(&image, "variant-inherit", ATHENA_CSS1_FONT_STYLE_ITALIC,
        ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS) == 0);
    FONT_CHECK(font_style_case(&image, "style-italic", ATHENA_CSS1_FONT_STYLE_ITALIC,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_style_case(&image, "style-oblique", ATHENA_CSS1_FONT_STYLE_OBLIQUE,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_style_case(&image, "style-normal", ATHENA_CSS1_FONT_STYLE_NORMAL,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_style_case(&image, "variant-small-caps", ATHENA_CSS1_FONT_STYLE_NORMAL,
        ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS) == 0);
    FONT_CHECK(font_style_case(&image, "variant-normal", ATHENA_CSS1_FONT_STYLE_NORMAL,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_style_case(&image, "style-invalid", ATHENA_CSS1_FONT_STYLE_NORMAL,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_style_case(&image, "variant-invalid", ATHENA_CSS1_FONT_STYLE_NORMAL,
        ATHENA_CSS1_FONT_VARIANT_NORMAL) == 0);
    FONT_CHECK(font_size_case(&image, "size-parent", 384u) == 0);
    FONT_CHECK(font_size_case(&image, "size-inherit", 384u) == 0);
    FONT_CHECK(font_size_case(&image, "size-xx-small", 144u) == 0);
    FONT_CHECK(font_size_case(&image, "size-x-small", 160u) == 0);
    FONT_CHECK(font_size_case(&image, "size-small", 208u) == 0);
    FONT_CHECK(font_size_case(&image, "size-medium", 256u) == 0);
    FONT_CHECK(font_size_case(&image, "size-large", 288u) == 0);
    FONT_CHECK(font_size_case(&image, "size-x-large", 384u) == 0);
    FONT_CHECK(font_size_case(&image, "size-xx-large", 512u) == 0);
    FONT_CHECK(font_size_case(&image, "size-smaller", 208u) == 0);
    FONT_CHECK(font_size_case(&image, "size-larger", 288u) == 0);
    FONT_CHECK(font_size_case(&image, "size-px", 288u) == 0);
    FONT_CHECK(font_size_case(&image, "size-pt", 256u) == 0);
    FONT_CHECK(font_size_case(&image, "size-pc", 256u) == 0);
    FONT_CHECK(font_size_case(&image, "size-mm", 605u) == 0);
    FONT_CHECK(font_size_case(&image, "size-cm", 605u) == 0);
    FONT_CHECK(font_size_case(&image, "size-in", 1536u) == 0);
    FONT_CHECK(font_size_case(&image, "size-em", 384u) == 0);
    FONT_CHECK(font_size_case(&image, "size-ex", 192u) == 0);
    FONT_CHECK(font_size_case(&image, "size-percent", 307u) == 0);
    FONT_CHECK(font_size_case(&image, "size-zero", 0u) == 0);
    FONT_CHECK(font_size_case(&image, "size-cascade", 384u) == 0);
    FONT_CHECK(font_size_case(&image, "size-cascade-inherit", 256u) == 0);
    FONT_CHECK(font_size_case(&image, "size-invalid", 256u) == 0);
    FONT_CHECK(font_case(&image, "invalid", "\"Times New Roman\"", 400u) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-parent", "\"Courier New\", monospace", 700u,
        ATHENA_CSS1_FONT_STYLE_ITALIC, ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS, 320u, 384u, 0u,
        ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-child", "\"Courier New\", monospace", 700u,
        ATHENA_CSS1_FONT_STYLE_ITALIC, ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS, 160u, 384u, 0u,
        ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-defaults", "Arial, sans-serif", 400u, 0u, 0u,
        288u, 288u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-percent", "fantasy", 400u, 0u, 0u,
        307u, 369u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-number", "Georgia, serif", 400u, 0u, 0u,
        384u, 461u, 307u, ATHENA_CSS1_LINE_HEIGHT_NUMBER) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-number-child", "Georgia, serif", 400u, 0u, 0u,
        160u, 192u, 307u, ATHENA_CSS1_LINE_HEIGHT_NUMBER) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-normal", "serif", 400u, 0u,
        ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS, 307u, 369u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-order", "Palatino, serif", 700u,
        ATHENA_CSS1_FONT_STYLE_ITALIC, 0u, 288u, 288u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-length", "sans-serif", 400u, 0u, 0u,
        256u, 299u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-invalid", "\"Times New Roman\"", 400u, 0u, 0u,
        256u, 256u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "line-length", "\"Times New Roman\"", 400u, 0u, 0u,
        320u, 480u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "line-percent", "\"Times New Roman\"", 400u, 0u, 0u,
        320u, 384u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "line-zero", "\"Times New Roman\"", 400u, 0u, 0u,
        256u, 0u, 0u, ATHENA_CSS1_LINE_HEIGHT_NUMBER) == 0);
    FONT_CHECK(shorthand_case(&image, "line-invalid", "\"Times New Roman\"", 400u, 0u, 0u,
        256u, 256u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "line-cascade-inherit", "\"Times New Roman\"", 400u,
        0u, 0u, 256u, 256u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "weight-cascade", "\"Times New Roman\"", 500u,
        0u, 0u, 256u, 256u, 0u, ATHENA_CSS1_LINE_HEIGHT_NORMAL) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-important", "\"Courier New\", monospace", 800u,
        ATHENA_CSS1_FONT_STYLE_ITALIC, ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS, 320u, 480u, 0u,
        ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(shorthand_case(&image, "sh-after", "\"Courier New\", monospace", 700u,
        ATHENA_CSS1_FONT_STYLE_ITALIC, ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS, 320u, 384u, 307u,
        ATHENA_CSS1_LINE_HEIGHT_NUMBER) == 0);
    FONT_CHECK(shorthand_case(&image, "line-relative-cascade", "\"Times New Roman\"", 400u,
        0u, 0u, 320u, 384u, 0u, ATHENA_CSS1_LINE_HEIGHT_LENGTH) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "sh-parent", 24.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "sh-number", 28.8125f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "line-length", 30.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "line-percent", 24.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "line-zero", 0.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "sh-important", 30.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "sh-after", 24.0f) == 0);
    FONT_CHECK(layout_height_case(&layout, &image, "line-relative-cascade", 24.0f) == 0);
    config = athena_config_create();
    FONT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_CSS_1_FONT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_semantic_open_config(&package, &config, &image) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && image.struct_size == 0u);
    FONT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_CSS_1_FONT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_semantic_open_config(&package, &config, &image) == ATHENA_STATUS_SUCCESS);
    printf("CSS1 font: longhands, shorthand, line-height layout, two reads and C99 switches: success\n");
    return 0;
}
