#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("C++11 smoke check failed at line %d\n", __LINE__);      \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

int main()
{
    athena_text_view_t literal = ATHENA_TEXT_VIEW("Athena");
    const char embedded_data[] = {'a', '\0', 'b'};
    const unsigned char invalid_data[] = {0xEDu, 0xA0u, 0x80u};
    const unsigned char truncated_data[] = {0xF0u, 0x9Fu, 0x99u};
    athena_text_view_t embedded =
        athena::make_text_view(embedded_data, sizeof(embedded_data));
    athena_text_view_t invalid = athena::make_text_view(
        reinterpret_cast<const char*>(invalid_data), sizeof(invalid_data));
    athena_text_view_t truncated = athena::make_text_view(
        reinterpret_cast<const char*>(truncated_data), sizeof(truncated_data));
    athena_binary_header_t header = athena_binary_header_create();

    ATHENA_TEST_CHECK(literal.size == 6u);
    ATHENA_TEST_CHECK(athena_text_view_equal(
        literal, athena_text_view_from_z("Athena")) != 0u);
    ATHENA_TEST_CHECK(embedded.size == 3u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(embedded) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(invalid) == 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(truncated) == 0u);
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_SUCCESS);

    header.format_major++;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_UNSUPPORTED_FORMAT);
    header = athena_binary_header_create();
    header.serialization_abi++;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_UNSUPPORTED_ABI);
    header = athena_binary_header_create();
    header.format_minor++;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_UNSUPPORTED_FORMAT);
    header = athena_binary_header_create();
    header.format_minor = ATHENA_BINARY_FORMAT_MINOR;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_SUCCESS);
    header.required_features[3] = 0x8000u;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_NOT_COMPILED);
    header = athena_binary_header_create();
    header.payload_alignment = 3u;
    ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
                      ATHENA_STATUS_INVALID_ARGUMENT);

    std::printf("athena C++11 smoke: success\n");
    return 0;
}
