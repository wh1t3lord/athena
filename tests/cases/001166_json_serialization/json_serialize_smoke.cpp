#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 1
#endif
#ifndef ATHENA_REALLOCATION_ENABLED
    #define ATHENA_REALLOCATION_ENABLED 1
#endif
#include "athena.h"
#include <cstdio>
#include <cstring>

#define SERIALIZE_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "JSON serialize check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

namespace
{
    bool equals(const char* actual, size_t actual_size, const char* expected)
    {
        const size_t size = std::strlen(expected);
        if (actual_size != size || std::memcmp(actual, expected, size) != 0)
        {
            std::fprintf(stderr, "expected: %s\nactual: %.*s\n", expected, (int)actual_size, actual);
            return false;
        }
        return true;
    }

    bool serialize_value(const athena::json::value& root, const char* expected,
        const athena::json::serialize_options& options = athena::json::serialize_options())
    {
        athena::json::serializer serializer(options);
        serializer.reset(&root);
        char output[2048];
        size_t used = 0u;
        size_t iterations = 0u;
        while (!serializer.done())
        {
            char byte[1];
            const athena::json::string_view part = serializer.read(byte);
            if (part.size() > 1u || (part.empty() && !serializer.done()) || used == sizeof(output)) return false;
            if (part.size() != 0u) output[used++] = part[0];
            if (++iterations > 4096u) return false;
        }
        return equals(output, used, expected);
    }

    bool roundtrip(athena::memory_resource& memory, const char* input, const char* expected,
        bool special = false)
    {
        athena::json::parse_options parse_options;
        parse_options.numbers = athena::json::number_precision::precise;
        parse_options.allow_infinity_and_nan = true;
        athena::json::stream_parser parser(&memory, parse_options);
        athena::json::error_code error;
        if (parser.write(input, std::strlen(input), error) != std::strlen(input) || error)
            return false;
        const athena::json::value root = parser.release(error);
        if (error) return false;
        athena::json::serialize_options serialize_options;
        serialize_options.allow_infinity_and_nan = special;
        return serialize_value(root, expected, serialize_options);
    }
}

int main()
{
    athena::system_memory_resource memory;
    SERIALIZE_CHECK(roundtrip(memory, "0.0", "0e+00"));
    SERIALIZE_CHECK(roundtrip(memory, "-0.0", "-0e+00"));
    SERIALIZE_CHECK(roundtrip(memory, "1.0", "1e+00"));
    SERIALIZE_CHECK(roundtrip(memory, "0.1", "1e-01"));
    SERIALIZE_CHECK(roundtrip(memory, "1e20", "1e+20"));
    SERIALIZE_CHECK(roundtrip(memory, "1e-20", "1e-20"));
    SERIALIZE_CHECK(roundtrip(memory, "1.2345678901234567", "1.2345678901234567e+00"));
    SERIALIZE_CHECK(roundtrip(memory, "2.2250738585072014e-308", "2.2250738585072014e-308"));
    SERIALIZE_CHECK(roundtrip(memory, "4.9406564584124654e-324", "5e-324"));
    SERIALIZE_CHECK(roundtrip(memory, "1.7976931348623157e308", "1.7976931348623157e+308"));
    SERIALIZE_CHECK(roundtrip(memory, "9007199254740993.0", "9.007199254740992e+15"));
    SERIALIZE_CHECK(roundtrip(memory, "-9223372036854775808", "-9223372036854775808"));
    SERIALIZE_CHECK(roundtrip(memory, "18446744073709551615", "18446744073709551615"));
    SERIALIZE_CHECK(roundtrip(memory, "\"a\\n\\u000b\\\"\\\\\"", "\"a\\n\\u000b\\\"\\\\\""));
    SERIALIZE_CHECK(roundtrip(memory, "{\"a\":1,\"a\":2,\"nested\":[true,null,\"x\"]}",
        "{\"a\":2,\"nested\":[true,null,\"x\"]}"));
    SERIALIZE_CHECK(roundtrip(memory, "Infinity", "Infinity", true));
    SERIALIZE_CHECK(roundtrip(memory, "-Infinity", "-Infinity", true));
    SERIALIZE_CHECK(roundtrip(memory, "NaN", "NaN", true));
    SERIALIZE_CHECK(roundtrip(memory, "Infinity", "1e99999"));
    SERIALIZE_CHECK(roundtrip(memory, "-Infinity", "-1e99999"));
    SERIALIZE_CHECK(roundtrip(memory, "NaN", "null"));
    {
        athena::json::serializer serializer;
        serializer.reset(athena::json::string_view("x\n"));
        char output[8];
        size_t used = 0u;
        while (!serializer.done())
        {
            char byte[1];
            const athena::json::string_view part = serializer.read(byte);
            SERIALIZE_CHECK(part.size() == 1u);
            output[used++] = part[0];
        }
        SERIALIZE_CHECK(equals(output, used, "\"x\\n\""));
    }
    {
        athena::json::parse_options options;
        options.max_depth = 40u;
        ATHENA_ALIGNAS(16) unsigned char parser_scratch[480];
        athena::json::stream_parser parser(&memory, options, parser_scratch);
        char input[82];
        for (uint8_t index = 0u; index < 40u; ++index)
        {
            input[index] = '[';
            input[80u - index] = ']';
        }
        input[40] = '0';
        input[81] = '\0';
        athena::json::error_code error;
        SERIALIZE_CHECK(parser.write(input, 81u, error) == 81u && !error);
        const athena::json::value root = parser.release(error);
        SERIALIZE_CHECK(!error && root.is_array());
        athena::json::serializer shallow;
        shallow.reset(&root);
        char output[96];
        const athena::json::string_view rejected = shallow.read(output, sizeof(output));
        (void)rejected;
        SERIALIZE_CHECK(shallow.last_error() == athena::json::error::too_deep);
        ATHENA_ALIGNAS(16) unsigned char serializer_scratch[480];
        athena::json::serializer serializer(serializer_scratch, sizeof(serializer_scratch));
        serializer.reset(&root);
        size_t used = 0u;
        while (!serializer.done())
        {
            const athena::json::string_view part = serializer.read(output + used, 1u);
            SERIALIZE_CHECK(part.size() == 1u);
            used += part.size();
        }
        SERIALIZE_CHECK(equals(output, used, input));
    }
    SERIALIZE_CHECK(memory.stats().used_bytes == 0u);
    std::printf("JSON serialization: exact doubles, escapes, containers, one-byte reads and bounded depth: success\n");
    return 0;
}
