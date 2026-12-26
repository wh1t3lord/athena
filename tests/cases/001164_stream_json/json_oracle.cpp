#ifndef ATHENA_JSON_ENABLED
    #define ATHENA_JSON_ENABLED 1
#endif
#include "athena.h"
#include <boost/json/stream_parser.hpp>
#include <boost/json/src.hpp>
#include "parse-vectors.hpp"
#include <cstdio>
#include <cstring>

namespace
{
    void mix(uint64_t& hash, uint8_t value)
    {
        hash ^= value;
        hash *= 1099511628211ULL;
    }
    void mix_integer(uint64_t& hash, uint64_t value)
    {
        for (uint8_t index = 0u; index < 8u; ++index)
            mix(hash, (uint8_t)(value >> (index * 8u)));
    }
    void mix_text(uint64_t& hash, bool key, const char* data, size_t size)
    {
        uint64_t text_hash = 1469598103934665603ULL;
        for (size_t index = 0u; index < size; ++index)
        {
            text_hash ^= (uint8_t)data[index];
            text_hash *= 1099511628211ULL;
        }
        mix(hash, key ? 9u : 11u);
        mix_integer(hash, size);
        mix_integer(hash, text_hash);
    }

    struct capture
    {
        static constexpr size_t max_array_size = (size_t)-1;
        static constexpr size_t max_object_size = (size_t)-1;
        static constexpr size_t max_string_size = (size_t)-1;
        static constexpr size_t max_key_size = (size_t)-1;

        uint64_t digest = 1469598103934665603ULL;
        uint64_t text_hash = 1469598103934665603ULL;
        uint64_t scalar = 0u;
        uint16_t kind = 0u;
        size_t sample_size = 0u;
        bool sample_key = false;
        char sample[64];

        bool on_document_begin(athena::json::error_code&) { mix(digest, 1u); return true; }
        bool on_document_end(athena::json::error_code&) { mix(digest, 2u); return true; }
        bool on_array_begin(athena::json::error_code&) { mix(digest, 3u); return true; }
        bool on_array_end(size_t size, athena::json::error_code&)
        {
            mix(digest, 4u); mix_integer(digest, size); return true;
        }
        bool on_object_begin(athena::json::error_code&) { mix(digest, 5u); return true; }
        bool on_object_end(size_t size, athena::json::error_code&)
        {
            mix(digest, 6u); mix_integer(digest, size); return true;
        }
        void text(athena::json::string_view value, size_t total, bool key, bool final)
        {
            if (value.size() == total)
            {
                text_hash = 1469598103934665603ULL;
                sample_size = 0u;
                sample_key = key;
            }
            for (size_t index = 0u; index < value.size(); ++index)
            {
                text_hash ^= (uint8_t)value[index];
                text_hash *= 1099511628211ULL;
                if (sample_size < sizeof(sample)) sample[sample_size++] = value[index];
            }
            if (final)
            {
                mix(digest, key ? 9u : 11u);
                mix_integer(digest, total);
                mix_integer(digest, text_hash);
            }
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
            athena::json::error_code&) { mix(digest, 12u); mix_integer(digest, (uint64_t)value); kind = 1u; scalar = (uint64_t)value; return true; }
        bool on_uint64(uint64_t value, athena::json::string_view,
            athena::json::error_code&) { mix(digest, 13u); mix_integer(digest, value); kind = 2u; scalar = value; return true; }
        bool on_double(double value, athena::json::string_view,
            athena::json::error_code&)
        {
            uint64_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            mix(digest, 14u); mix_integer(digest, bits); kind = 3u; scalar = bits; return true;
        }
        bool on_bool(bool value, athena::json::error_code&)
        {
            mix(digest, value ? 15u : 16u); return true;
        }
        bool on_null(athena::json::error_code&) { mix(digest, 17u); return true; }
        bool on_comment_part(athena::json::string_view, athena::json::error_code&) { return true; }
        bool on_comment(athena::json::string_view, athena::json::error_code&) { return true; }
    };

    struct result
    {
        int error = 0;
        uint64_t digest = 0u;
        uint64_t scalar = 0u;
        uint16_t kind = 0u;
        size_t sample_size = 0u;
        bool sample_key = false;
        char sample[64];
    };

