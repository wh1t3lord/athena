#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 1
#endif
#ifndef ATHENA_REALLOCATION_ENABLED
    #define ATHENA_REALLOCATION_ENABLED 1
#endif
#include "athena.h"
#include <cstdio>
#include <cstring>

#define STREAM_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "JSON stream check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

namespace
{
    athena::json::value parse(athena::json::stream_parser& parser, const char* text,
        size_t chunk, athena::json::error_code& error)
    {
        const size_t size = std::strlen(text);
        for (size_t offset = 0u; offset < size; offset += chunk)
        {
            const size_t count = size - offset < chunk ? size - offset : chunk;
            if (parser.write_some(text + offset, count, error) != count || error)
                return athena::json::value();
        }
        return parser.release(error);
    }

    uint64_t bits(double value)
    {
        uint64_t result;
        std::memcpy(&result, &value, sizeof(result));
        return result;
    }
}

int main()
{
    athena::system_memory_resource memory;
    {
        athena::json::stream_parser parser(&memory);
        athena::json::error_code error;
        athena::json::value root = parse(parser,
            "{\"a\":1,\"a\":2,\"s\":\"x\\u0000y\",\"arr\":[true,null,-3,18446744073709551615,0.1],\"empty\":{}}",
            1u, error);
        STREAM_CHECK(!error && root.is_object());
        STREAM_CHECK(root.as_object().size() == 4u);
        STREAM_CHECK(root["a"].as_int64() == 2);
        STREAM_CHECK(root["s"].as_string().size() == 3u);
        STREAM_CHECK(std::memcmp(root["s"].as_string().data(), "x\0y", 3u) == 0);
        STREAM_CHECK(root["empty"].is_object() && root["empty"].as_object().empty());
        const char* expected[] = {"a", "s", "arr", "empty"};
        size_t index = 0u;
        for (athena::json::object::const_iterator iterator = root.as_object().begin();
             iterator != root.as_object().end(); ++iterator, ++index)
        {
            const athena::json::key_value_pair pair = *iterator;
            STREAM_CHECK(index < 4u && pair.key().size() == std::strlen(expected[index]));
            STREAM_CHECK(std::memcmp(pair.key().data(), expected[index], pair.key().size()) == 0);
        }
        STREAM_CHECK(index == 4u);
        STREAM_CHECK(root.as_object().find(athena::json::string_view("missing")) == root.as_object().end());
        athena::json::value missing = root.try_at(athena::json::string_view("missing"), error);
        STREAM_CHECK(missing.is_null() && error == athena::json::error::out_of_range);
        athena::json::array array = root["arr"].as_array();
        STREAM_CHECK(array.size() == 5u && array[0].as_bool() && array[1].is_null());
        STREAM_CHECK(array[2].as_int64() == -3);
        STREAM_CHECK(array[3].as_uint64() == 18446744073709551615ULL);
        STREAM_CHECK(bits(array[4].as_double()) == 0x3FB999999999999AULL);
        size_t count = 0u;
        for (athena::json::array::const_iterator iterator = array.begin(); iterator != array.end(); ++iterator)
        {
            const athena::json::value element = *iterator;
            STREAM_CHECK(element.resource() == &memory);
            ++count;
        }
        STREAM_CHECK(count == 5u);
        athena::json::value copied = root;
        STREAM_CHECK(copied["a"].as_int64() == 2 && copied.resource() == &memory);
        STREAM_CHECK(!parser.done());
        athena::json::value second = parser.release(error);
        STREAM_CHECK(second.is_null() && error == athena::json::error::invalid_state);
        parser.reset(&memory);
        athena::json::value null_value = parse(parser, "null", 4u, error);
        STREAM_CHECK(!error && null_value.is_null());
        null_value = athena::json::value();
        copied = athena::json::value();
        root = athena::json::value();
    }
    STREAM_CHECK(memory.stats().used_bytes == 0u);
    {
        athena::json::stream_parser parser(&memory);
        athena::json::error_code error;
        STREAM_CHECK(parser.write_some("[]*", 3u, error) == 2u && !error && parser.done());
        athena::json::value array = parser.release(error);
        STREAM_CHECK(!error && array.is_array() && array.as_array().empty());
        parser.reset(&memory);
        STREAM_CHECK(parser.write("[]*", 3u, error) == 2u && error == athena::json::error::extra_data);
        STREAM_CHECK(!parser.done());
        parser.reset(&memory);
        STREAM_CHECK(parser.write_some("1", 1u, error) == 1u && !error && !parser.done());
        parser.finish(error);
        STREAM_CHECK(!error && parser.done() && parser.release(error).as_int64() == 1);
        parser.reset(&memory);
        parser.write_some("[1,2", 4u, error);
        parser.finish(error);
        STREAM_CHECK(error == athena::json::error::incomplete && !parser.done());
        parser.reset(&memory);
        parser.enable(false);
        STREAM_CHECK(parser.write("null", 4u, error) == 0u && error == athena::json::error::disabled);
        parser.enable(true);
        parser.reset(&memory);
        STREAM_CHECK(parser.write("null", 4u, error) == 4u && !error && parser.done());
    }
    {
        athena::json::stream_parser parser;
        athena::json::error_code error;
        STREAM_CHECK(parser.write("null", 4u, error) == 0u && error == athena::json::error::out_of_memory);
    }
    STREAM_CHECK(memory.stats().used_bytes == 0u);
    std::printf("JSON stream: bounded DOM, duplicate keys, traversal, finish/release and runtime policies: success\n");
    return 0;
}
