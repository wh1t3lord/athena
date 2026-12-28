#include "../../support/render_test.h"

#define FONT_CHECK(expression) \
    if (!(expression)) { printf("CSS1 font check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static athena_status_t font_load(const char* path, athena_package_t* package,
    athena_semantic_image_t* image, uint8_t* bytes)
{
    athena_test_render_io_t io;
    athena_package_reader_t reader;
    FILE* file = fopen(path, "rb");
    size_t file_size;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    file_size = fread(bytes, 1u, ATHENA_TEST_RENDER_PACKAGE_CAPACITY, file);
    fclose(file);
    if (file_size == 0u || file_size > ATHENA_TEST_RENDER_PACKAGE_CAPACITY)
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

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_semantic_image_t image = {0};
    athena_css1_font_t font;
    athena_config_t config;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    FONT_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_FONT) != 0u);
    FONT_CHECK(font_load(argv[1], &package, &image, bytes) == ATHENA_STATUS_SUCCESS);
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
    config = athena_config_create();
    FONT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_CSS_1_FONT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_semantic_open_config(&package, &config, &image) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && image.struct_size == 0u);
    FONT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_CSS_1_FONT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_semantic_open_config(&package, &config, &image) == ATHENA_STATUS_SUCCESS);
    printf("CSS1 font: family/weight, numeric-step relative values, two reads and C99 switches: success\n");
    return 0;
}