    athena::json::parse_options athena_options(bool extensions)
    {
        athena::json::parse_options options;
        options.numbers = athena::json::number_precision::precise;
        if (extensions)
        {
            options.allow_comments = true;
            options.allow_trailing_commas = true;
            options.allow_invalid_utf8 = true;
            options.allow_invalid_utf16 = true;
            options.allow_infinity_and_nan = true;
        }
        return options;
    }

    boost::json::parse_options boost_options(bool extensions)
    {
        boost::json::parse_options options;
        options.numbers = boost::json::number_precision::precise;
        if (extensions)
        {
            options.allow_comments = true;
            options.allow_trailing_commas = true;
            options.allow_invalid_utf8 = true;
            options.allow_invalid_utf16 = true;
            options.allow_infinity_and_nan = true;
        }
        return options;
    }

    result athena_parse(boost::json::string_view text, bool extensions, size_t chunk)
    {
        result output;
        const athena::json::parse_options options = athena_options(extensions);
        athena::json::basic_parser<capture> parser(options);
        athena::json::error_code error;
        if (chunk == 0u) chunk = text.size() == 0u ? 1u : text.size();
        for (size_t offset = 0u; offset < text.size(); offset += chunk)
        {
            const size_t count = text.size() - offset < chunk ? text.size() - offset : chunk;
            const size_t consumed = parser.write_some(true, text.data() + offset, count, error);
            if (!error && consumed != count && parser.done())
            {
                error = athena::json::error::extra_data;
                parser.fail(error);
            }
            if (error)
            {
                output.error = error.value();
                return output;
            }
        }
        parser.write_some(false, "", 0u, error);
        if (!error && !parser.done()) error = athena::json::error::incomplete;
        if (error)
        {
            output.error = error.value();
            return output;
        }
        output.digest = parser.handler().digest;
        output.kind = parser.handler().kind;
        output.scalar = parser.handler().scalar;
        output.sample_size = parser.handler().sample_size;
        output.sample_key = parser.handler().sample_key;
        std::memcpy(output.sample, parser.handler().sample, output.sample_size);
        return output;
    }

    struct boost_frame
    {
        const boost::json::value* value;
        boost::json::array::const_iterator array;
        boost::json::object::const_iterator object;
        uint64_t count;
        uint8_t phase;
    };

    uint64_t boost_digest(const boost::json::value& root)
    {
        uint64_t hash = 1469598103934665603ULL;
        boost_frame stack[40];
        uint16_t depth = 1u;
        stack[0].value = &root;
        stack[0].phase = 0u;
        mix(hash, 1u);
        while (depth != 0u)
        {
            boost_frame& frame = stack[depth - 1u];
            const boost::json::value& value = *frame.value;
            if (frame.phase == 0u)
            {
                frame.phase = 1u;
                if (value.is_array())
                {
                    mix(hash, 3u);
                    frame.count = value.as_array().size();
                    frame.array = value.as_array().begin();
                    if (frame.count == 0u)
                    {
                        mix(hash, 4u); mix_integer(hash, 0u); --depth;
                    }
                    continue;
                }
                if (value.is_object())
                {
                    mix(hash, 5u);
                    frame.count = value.as_object().size();
                    frame.object = value.as_object().begin();
                    if (frame.count == 0u)
                    {
                        mix(hash, 6u); mix_integer(hash, 0u); --depth;
                    }
                    continue;
                }
                if (value.is_string())
                {
                    const boost::json::string& text = value.as_string();
                    mix_text(hash, false, text.data(), text.size());
                }
                else if (value.is_int64())
                {
                    mix(hash, 12u); mix_integer(hash, (uint64_t)value.as_int64());
                }
                else if (value.is_uint64())
                {
                    mix(hash, 13u); mix_integer(hash, value.as_uint64());
                }
                else if (value.is_double())
                {
                    uint64_t bits;
                    const double number = value.as_double();
                    std::memcpy(&bits, &number, sizeof(bits));
                    mix(hash, 14u); mix_integer(hash, bits);
                }
                else if (value.is_bool()) mix(hash, value.as_bool() ? 15u : 16u);
                else mix(hash, 17u);
                --depth;
                continue;
            }
            if (value.is_array())
            {
                if (frame.array != value.as_array().end())
                {
                    stack[depth].value = &*frame.array;
                    stack[depth].phase = 0u;
                    ++frame.array;
                    ++depth;
                }
                else
                {
                    mix(hash, 4u); mix_integer(hash, frame.count); --depth;
                }
                continue;
            }
            if (frame.object != value.as_object().end())
            {
                const boost::json::key_value_pair& pair = *frame.object;
                mix_text(hash, true, pair.key().data(), pair.key().size());
                stack[depth].value = &pair.value();
                stack[depth].phase = 0u;
                ++frame.object;
                ++depth;
            }
            else
            {
                mix(hash, 6u); mix_integer(hash, frame.count); --depth;
            }
        }
        mix(hash, 2u);
        return hash;
    }

