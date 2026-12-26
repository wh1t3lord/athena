#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 1
#endif
#include "athena.h"
#include <cstdio>
#include <cstring>

#define JSON_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "JSON check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

namespace
{
    struct capture
    {
        enum : uint32_t
        {
            max_array_size = 65535u,
            max_object_size = 65535u,
            max_string_size = 65535u,
            max_key_size = 65535u
        };

        uint64_t digest;
        uint64_t text_hash;
        size_t text_size;
        size_t arrays;
        size_t objects;
        double last_double;
        uint16_t last_kind;
        bool comment_active;

        capture() { reset(); }
        void reset()
        {
            digest = 1469598103934665603ULL;
            text_hash = 1469598103934665603ULL;
            text_size = 0u;
            arrays = 0u;
            objects = 0u;
            last_double = 0.0;
            last_kind = 0u;
            comment_active = false;
        }
        void byte(uint8_t value)
        {
            digest ^= value;
            digest *= 1099511628211ULL;
        }
        void integer(uint64_t value)
        {
            for (uint8_t index = 0u; index < 8u; ++index)
                byte((uint8_t)(value >> (index * 8u)));
        }
        void event(uint8_t value) { byte(value); }
        void text(athena::json::string_view value, size_t total, bool key, bool final)
        {
            if (value.size() == total)
            {
                text_hash = 1469598103934665603ULL;
                text_size = 0u;
            }
            for (size_t index = 0u; index < value.size(); ++index)
            {
                text_hash ^= (uint8_t)value[index];
                text_hash *= 1099511628211ULL;
                ++text_size;
            }
            if (final)
            {
                event(key ? 9u : 11u);
                integer((uint64_t)total);
                integer(text_hash);
            }
        }
        bool on_document_begin(athena::json::error_code&) { event(1u); return true; }
        bool on_document_end(athena::json::error_code&) { event(2u); return true; }
        bool on_array_begin(athena::json::error_code&) { event(3u); ++arrays; return true; }
        bool on_array_end(size_t size, athena::json::error_code&)
        {
            event(4u); integer(size); return true;
        }
        bool on_object_begin(athena::json::error_code&) { event(5u); ++objects; return true; }
        bool on_object_end(size_t size, athena::json::error_code&)
        {
            event(6u); integer(size); return true;
        }
        bool on_key_part(athena::json::string_view value, size_t total,
            athena::json::error_code&) { text(value, total, true, false); return true; }
        bool on_key(athena::json::string_view value, size_t total,
            athena::json::error_code&) { text(value, total, true, true); return true; }
        bool on_string_part(athena::json::string_view value, size_t total,
            athena::json::error_code&) { text(value, total, false, false); return true; }
        bool on_string(athena::json::string_view value, size_t total,
            athena::json::error_code&) { text(value, total, false, true); return true; }
        bool on_number_part(athena::json::string_view, athena::json::error_code&) { return true; }
        bool on_int64(int64_t value, athena::json::string_view,
            athena::json::error_code&) { event(12u); integer((uint64_t)value); last_kind = 1u; return true; }
        bool on_uint64(uint64_t value, athena::json::string_view,
            athena::json::error_code&) { event(13u); integer(value); last_kind = 2u; return true; }
        bool on_double(double value, athena::json::string_view,
            athena::json::error_code&)
        {
            uint64_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            event(14u); integer(bits); last_kind = 3u; last_double = value; return true;
        }
        bool on_bool(bool value, athena::json::error_code&)
        {
            event(value ? 15u : 16u); last_kind = 4u; return true;
        }
        bool on_null(athena::json::error_code&) { event(17u); last_kind = 5u; return true; }
        bool on_comment_part(athena::json::string_view value, athena::json::error_code&)
        {
            if (!comment_active)
            {
                text_hash = 1469598103934665603ULL;
                comment_active = true;
            }
            for (size_t index = 0u; index < value.size(); ++index)
            {
                text_hash ^= (uint8_t)value[index];
                text_hash *= 1099511628211ULL;
            }
            return true;
        }
        bool on_comment(athena::json::string_view value, athena::json::error_code& error)
        {
            on_comment_part(value, error);
            event(18u); integer(text_hash); comment_active = false; return true;
        }
    };

