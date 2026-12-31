#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define LIST_CHECK(expression) \
    if (!(expression)) { printf("CSS3 lists check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_counter_style_t) == 32u,
    "Counter style record size must remain 32 bytes");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_counter_symbol_t) == 8u,
    "Counter symbol record size must remain 8 bytes");

static int parse_value(const char* text, int16_t* output)
{
    int negative = 0;
    int value = 0;
    if (*text == '-') { negative = 1; ++text; }
    if (*text == '\0') return 0;
    while (*text != '\0')
    {
        if (*text < '0' || *text > '9') return 0;
        value = value * 10 + (*text++ - '0');
        if (value > 32768) return 0;
    }
    if (negative != 0) value = -value;
    if (value < -32768 || value > 32767) return 0;
    *output = (int16_t)value;
    return 1;
}

static int hex_digit(char value)
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int parse_hex(const char* text, uint8_t* output, uint16_t capacity, uint16_t* size)
{
    *size = 0u;
    while (*text != '\0' && *text != '\n' && *text != '\r')
    {
        const int high = hex_digit(*text++);
        const int low = hex_digit(*text++);
        if (high < 0 || low < 0 || *size >= capacity) return 0;
        output[(*size)++] = (uint8_t)((high << 4) | low);
    }
    return 1;
}

static int check_case(const char* name, int16_t value, const char* expected_hex)
{
    athena_css3_counter_style_t style;
    const athena_css3_counter_symbol_t* symbols = 0;
    uint16_t symbol_count = 0u;
    uint8_t expected[256];
    char actual[256];
    uint16_t expected_size = 0u;
    uint16_t actual_size = 0u;
    if (athena_css3_counter_predefined(athena_text_view_make(name,
        (uint32_t)strlen(name)), &style, &symbols, &symbol_count) != ATHENA_STATUS_SUCCESS ||
        symbol_count != style.symbols_count || !parse_hex(expected_hex, expected,
        (uint16_t)sizeof(expected), &expected_size)) return 0;
    if (athena_css3_counter_format(0, &style, symbols, symbol_count, value, actual,
        (uint16_t)sizeof(actual), &actual_size) != ATHENA_STATUS_SUCCESS) return 0;
    if (actual_size != expected_size || memcmp(actual, expected, actual_size) != 0)
    {
        uint16_t index;
        printf("actual size %u, expected size %u, actual hex: ", (unsigned)actual_size,
            (unsigned)expected_size);
        for (index = 0u; index < actual_size; ++index) printf("%02x",
            (unsigned)(uint8_t)actual[index]);
        printf(", expected: %s\n", expected_hex);
        return 0;
    }
    return actual[actual_size] == '\0';
}

static int check_custom_format(const athena_semantic_image_t* semantic, const char* name,
    int16_t value, const uint8_t* expected, uint16_t expected_size)
{
    athena_css3_counter_style_t style;
    const athena_css3_counter_symbol_t* symbols = 0;
    uint16_t symbol_count = 0u;
    char actual[256];
    uint16_t actual_size = 0u;
    LIST_CHECK(athena_css3_counter_style(semantic, athena_text_view_from_z(name), 0,
        &style, &symbols, &symbol_count) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_css3_counter_format(semantic, &style, symbols, symbol_count, value,
        actual, (uint16_t)sizeof(actual), &actual_size) == ATHENA_STATUS_SUCCESS);
    if (actual_size != expected_size || memcmp(actual, expected, expected_size) != 0 ||
        actual[actual_size] != '\0')
    {
        uint16_t index;
        printf("Custom counter %s(%d) size %u/%u, actual: ", name, (int)value,
            (unsigned)actual_size, (unsigned)expected_size);
        for (index = 0u; index < actual_size; ++index) printf("%02x",
            (unsigned)(uint8_t)actual[index]);
        printf("\n");
        return 1;
    }
    return 0;
}

