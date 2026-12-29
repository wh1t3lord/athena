#include "../../support/render_test.h"

#define BORDER_SHORTHAND_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled border shorthand check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[40960];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_config_t config = athena_config_create();
    athena_feature_extension_t extension = athena_feature_extension_create();
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    BORDER_SHORTHAND_DISABLED_CHECK(!athena_feature_set_contains_extension(&features,
        ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND));
    BORDER_SHORTHAND_DISABLED_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND, 1u) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_DISABLED_CHECK(athena_feature_extension_validate(&extension) ==
        ATHENA_STATUS_NOT_COMPILED);
    BORDER_SHORTHAND_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BORDER_SHORTHAND_DISABLED_CHECK(frame.commands.count == 607u);
    extension = athena_feature_extension_create();
    BORDER_SHORTHAND_DISABLED_CHECK(athena_semantic_open_config_ex(&package, &config, &extension,
        &image) == ATHENA_STATUS_UNSUPPORTED_FEATURE && image.struct_size == 0u);
    printf("CSS1 border-shorthand: compile-disabled feature 65 rejects runtime profile; baked records remain compatible: success\n");
    return 0;
}