    bool parse(const char* data, size_t size, const athena::json::parse_options& options,
        size_t chunk, size_t split, capture& output, unsigned char* scratch = 0,
        size_t scratch_size = 0u)
    {
        athena::json::basic_parser<capture> parser(options,
            static_cast<athena::memory_resource*>(0), scratch, scratch_size);
        athena::json::error_code error;
        if (split != 0u)
        {
            if (parser.write_some(true, data, split, error) != split || error) return false;
            if (parser.write_some(false, data + split, size - split, error) != size - split || error)
                return false;
        }
        else if (chunk == 0u)
        {
            const size_t consumed = parser.write_some(false, data, size, error);
            if (consumed != size || error)
            {
                std::fprintf(stderr, "whole consumed=%u/%u error=%d done=%d\n",
                    (unsigned)consumed, (unsigned)size, error.value(), parser.done() ? 1 : 0);
                return false;
            }
        }
        else
        {
            for (size_t offset = 0u; offset < size; offset += chunk)
            {
                const size_t count = size - offset < chunk ? size - offset : chunk;
                const size_t consumed = parser.write_some(true, data + offset, count, error);
                if (consumed != count || error)
                {
                    std::fprintf(stderr, "stream consumed=%u/%u offset=%u error=%d depth=%u\n",
                        (unsigned)consumed, (unsigned)count, (unsigned)offset,
                        error.value(), (unsigned)parser.depth());
                    return false;
                }
            }
            if (parser.write_some(false, "", 0u, error) != 0u || error)
            {
                std::fprintf(stderr, "finish error=%d depth=%u\n", error.value(),
                    (unsigned)parser.depth());
                return false;
            }
        }
        if (!parser.done())
        {
            std::fprintf(stderr, "document not done: %s\n", data);
            return false;
        }
        output = parser.handler();
        return true;
    }

    bool splits(const char* data, const athena::json::parse_options& options = athena::json::parse_options())
    {
        const size_t size = std::strlen(data);
        capture expected;
        if (!parse(data, size, options, 0u, 0u, expected))
        {
            std::fprintf(stderr, "whole parse failed: %s\n", data);
            return false;
        }
        for (size_t split = 0u; split <= size; ++split)
        {
            capture actual;
            if (!parse(data, size, options, 0u, split, actual))
            {
                std::fprintf(stderr, "split %u failed: %s\n", (unsigned)split, data);
                return false;
            }
            if (actual.digest != expected.digest)
            {
                std::fprintf(stderr, "split %u digest mismatch: %s\n", (unsigned)split, data);
                return false;
            }
        }
        capture streamed;
        if (!parse(data, size, options, 1u, 0u, streamed))
        {
            std::fprintf(stderr, "stream parse failed: %s\n", data);
            return false;
        }
        if (streamed.digest != expected.digest)
        {
            std::fprintf(stderr, "stream digest mismatch: %s\n", data);
            return false;
        }
        return true;
    }

    uint64_t double_bits(double value)
    {
        uint64_t result;
        std::memcpy(&result, &value, sizeof(result));
        return result;
    }

    bool number_bits(const char* text, uint64_t expected)
    {
        athena::json::parse_options options;
        options.numbers = athena::json::number_precision::precise;
        capture output;
        const bool parsed = parse(text, std::strlen(text), options, 1u, 0u, output);
        const uint64_t actual = parsed ? double_bits(output.last_double) : 0u;
        if (!parsed || output.last_kind != 3u || actual != expected)
        {
            std::fprintf(stderr, "number %s: expected %llX, actual %llX\n", text,
                (unsigned long long)expected, (unsigned long long)actual);
            return false;
        }
        return true;
    }
}

