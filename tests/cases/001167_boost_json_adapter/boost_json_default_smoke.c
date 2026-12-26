#include "athena.h"
#include <stdio.h>

int main(void)
{
    const athena_feature_set_t features = athena_get_compiled_features();
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_JSON) == 0u) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_JSON_EXTERNAL_BOOST) != 0u) return 1;
    puts("Boost.JSON external adapter: default core needs no Boost headers: success");
    return 0;
}
