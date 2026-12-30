#include "../../support/render_test.h"

#define SYNTAX_CHECK(expression) \
    if (!(expression)) { printf("CSS Syntax check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SYNTAX_HELPER_CHECK(expression) \
    if (!(expression)) { printf("CSS Syntax helper check failed at line %d\n", __LINE__); return 0; } \
    else ((void)0)

static int syntax_one(const char* text, uint8_t kind)
{
    athena_css_syntax_cursor_t cursor;
    athena_css_syntax_token_t token;
    SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z(text), 0) ==
        ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(token.kind == kind && token.begin == 0u && token.size == strlen(text));
    return 1;
}

static int syntax_prefix(const char* text, uint8_t kind, uint32_t size)
{
    athena_css_syntax_cursor_t cursor;
    athena_css_syntax_token_t token;
    SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z(text), 0) ==
        ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(token.kind == kind && token.begin == 0u && token.size == size);
    return 1;
}

static int syntax_number(const char* text, uint8_t kind, uint8_t flags, float expected)
{
    athena_css_syntax_cursor_t cursor;
    athena_css_syntax_token_t token;
    float value = 0.0f;
    SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z(text), 0) ==
        ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS);
    memcpy(&value, &token.value_bits, sizeof(value));
    SYNTAX_HELPER_CHECK(token.kind == kind && token.flags == flags && value == expected);
    return 1;
}

static int syntax_range(const char* text, uint32_t first, uint32_t second, uint8_t flags)
{
    athena_css_syntax_cursor_t cursor;
    athena_css_syntax_token_t token;
    SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z(text), 0) ==
        ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(token.kind == ATHENA_CSS_SYNTAX_UNICODE_RANGE &&
        token.value_bits == first && token.second_value == second && token.flags == flags);
    return 1;
}