static int check_custom_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_package_section_view_t styles;
    athena_package_section_view_t symbols;
    static const uint8_t triangle[] = {0xE2u, 0x96u, 0xB6u};
    static const uint8_t circle[] = {0xE2u, 0x97u, 0x8Bu};
    LIST_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes), &package,
        &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    LIST_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_package_section_view(&package.header, package.payload, 0,
        &styles) == ATHENA_STATUS_INVALID_ARGUMENT);
    {
        athena_package_section_t section;
        LIST_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_COUNTER_STYLES_3, &section) != 0u);
        LIST_CHECK(athena_package_section_view(&package.header, package.payload, &section,
            &styles) == ATHENA_STATUS_SUCCESS && styles.count == 4u && styles.stride == 32u);
        LIST_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_COUNTER_SYMBOLS_3, &section) != 0u);
        LIST_CHECK(athena_package_section_view(&package.header, package.payload, &section,
            &symbols) == ATHENA_STATUS_SUCCESS && symbols.count == 9u && symbols.stride == 8u);
    }
    {
        athena_css3_counter_style_t style;
        const athena_css3_counter_symbol_t* records = 0;
        uint16_t count = 0u;
        athena_text_view_t text;
        LIST_CHECK(athena_css3_counter_style(&semantic, athena_text_view_from_z("triangles"),
            0, &style, &records, &count) == ATHENA_STATUS_SUCCESS);
        LIST_CHECK(athena_css3_counter_affix(&semantic, &style,
            ATHENA_CSS3_COUNTER_AFFIX_PREFIX, &text) == ATHENA_STATUS_SUCCESS &&
            athena_text_view_equal(text, athena_text_view_from_z("[")) != 0u);
        LIST_CHECK(athena_css3_counter_affix(&semantic, &style,
            ATHENA_CSS3_COUNTER_AFFIX_SUFFIX, &text) == ATHENA_STATUS_SUCCESS &&
            athena_text_view_equal(text, athena_text_view_from_z("] ")) != 0u);
        LIST_CHECK(athena_css3_counter_style(&semantic, athena_text_view_from_z("roman-extended"),
            0, &style, &records, &count) == ATHENA_STATUS_SUCCESS);
        if (athena_css3_counter_affix(&semantic, &style,
            ATHENA_CSS3_COUNTER_AFFIX_SUFFIX, &text) != ATHENA_STATUS_SUCCESS ||
            athena_text_view_equal(text, athena_text_view_from_z(". ")) == 0u)
            printf("Inherited suffix size=%u bytes=%02x/%02x\n", (unsigned)text.size,
                text.size > 0u ? (unsigned)(uint8_t)text.data[0] : 0u,
                text.size > 1u ? (unsigned)(uint8_t)text.data[1] : 0u);
        LIST_CHECK(athena_text_view_equal(text, athena_text_view_from_z(". ")) != 0u);
    }
    LIST_CHECK(check_custom_format(&semantic, "triangles", 1, triangle, 3u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "triangles", 2, circle, 3u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "roman-extended", 4,
        (const uint8_t*)"00IV", 4u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "roman-extended", 4001,
        (const uint8_t*)"4001", 4u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "binary", 5,
        (const uint8_t*)"101", 3u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "tiny-roman", 9,
        (const uint8_t*)"IX", 2u) == 0);
    LIST_CHECK(check_custom_format(&semantic, "tiny-roman", 4000,
        (const uint8_t*)"4000", 4u) == 0);
    {
        static const uint32_t expected[] = {
            '1', '1', '1', '/', 'V', 'I', 'I', '/', 0x25B6u, '/', '0', 'V', 'I', 'I',
            'C', 'o', 'u', 'n', 't', 'e', 'r', 's'};
        uint16_t index;
        LIST_CHECK(frame.layout.glyphs.count == sizeof(expected) / sizeof(expected[0]));
        for (index = 0u; index < frame.layout.glyphs.count; ++index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
            if (glyph.codepoint != expected[index]) printf("Generated glyph %u: %08x/%08x\n",
                (unsigned)index, (unsigned)glyph.codepoint, (unsigned)expected[index]);
            LIST_CHECK(glyph.codepoint == expected[index]);
        }
    }
    return 0;
}