    void boost_sample(const boost::json::value& value, result& output, bool key = false)
    {
        if (value.is_int64()) { output.kind = 1u; output.scalar = (uint64_t)value.as_int64(); }
        else if (value.is_uint64()) { output.kind = 2u; output.scalar = value.as_uint64(); }
        else if (value.is_double())
        {
            const double number = value.as_double();
            output.kind = 3u;
            std::memcpy(&output.scalar, &number, sizeof(output.scalar));
        }
        if (value.is_string())
        {
            const boost::json::string& text = value.as_string();
            output.sample_size = text.size() < sizeof(output.sample) ? text.size() : sizeof(output.sample);
            output.sample_key = key;
            std::memcpy(output.sample, text.data(), output.sample_size);
        }
        else if (value.is_array() && !value.as_array().empty() && value.as_array()[0].is_string())
            boost_sample(value.as_array()[0], output);
        else if (value.is_object() && !value.as_object().empty())
        {
            const boost::json::key_value_pair& pair = *value.as_object().begin();
            output.sample_size = pair.key().size() < sizeof(output.sample) ? pair.key().size() : sizeof(output.sample);
            output.sample_key = true;
            std::memcpy(output.sample, pair.key().data(), output.sample_size);
        }
    }

    result boost_parse(boost::json::string_view text, bool extensions, size_t chunk)
    {
        result output;
        boost::json::stream_parser parser(boost::json::storage_ptr(), boost_options(extensions));
        boost::system::error_code error;
        if (chunk == 0u) chunk = text.size() == 0u ? 1u : text.size();
        for (size_t offset = 0u; offset < text.size(); offset += chunk)
        {
            const size_t count = text.size() - offset < chunk ? text.size() - offset : chunk;
            parser.write(text.data() + offset, count, error);
            if (error)
            {
                output.error = error.value();
                return output;
            }
        }
        parser.finish(error);
        if (error || !parser.done())
        {
            output.error = error ? error.value() : 3;
            return output;
        }
        const boost::json::value value = parser.release();
        output.digest = boost_digest(value);
        boost_sample(value, output);
        return output;
    }

    bool serialization_matches(boost::json::string_view text, bool extensions)
    {
        boost::json::stream_parser boost_reader(boost::json::storage_ptr(), boost_options(extensions));
        boost::system::error_code boost_error;
        boost_reader.write(text.data(), text.size(), boost_error);
        if (boost_error) return false;
        boost_reader.finish(boost_error);
        if (boost_error || !boost_reader.done()) return false;
        const boost::json::value expected = boost_reader.release();
        athena::system_memory_resource memory;
        const athena::json::parse_options options = athena_options(extensions);
        athena::json::stream_parser athena_reader(&memory, options);
        athena::json::error_code athena_error;
        athena_reader.write(text.data(), text.size(), athena_error);
        if (athena_error) return false;
        const athena::json::value actual = athena_reader.release(athena_error);
        if (athena_error) return false;
        boost::json::serialize_options boost_serialize_options;
        boost_serialize_options.allow_infinity_and_nan = extensions;
        athena::json::serialize_options athena_serialize_options;
        athena_serialize_options.allow_infinity_and_nan = extensions;
        boost::json::serializer expected_serializer(boost_serialize_options);
        expected_serializer.reset(&expected);
        athena::json::serializer actual_serializer(athena_serialize_options);
        actual_serializer.reset(&actual);
        char expected_bytes[8192];
        char actual_bytes[8192];
        size_t expected_size = 0u;
        size_t actual_size = 0u;
        while (!expected_serializer.done())
        {
            char byte[1];
            const boost::json::string_view part = expected_serializer.read(byte);
            if (part.size() != 1u || expected_size == sizeof(expected_bytes)) return false;
            expected_bytes[expected_size++] = part[0];
        }
        while (!actual_serializer.done())
        {
            char byte[1];
            const athena::json::string_view part = actual_serializer.read(byte);
            if (part.size() != 1u || actual_size == sizeof(actual_bytes)) return false;
            actual_bytes[actual_size++] = part[0];
        }
        return expected_size == actual_size &&
            (expected_size == 0u || std::memcmp(expected_bytes, actual_bytes, expected_size) == 0);
    }

