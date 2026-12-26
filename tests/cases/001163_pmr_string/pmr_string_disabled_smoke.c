#include "athena.h"

int main(void)
{
    const athena_feature_set_t features = athena_get_compiled_features();
#if ATHENA_STRING_ENABLED
    #error "ATHENA_STRING_ENABLED must be disabled in this target"
#endif
    return athena_feature_set_contains(&features, ATHENA_FEATURE_STRING) != 0u ? 1 : 0;
}
