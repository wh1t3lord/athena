#include <boost/json/stream_parser.hpp>
#include <boost/json/src.hpp>
#define ATHENA_JSON_EXTERNAL_BOOST_ENABLED 0
#define ATHENA_IMPLEMENTATION
#include "athena.h"
#include <cstdio>

int main()
{
    const athena_feature_set_t features = athena_get_compiled_features();
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_JSON_EXTERNAL_BOOST) != 0u)
        return 1;
    std::printf("Boost.JSON external adapter: explicit physical opt-out with Boost headers: success\n");
    return 0;
}