static int syntax_standalone(void)
{
    SYNTAX_HELPER_CHECK(syntax_one("ident", ATHENA_CSS_SYNTAX_IDENT));
    SYNTAX_HELPER_CHECK(syntax_one("func(", ATHENA_CSS_SYNTAX_FUNCTION));
    SYNTAX_HELPER_CHECK(syntax_prefix("url(\"q\")", ATHENA_CSS_SYNTAX_FUNCTION, 4u));
    SYNTAX_HELPER_CHECK(syntax_one("@media", ATHENA_CSS_SYNTAX_AT_KEYWORD));
    SYNTAX_HELPER_CHECK(syntax_one("#id", ATHENA_CSS_SYNTAX_HASH));
    SYNTAX_HELPER_CHECK(syntax_one("#123", ATHENA_CSS_SYNTAX_HASH));
    SYNTAX_HELPER_CHECK(syntax_one("'s'", ATHENA_CSS_SYNTAX_STRING));
    SYNTAX_HELPER_CHECK(syntax_one("\"d\"", ATHENA_CSS_SYNTAX_STRING));
    SYNTAX_HELPER_CHECK(syntax_prefix("\"bad\n", ATHENA_CSS_SYNTAX_BAD_STRING, 4u));
    SYNTAX_HELPER_CHECK(syntax_one("url(foo)", ATHENA_CSS_SYNTAX_URL));
    SYNTAX_HELPER_CHECK(syntax_one("url(foo bar)", ATHENA_CSS_SYNTAX_BAD_URL));
    SYNTAX_HELPER_CHECK(syntax_one("+", ATHENA_CSS_SYNTAX_DELIM));
    SYNTAX_HELPER_CHECK(syntax_number("42", ATHENA_CSS_SYNTAX_NUMBER, ATHENA_CSS_SYNTAX_NUMBER_INTEGER, 42.0f));
    SYNTAX_HELPER_CHECK(syntax_number("25%", ATHENA_CSS_SYNTAX_PERCENTAGE,
        ATHENA_CSS_SYNTAX_NUMBER_INTEGER, 25.0f));
    SYNTAX_HELPER_CHECK(syntax_number("12px", ATHENA_CSS_SYNTAX_DIMENSION,
        ATHENA_CSS_SYNTAX_NUMBER_INTEGER, 12.0f));
    SYNTAX_HELPER_CHECK(syntax_number("1e2em", ATHENA_CSS_SYNTAX_DIMENSION,
        ATHENA_CSS_SYNTAX_NUMBER_EXPONENT, 100.0f));
    SYNTAX_HELPER_CHECK(syntax_range("U+00A0", 160u, 160u, 0u));
    SYNTAX_HELPER_CHECK(syntax_range("U+1??", 256u, 511u, ATHENA_CSS_SYNTAX_UNICODE_SUFFIX));
    SYNTAX_HELPER_CHECK(syntax_range("U+100-1FF", 256u, 511u, 0u));
    SYNTAX_HELPER_CHECK(syntax_one(" \t\n", ATHENA_CSS_SYNTAX_WHITESPACE));
    SYNTAX_HELPER_CHECK(syntax_one("<!--", ATHENA_CSS_SYNTAX_CDO));
    SYNTAX_HELPER_CHECK(syntax_one("-->", ATHENA_CSS_SYNTAX_CDC));
    SYNTAX_HELPER_CHECK(syntax_one(":", ATHENA_CSS_SYNTAX_COLON));
    SYNTAX_HELPER_CHECK(syntax_one(";", ATHENA_CSS_SYNTAX_SEMICOLON));
    SYNTAX_HELPER_CHECK(syntax_one(",", ATHENA_CSS_SYNTAX_COMMA));
    SYNTAX_HELPER_CHECK(syntax_one("[", ATHENA_CSS_SYNTAX_LEFT_BRACKET));
    SYNTAX_HELPER_CHECK(syntax_one("]", ATHENA_CSS_SYNTAX_RIGHT_BRACKET));
    SYNTAX_HELPER_CHECK(syntax_one("(", ATHENA_CSS_SYNTAX_LEFT_PAREN));
    SYNTAX_HELPER_CHECK(syntax_one(")", ATHENA_CSS_SYNTAX_RIGHT_PAREN));
    SYNTAX_HELPER_CHECK(syntax_one("{", ATHENA_CSS_SYNTAX_LEFT_BRACE));
    SYNTAX_HELPER_CHECK(syntax_one("}", ATHENA_CSS_SYNTAX_RIGHT_BRACE));
    SYNTAX_HELPER_CHECK(syntax_one("/*c*/", ATHENA_CSS_SYNTAX_COMMENT));
    {
        athena_css_syntax_cursor_t cursor;
        athena_css_syntax_token_t token;
        athena_feature_extension_t extension = athena_feature_extension_create();
        const athena_feature_set_t features = athena_get_compiled_feature_extensions();
        SYNTAX_HELPER_CHECK(athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_SYNTAX_3));
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("x"), &extension) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_SYNTAX_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("x"), &extension) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_make(0, 0u), 0) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            token.kind == ATHENA_CSS_SYNTAX_EOF);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_END_OF_STREAM);
    }
    {
        athena_css_syntax_cursor_t cursor;
        athena_css_syntax_token_t token;
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor,
            athena_text_view_make("caf\xC3\xA9", 5u), 0) == ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            token.kind == ATHENA_CSS_SYNTAX_IDENT &&
            (token.flags & ATHENA_CSS_SYNTAX_NON_ASCII) != 0u);
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("#id"), 0) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            (token.flags & ATHENA_CSS_SYNTAX_HASH_ID) != 0u);
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("\"x\""), 0) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            (token.flags & ATHENA_CSS_SYNTAX_STRING_DOUBLE) != 0u);
    }
    {
        athena_css_syntax_cursor_t cursor;
        athena_css_syntax_token_t token;
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("\"bad\n"), 0) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            token.kind == ATHENA_CSS_SYNTAX_BAD_STRING && token.unit_begin == 1u && token.unit_size == 3u);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            token.kind == ATHENA_CSS_SYNTAX_WHITESPACE);
        SYNTAX_HELPER_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("-1e99"), 0) ==
            ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_SUCCESS &&
            token.kind == ATHENA_CSS_SYNTAX_NUMBER && token.value_bits == 0xFF800000u);
    }
    return 1;
}

static int syntax_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    uint32_t seen = 0u;
    uint32_t direct_count = 0u;
    SYNTAX_HELPER_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SYNTAX_HELPER_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    SYNTAX_HELPER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (uint16_t source = 0u; source < 16u; ++source)
    {
        athena_package_section_view_t tokens;
        SYNTAX_HELPER_CHECK(athena_css_syntax_tokens(&semantic, source, &tokens) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < tokens.count; ++index)
        {
            athena_css_syntax_token_t token;
            memcpy(&token, tokens.data + (size_t)index * sizeof(token), sizeof(token));
            SYNTAX_HELPER_CHECK(token.kind >= 1u && token.kind <= ATHENA_CSS_SYNTAX_KIND_MAX);
            seen |= (uint32_t)1u << (token.kind - 1u);
        }
    }
    SYNTAX_HELPER_CHECK(seen == 0x07FFFFFFu);
    for (;; ++direct_count)
    {
        athena_css_syntax_token_t token;
        const athena_status_t status = athena_css_syntax_token_at(&semantic, (uint16_t)direct_count, &token);
        if (status == ATHENA_STATUS_INVALID_ARGUMENT) break;
        SYNTAX_HELPER_CHECK(status == ATHENA_STATUS_SUCCESS);
        SYNTAX_HELPER_CHECK(direct_count < 65535u);
    }
    SYNTAX_HELPER_CHECK(direct_count >= 28u);
    return 1;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    SYNTAX_CHECK(syntax_standalone());
    SYNTAX_CHECK(syntax_package(argv[1]));
    printf("CSS Syntax 3: all 27 token kinds, C99 cursor and section 79: success\n");
    return 0;
}
