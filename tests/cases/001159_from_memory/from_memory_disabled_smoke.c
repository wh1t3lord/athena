#include "athena.h"
#include <string.h>

int main(void)
{
    athena_source_compile_config_t config = athena_source_compile_config_create();
    athena_source_session_t session;
    athena_source_document_t document;
    athena_source_input_t input;
    athena_source_reference_t reference;
    athena_source_dependency_t dependency;
    athena_source_output_t output;
    uint16_t id = 0u;
    memset(&session, 0xCD, sizeof(session));
    memset(&document, 0, sizeof(document));
    memset(&input, 0, sizeof(input));
    memset(&reference, 0, sizeof(reference));
    memset(&dependency, 0, sizeof(dependency));
    memset(&output, 0, sizeof(output));
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        if (athena_feature_set_contains(&features, ATHENA_FEATURE_SOURCE_COMPILER) != 0u)
            return 10;
    }
    if (athena_source_compile_init(&session, &config) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_source_compile_add_document(&session, &document, &id) !=
        ATHENA_STATUS_NOT_COMPILED) return 2;
    if (athena_source_compile_set_default(&session, document.name) !=
        ATHENA_STATUS_NOT_COMPILED) return 3;
    if (athena_source_compile_add_source(&session, &input, &id) !=
        ATHENA_STATUS_NOT_COMPILED) return 4;
    if (athena_source_compile_add_reference(&session, &reference) !=
        ATHENA_STATUS_NOT_COMPILED) return 5;
    if (athena_source_compile_add_dependency(&session, &dependency) !=
        ATHENA_STATUS_NOT_COMPILED) return 6;
    if (athena_source_compile_finish(&session, &output) != ATHENA_STATUS_NOT_COMPILED) return 7;
    if (athena_source_compile_cancel(&session) != ATHENA_STATUS_NOT_COMPILED) return 8;
    athena_source_compile_release(&session);
    return session.state == 0 && session.struct_size == 0u ? 0 : 9;
}