    bool duplicate_case(boost::json::string_view name)
    {
        return std::strstr(name.data(), "duplicat") != 0;
    }

    bool pinned_chunk_anomaly(boost::json::string_view name, bool extensions)
    {
        return extensions && std::strcmp(name.data(), "string_incomplete_surrogates_escape_valid") == 0;
    }

    bool report_mismatch(boost::json::string_view name, size_t chunk,
        const result& expected, const result& actual)
    {
        if (expected.error != actual.error)
        {
            std::fprintf(stderr, "%.*s chunk=%u: Boost=%d, Athena=%d\n",
                (int)name.size(), name.data(), (unsigned)chunk, expected.error, actual.error);
            return true;
        }
        if (expected.error == 0 && expected.digest != actual.digest)
        {
            std::fprintf(stderr, "%.*s chunk=%u: digest mismatch, Boost kind=%u scalar=%llX, Athena kind=%u scalar=%llX\n",
                (int)name.size(), name.data(), (unsigned)chunk, expected.kind,
                (unsigned long long)expected.scalar, actual.kind, (unsigned long long)actual.scalar);
            std::fprintf(stderr, "  Boost text:");
            for (size_t index = 0u; index < expected.sample_size; ++index)
                std::fprintf(stderr, " %02X", (unsigned char)expected.sample[index]);
            std::fprintf(stderr, "\n  Athena text:");
            for (size_t index = 0u; index < actual.sample_size; ++index)
                std::fprintf(stderr, " %02X", (unsigned char)actual.sample[index]);
            std::fprintf(stderr, "\n");
            return true;
        }
        return false;
    }
}

int main()
{
    unsigned mismatches = 0u;
    unsigned comparisons = 0u;
    unsigned duplicate_key_checks = 0u;
    unsigned upstream_chunk_anomalies = 0u;
    const boost::json::parse_vectors vectors;
    for (const boost::json::parse_vectors::item& vector : vectors)
    {
        for (uint8_t extensions = 0u; extensions < 2u; ++extensions)
        {
            if (extensions == 0u && vector.result == 'i') continue;
            const result expected = boost_parse(vector.text, extensions != 0u, 0u);
            const result actual = athena_parse(vector.text, extensions != 0u, 0u);
            ++comparisons;
            const bool duplicate = duplicate_case(vector.name) && expected.error == 0 && actual.error == 0;
            bool mismatch = duplicate ? expected.error != actual.error :
                report_mismatch(vector.name, 0u, expected, actual);
            if (extensions == 0u && vector.result == 'y' && actual.error != 0) mismatch = true;
            if (extensions == 0u && vector.result == 'n' && actual.error == 0) mismatch = true;
            if (mismatch) ++mismatches;
            if (expected.error == 0 && actual.error == 0)
            {
                if (!serialization_matches(vector.text, extensions != 0u))
                {
                    std::fprintf(stderr, "%.*s: serialization mismatch\n",
                        (int)vector.name.size(), vector.name.data());
                    ++mismatches;
                }
                if (duplicate) ++duplicate_key_checks;
            }
            if (expected.error == 0 && actual.error == 0 && !duplicate)
            {
                const result expected_stream = boost_parse(vector.text, extensions != 0u, 1u);
                const result actual_stream = athena_parse(vector.text, extensions != 0u, 1u);
                ++comparisons;
                const bool anomaly = pinned_chunk_anomaly(vector.name, extensions != 0u) &&
                    expected_stream.digest != expected.digest && actual_stream.digest == actual.digest;
                if (anomaly)
                {
                    ++upstream_chunk_anomalies;
                    if (expected_stream.error != actual_stream.error || actual_stream.digest != actual.digest)
                        ++mismatches;
                }
                else if (report_mismatch(vector.name, 1u, expected_stream, actual_stream) ||
                    expected_stream.digest != expected.digest || actual_stream.digest != actual.digest)
                    ++mismatches;
            }
            if (mismatches >= 24u) break;
        }
        if (mismatches >= 24u) break;
    }
    std::printf("Boost.JSON differential: %u comparisons, %u mismatches, %u duplicate-key serialization checks, %u upstream chunk anomalies\n",
        comparisons, mismatches, duplicate_key_checks, upstream_chunk_anomalies);
    return mismatches == 0u ? 0 : 1;
}