int main()
{
    const athena_feature_set_t features = athena_get_compiled_features();
    JSON_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_JSON) != 0u);
    JSON_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_JSON_PRECISE) != 0u);
    JSON_CHECK(splits("null"));
    JSON_CHECK(splits(" \t [null,true,false,{\"key\":\"value\"},-12,18446744073709551615] \r\n"));
    JSON_CHECK(splits("{\"escaped\":\"a\\n\\t\\u0000\\u20AC\\uD834\\uDD1E\",\"utf8\":\"\xD0\x90\xE2\x82\xAC\xF0\x9F\x98\x80\"}"));
    JSON_CHECK(splits("[0,-0,1.25,1e3,1e-300,18446744073709551616]"));
    JSON_CHECK(number_bits("0.1", 0x3FB999999999999AULL));
    JSON_CHECK(number_bits("1.0", 0x3FF0000000000000ULL));
    JSON_CHECK(number_bits("-0.0", 0x8000000000000000ULL));
    JSON_CHECK(number_bits("2.2250738585072014e-308", 0x0010000000000000ULL));
    JSON_CHECK(number_bits("4.9406564584124654e-324", 0x0000000000000001ULL));
    JSON_CHECK(number_bits("1.7976931348623157e308", 0x7FEFFFFFFFFFFFFFULL));
    JSON_CHECK(number_bits("9007199254740993.0", 0x4340000000000000ULL));
    JSON_CHECK(number_bits("0.1000000000000000055511151231257827021181583404541015625",
        0x3FB999999999999AULL));
    JSON_CHECK(number_bits("1e309", 0x7FF0000000000000ULL));
    JSON_CHECK(number_bits("-1e-4000", 0x8000000000000000ULL));
    {
        athena::json::parse_options options;
        options.allow_comments = true;
        options.allow_trailing_commas = true;
        options.allow_infinity_and_nan = true;
        JSON_CHECK(splits("/*head*/{\"x\":[true,],\"n\":-Infinity,/*tail*/\"m\":NaN,//line\n}", options));
        options.allow_invalid_utf16 = true;
        JSON_CHECK(splits("[\"\\uD800\\uDC00\\uD800x\\uDC00\"]", options));
        options.allow_invalid_utf8 = true;
        JSON_CHECK(splits("[\"\xC0\xAF\xFF\"]", options));
    }
    {
        const char* invalid[] = {"", "01", "1.", "1e", "[1,]", "{\"a\":1,}",
            "[", "\"\\uD800\"", "\"\xC0\x80\"", "{]", "tru", "--1", "[1 2]"};
        for (size_t index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); ++index)
        {
            const athena::json::parse_options options;
            athena::json::basic_parser<capture> parser(options);
            athena::json::error_code error;
            parser.write_some(false, invalid[index], std::strlen(invalid[index]), error);
            JSON_CHECK(error.failed());
            JSON_CHECK(!parser.done());
            const athena::json::error_code sticky = error;
            JSON_CHECK(parser.write_some(false, "null", 4u, error) == 0u);
            JSON_CHECK(error.value() == sticky.value());
        }
    }
    {
        char document[130];
        for (uint8_t index = 0u; index < 64u; ++index)
        {
            document[index] = '[';
            document[128u - index] = ']';
        }
        document[64] = '0';
        document[129] = '\0';
        athena::json::parse_options options;
        options.max_depth = 64u;
        capture expected;
        ATHENA_ALIGNAS(16) unsigned char scratch[512];
        JSON_CHECK(parse(document, 129u, options, 1u, 0u, expected, scratch, sizeof(scratch)));
        athena::json::basic_parser<capture> shallow(options);
        athena::json::error_code error;
        shallow.write_some(false, document, 129u, error);
        JSON_CHECK(error == athena::json::error::out_of_memory);
        athena::json::parse_options limited_options;
        limited_options.max_depth = 32u;
        athena::json::basic_parser<capture> limited(limited_options);
        limited.write_some(false, document, 129u, error);
        JSON_CHECK(error == athena::json::error::too_deep);
    }
    {
        char document[20003];
        document[0] = '\"';
        std::memset(document + 1, 'x', 20000u);
        document[20001] = '\"';
        document[20002] = '\0';
        capture output;
        JSON_CHECK(parse(document, 20002u, athena::json::parse_options(), 7u, 0u, output));
    }
    {
        const athena::json::parse_options options;
        athena::json::basic_parser<capture> parser(options);
        athena::json::error_code error;
        JSON_CHECK(parser.write_some(false, "null", 4u, error) == 4u && !error && parser.done());
        parser.reset();
        parser.handler().reset();
        JSON_CHECK(parser.write_some(false, "true", 4u, error) == 4u && !error && parser.done());
    }
    std::printf("JSON SAX: split-invariant grammar, UTF, precise numbers, bounded depth and reset: success\n");
    return 0;
}
