#include "athena.h"

#include <cstdio>
#include <string>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("C++20 smoke check failed at line %d\n", __LINE__);      \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

int main()
{
    athena_text_view_t literal = ATHENA_TEXT_VIEW("C++20");
    ATHENA_TEST_CHECK(literal.size == 5u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(literal) != 0u);

#if ATHENA_HAS_CHAR8_T
    const char8_t raw[] = u8"Привет";
    const std::u8string owned = u8"Athena \U0001F600";
    athena_text_view_t raw_view = athena::make_text_view(
        raw, static_cast<uint32_t>(sizeof(raw) - 1u));
    athena_text_view_t owned_view = athena::make_text_view(
        owned.data(), static_cast<uint32_t>(owned.size()));
    athena_text_view_t macro_view = ATHENA_TEXT_VIEW("Мир");

    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(raw_view) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(owned_view) != 0u);
    ATHENA_TEST_CHECK(athena_text_view_is_valid_utf8(macro_view) != 0u);
    ATHENA_TEST_CHECK(raw_view.size == sizeof(raw) - 1u);
    ATHENA_TEST_CHECK(owned_view.size == owned.size());
#endif

    std::printf("athena C++20 smoke: success (char8_t=%d)\n",
                (int)ATHENA_HAS_CHAR8_T);
    return 0;
}
