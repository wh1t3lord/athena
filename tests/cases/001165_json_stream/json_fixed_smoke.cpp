#define ATHENA_FEATURES_DEFAULT 0
#define ATHENA_JSON_ENABLED 1
#define ATHENA_REALLOCATION_ENABLED 0
#include "athena.h"
#include <cstdio>
#include <cstring>

#define FIXED_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "JSON fixed check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

int main()
{
    unsigned char storage[16384];
    athena::fixed_buffer_resource resource(storage, sizeof(storage));
    {
        athena::json::stream_parser parser(&resource);
        athena::json::error_code error;
        FIXED_CHECK(parser.enable_growth(true) == ATHENA_STATUS_NOT_COMPILED);
        FIXED_CHECK(parser.reserve(96u, 4096u, error) && !error);
        char input[834];
        size_t offset = 0u;
        input[offset++] = '[';
        for (uint8_t index = 0u; index < 64u; ++index)
        {
            if (index != 0u) input[offset++] = ',';
            std::memcpy(input + offset, "\"abcdefghij\"", 12u);
            offset += 12u;
        }
        input[offset++] = ']';
        input[offset] = '\0';
        for (size_t position = 0u; position < offset; ++position)
            FIXED_CHECK(parser.write_some(input + position, 1u, error) == 1u && !error);
        athena::json::value root = parser.release(error);
        FIXED_CHECK(!error && root.is_array() && root.as_array().size() == 64u);
        FIXED_CHECK(root[63].as_string().size() == 10u);
        FIXED_CHECK(root[63].as_string().data()[9] == 'j');
    }
    {
        athena::json::stream_parser parser(&resource);
        athena::json::error_code error;
        char input[194];
        size_t offset = 0u;
        input[offset++] = '[';
        for (uint8_t index = 0u; index < 64u; ++index)
        {
            if (index != 0u) input[offset++] = ',';
            input[offset++] = '0';
        }
        input[offset++] = ']';
        input[offset] = '\0';
        parser.write(input, offset, error);
        FIXED_CHECK(error == athena::json::error::out_of_memory);
    }
    resource.reset();
    std::printf("JSON fixed: preallocated DOM, 64 streamed strings and bounded exhaustion: success\n");
    return 0;
}