static uint16_t lists_node_by_id(const athena_semantic_image_t* semantic, const char* id)
{
    uint16_t index;
    const size_t size = strlen(id);
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text))
            continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_list_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    static const uint32_t expected[] = {
        0x2605u, ' ', 'S',
        'I', '.', ' ', 'A', 'V', 'I', 'I', '.', ' ', 'B',
        '4', '.', ' ', 'R', '1', '3', '.', ' ', 'R', '2', '2', '.', ' ', 'R', '3',
        '2', '.', ' ', 'C', '1', '1', '.', ' ', 'C', '2',
        '-', '2', '.', ' ', 'N', '1', '-', '1', '.', ' ', 'N', '2'};
    uint16_t index;
    uint16_t markers = 0u;
    {
        const athena_status_t open_status = athena_test_render_open(path, bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
            printf("List package open failed: %s, reads=%u payload=%d\n",
                athena_status_string(open_status), (unsigned)package.read_calls,
                package.payload != 0 ? 1 : 0);
        LIST_CHECK(open_status == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    }
    if (frame.layout.glyphs.count != sizeof(expected) / sizeof(expected[0]))
        printf("List glyph count=%u/%u\n", (unsigned)frame.layout.glyphs.count,
            (unsigned)(sizeof(expected) / sizeof(expected[0])));
    LIST_CHECK(frame.layout.glyphs.count == sizeof(expected) / sizeof(expected[0]));
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        memcpy(&text, frame.layout.texts.data + (size_t)index * sizeof(text), sizeof(text));
        if ((text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) != 0u) ++markers;
    }
    LIST_CHECK(markers == 10u);
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (glyph.codepoint != expected[index])
        {
            uint16_t dump;
            printf("List glyph %u: %08x/%08x; remaining:", (unsigned)index,
                (unsigned)glyph.codepoint, (unsigned)expected[index]);
            for (dump = index; dump < frame.layout.glyphs.count; ++dump)
            {
                memcpy(&glyph, frame.layout.glyphs.data + (size_t)dump * sizeof(glyph), sizeof(glyph));
                printf(" %08x", (unsigned)glyph.codepoint);
            }
            printf("\n");
            return 1;
        }
    }
    {
        athena_semantic_image_t semantic;
        athena_css2_counter_t counter;
        uint16_t reversed_node;
        uint16_t set_node;
        LIST_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
        reversed_node = lists_node_by_id(&semantic, "css-reverse");
        set_node = lists_node_by_id(&semantic, "set");
        LIST_CHECK(reversed_node != ATHENA_INVALID_ID16 && set_node != ATHENA_INVALID_ID16);
        LIST_CHECK(athena_css2_counter(&semantic, reversed_node,
            athena_text_view_from_z("list-item"), &counter) == ATHENA_STATUS_SUCCESS &&
            counter.value == 0 && counter.flags == ATHENA_CSS2_COUNTER_REVERSED);
        LIST_CHECK(athena_css2_counter(&semantic, set_node,
            athena_text_view_from_z("list-item"), &counter) == ATHENA_STATUS_SUCCESS &&
            counter.value == 7 && counter.flags == ATHENA_CSS2_COUNTER_OPERATION_SET);
    }
    return 0;
}

int main(int argc, char** argv)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    FILE* file;
    char line[256];
    uint16_t cases = 0u;
    LIST_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_LISTS_3));
    if (argc < 2 || argc > 4) return 1;
    file = fopen(argv[1], "rb");
    LIST_CHECK(file != 0);
    while (fgets(line, sizeof(line), file) != 0)
    {
        char* first = strchr(line, '|');
        char* second;
        int16_t value = 0;
        if (first == 0) { fclose(file); return 1; }
        *first++ = '\0';
        second = strchr(first, '|');
        if (second == 0) { fclose(file); return 1; }
        *second++ = '\0';
        if (!parse_value(first, &value) || !check_case(line, value, second))
        {
            printf("CSS3 counter oracle mismatch at case %u: %s\n", (unsigned)cases + 1u, line);
            fclose(file);
            return 1;
        }
        ++cases;
    }
    LIST_CHECK(fclose(file) == 0);
    LIST_CHECK(cases == 206u);
    {
        athena_css3_counter_style_t style;
        const athena_css3_counter_symbol_t* symbols = 0;
        athena_css3_counter_symbol_t symbol;
        athena_feature_extension_t extension;
        char output[256];
        uint16_t size = 0u;
        uint16_t count = 0u;
        LIST_CHECK(athena_css3_counter_predefined(athena_text_view_from_z("upper-armenian"),
            &style, &symbols, &count) == ATHENA_STATUS_SUCCESS && count == 36u);
        LIST_CHECK(athena_css3_counter_symbol_at(0, &style, symbols, count, 0u, &symbol) ==
            ATHENA_STATUS_SUCCESS && symbol.weight == 9000u);
        LIST_CHECK(athena_css3_counter_predefined(athena_text_view_from_z("lower-roman"),
            &style, &symbols, &count) == ATHENA_STATUS_SUCCESS);
        LIST_CHECK(athena_css3_counter_symbol_at(0, &style, symbols, count, 0u, &symbol) ==
            ATHENA_STATUS_SUCCESS && symbol.weight == 1000u);
        LIST_CHECK(athena_css3_counter_predefined(athena_text_view_from_z("disc"),
            &style, &symbols, &count) == ATHENA_STATUS_SUCCESS);
        LIST_CHECK(athena_css3_counter_format(0, &style, symbols, count, 123, output, 2u, &size) ==
            ATHENA_STATUS_OUT_OF_MEMORY && size == 0u && output[0] == '\0');
        LIST_CHECK(athena_css3_counter_predefined(athena_text_view_from_z("unknown-style"),
            &style, &symbols, &count) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        extension = athena_feature_extension_create();
        LIST_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_LISTS_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        LIST_CHECK(athena_css3_counter_style(0, athena_text_view_from_z("decimal"), &extension,
            &style, &symbols, &count) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        LIST_CHECK(athena_css3_counter_style_at(0, 0u, &extension, &style, &symbols, &count) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    if (argc >= 3) LIST_CHECK(check_custom_package(argv[2]) == 0);
    if (argc == 4) LIST_CHECK(check_list_package(argv[3]) == 0);
    printf("CSS3 lists: 59 predefined styles, 206 oracle cases, custom styles, counters and list markers: success\n");
    return 0;
}
