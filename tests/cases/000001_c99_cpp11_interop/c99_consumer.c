#include "athena.h"

#include <stdio.h>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        printf("C99 smoke check failed at line %d\n", __LINE__);             \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

int main(void)
{
    athena_version_t version = athena_get_version();
    athena_config_t config = athena_config_create();
    athena_text_view_t ascii = ATHENA_TEXT_VIEW("Athena");
    athena_text_view_t empty = athena_text_view_make(NULL, 0u);
    athena_binary_header_t header = athena_binary_header_create();
    unsigned char utf8_bytes[] = {0xD0u, 0x9Fu, 0xD1u, 0x80u};
    unsigned char invalid_bytes[] = {0xC0u, 0x80u};
    athena_text_view_t utf8 = athena_text_view_make(
        (const char*)utf8_bytes, (uint32_t)sizeof(utf8_bytes));
    athena_text_view_t invalid = athena_text_view_make(
        (const char*)invalid_bytes, (uint32_t)sizeof(invalid_bytes));

    ATHENA_TEST_CHECK(version.major == ATHENA_VERSION_MAJOR);
    ATHENA_TEST_CHECK(athena_get_binary_format_version().major ==
                      ATHENA_BINARY_FORMAT_MAJOR);
    ATHENA_TEST_CHECK(athena_config_validate(&config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_set_feature(
                          &config, ATHENA_FEATURE_REALLOCATION, 1u) ==
                      ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_config_set_feature(
                          &config, ATHENA_FEATURE_REALLOCATION, 0u) ==
                      ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(ascii.size == 6u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(ascii) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(empty) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(utf8) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(invalid) == 0u);
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_SUCCESS);
    header.magic[0] = 0u;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_BAD_MAGIC);

    printf("athena C99 smoke: %s\n", athena_status_string(ATHENA_STATUS_SUCCESS));
    return 0;
}
