#include <boost/json/monotonic_resource.hpp>
#include <boost/json/stream_parser.hpp>
#include "athena.h"
#include <cstdio>
#include <cstring>

#define ADAPTER_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "Boost adapter check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

int main()
{
    const athena_feature_set_t features = athena_get_compiled_features();
    ADAPTER_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_JSON_EXTERNAL_BOOST) != 0u);
    ADAPTER_CHECK(std::strcmp(athena::json::external::source_revision(),
        "926b8eda434bf76d0beb7ab2c49a9102cc60faf9") == 0);
    unsigned char storage[4096];
    boost::json::monotonic_resource resource(storage);
    {
        athena::json::external::stream_parser parser(&resource);
        athena::json::error_code error;
        ADAPTER_CHECK(parser.write_some("[1,", 3u, error) == 3u && !error && !parser.done());
        ADAPTER_CHECK(parser.write("2]", 2u, error) == 2u && !error && parser.done());
        boost::json::value root = parser.release(error);
        ADAPTER_CHECK(!error && root.is_array() && root.as_array().size() == 2u);
        ADAPTER_CHECK(root.as_array()[0].as_int64() == 1);
        boost::json::value second = parser.release(error);
        ADAPTER_CHECK(second.is_null() && error == athena::json::error::invalid_state);
        parser.reset(&resource);
        ADAPTER_CHECK(parser.write_some("1", 1u, error) == 1u && !error && !parser.done());
        parser.finish(error);
        ADAPTER_CHECK(!error && parser.done() && parser.release(error).as_int64() == 1);
        parser.reset(&resource);
        ADAPTER_CHECK(parser.write_some("[1,2", 4u, error) == 4u && !error);
        parser.finish(error);
        ADAPTER_CHECK(error == athena::json::error::incomplete && !parser.done());
        boost::json::value incomplete = parser.release(error);
        ADAPTER_CHECK(incomplete.is_null() && error == athena::json::error::incomplete);
        parser.reset(&resource);
        ADAPTER_CHECK(parser.write_some("[]*", 3u, error) == 2u && !error && parser.done());
        ADAPTER_CHECK(parser.release(error).is_array());
        parser.reset(&resource);
        ADAPTER_CHECK(parser.write("[]*", 3u, error) == 2u && error == athena::json::error::extra_data);
        ADAPTER_CHECK(!parser.done());
        parser.reset(&resource);
        parser.enable(false);
        ADAPTER_CHECK(parser.write("null", 4u, error) == 0u && error == athena::json::error::disabled);
        ADAPTER_CHECK(!parser.done());
        parser.reset(&resource);
        ADAPTER_CHECK(!parser.enabled());
        ADAPTER_CHECK(parser.write("null", 4u, error) == 0u && error == athena::json::error::disabled);
        parser.enable(true);
        ADAPTER_CHECK(parser.write("null", 4u, error) == 4u && !error && parser.done());
        ADAPTER_CHECK(parser.release(error).is_null());
    }
    {
        athena::json::parse_options options;
        options.allow_comments = true;
        options.allow_trailing_commas = true;
        options.numbers = athena::json::number_precision::precise;
        athena::json::external::stream_parser parser(&resource, options);
        athena::json::error_code error;
        const char input[] = "/*x*/[true,0.1,]";
        ADAPTER_CHECK(parser.write(input, sizeof(input) - 1u, error) == sizeof(input) - 1u);
        ADAPTER_CHECK(!error && parser.done());
        boost::json::value root = parser.release(error);
        ADAPTER_CHECK(root.as_array().size() == 2u && root.as_array()[0].as_bool());
        ADAPTER_CHECK(root.as_array()[1].as_double() == 0.1);
    }
    std::printf("Boost.JSON external adapter: resources, chunks, finish/release, options and runtime opt-out: success\n");
    return 0;
}
