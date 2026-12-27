#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_SNAPSHOT_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 snapshot check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static int html50_snapshot_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_snapshot_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_snapshot_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static athena_html50_control_snapshot_t html50_snapshot_record(uint16_t node,
    uint16_t flags, uint16_t state, const char* value)
{
    athena_html50_control_snapshot_t result;
    result.struct_size = (uint16_t)sizeof(result);
    result.struct_version = ATHENA_HTML50_CONTROL_SNAPSHOT_VERSION;
    result.node_index = node;
    result.flags = flags;
    result.state = state;
    result.reserved = 0u;
    result.value = (flags & ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE) != 0u ?
        athena_text_view_from_z(value) : athena_text_view_make(0, 0u);
    return result;
}

static athena_html50_form_submission_t html50_snapshot_submitter(uint16_t node)
{
    athena_html50_form_submission_t result;
    result.struct_size = (uint16_t)sizeof(result);
    result.struct_version = ATHENA_HTML50_FORM_SUBMISSION_VERSION;
    result.submitter_node = node;
    result.image_x = 0u;
    result.image_y = 0u;
    result.flags = 0u;
    return result;
}

static void html50_snapshot_sort(athena_html50_control_snapshot_t* records, uint16_t count)
{
    uint16_t index;
    for (index = 1u; index < count; ++index)
    {
        const athena_html50_control_snapshot_t value = records[index];
        uint16_t position = index;
        while (position != 0u && records[position - 1u].node_index > value.node_index)
        {
            records[position] = records[position - 1u];
            --position;
        }
        records[position] = value;
    }
}

static athena_html50_form_snapshot_t html50_snapshot_view(
    athena_html50_control_snapshot_t* records, uint16_t count)
{
    athena_html50_form_snapshot_t result;
    result.struct_size = (uint16_t)sizeof(result);
    result.struct_version = ATHENA_HTML50_CONTROL_SNAPSHOT_VERSION;
    result.control_count = count;
    result.reserved = 0u;
    result.controls = records;
    return result;
}

static int html50_snapshot_request(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* label, const char* submitter_id,
    athena_html50_control_snapshot_t* records, uint16_t count,
    athena_html50_form_method_t method, const char* target, const char* body,
    uint16_t fields)
{
    char output[2048];
    athena_html50_form_request_t request;
    athena_html50_form_submission_t submission;
    const athena_html50_form_submission_t* selected = 0;
    const uint16_t form = html50_snapshot_find(image, "snapshot");
    html50_snapshot_sort(records, count);
    athena_html50_form_snapshot_t snapshot = html50_snapshot_view(records, count);
    if (submitter_id != 0)
    {
        submission = html50_snapshot_submitter(html50_snapshot_find(image, submitter_id));
        selected = &submission;
    }
    const athena_status_t status = athena_html50_form_encode_snapshot(image, config, form,
        selected, &snapshot, method, output, (uint32_t)sizeof(output), &request);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html5.0 snapshot status: %s = %d\n", label, (int)status);
        return 0;
    }
    if (!html50_snapshot_equal(request.target, target) ||
        !html50_snapshot_equal(request.body, body) || request.method != method ||
        request.field_count != fields)
    {
        printf("html5.0 snapshot mismatch: %s, target=%.*s body=%.*s fields=%u method=%d\n",
            label, (int)request.target.size, request.target.data, (int)request.body.size,
            request.body.data, (unsigned int)request.field_count, (int)request.method);
        return 0;
    }
    printf("snapshot|%s|%s|%.*s|%.*s|%u\n", label,
        method == ATHENA_HTML20_FORM_METHOD_GET ? "GET" : "POST",
        (int)request.target.size, request.target.data, (int)request.body.size,
        request.body.data, (unsigned int)request.field_count);
    return 1;
}

static athena_status_t html50_snapshot_status(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* form_id,
    athena_html50_control_snapshot_t* records, uint16_t count)
{
    char output[2048];
    athena_html50_form_request_t request;
    athena_html50_form_snapshot_t snapshot = html50_snapshot_view(records, count);
    return athena_html50_form_encode_snapshot(image, config,
        html50_snapshot_find(image, form_id), 0, &snapshot, ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request);
}

int main(int argc, char** argv)
{
    static const char initial_body[] =
        "text=initial&check=yes&radio=a&single=a&multiple=a&multiple=c&area=initial";
    static const char changed[] =
        "snapshot?text=changed&uncheck=yes&radio=B&single=B2&multiple=B2&"
        "area=line1%0D%0Aline2&go=activated";
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_html50_control_snapshot_t records[16];
    athena_test_render_io_t io;
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic;
    athena_config_t config = athena_config_create();
    athena_html50_form_request_t request;
    athena_html50_form_snapshot_t malformed;
    uint16_t form;
    uint16_t count;
    char output[2048];
    if (argc != 2) return 1;
    HTML50_SNAPSHOT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML50_SNAPSHOT_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_SNAPSHOT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    form = html50_snapshot_find(&semantic, "snapshot");
    HTML50_SNAPSHOT_CHECK(form != ATHENA_INVALID_ID16);
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_equal(request.body, initial_body) &&
        request.field_count == 7u);
    printf("snapshot|initial|POST|%.*s|%.*s|%u\n", (int)request.target.size,
        request.target.data, (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    count = 0u;
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "text"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "changed");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "check"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "uncheck"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 1u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS | ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE,
        1u, "B");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "single_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "single_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS | ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE,
        1u, "B2");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS | ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE,
        1u, "B2");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_c"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "area"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "line1\nline2");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "submit"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "activated");
    HTML50_SNAPSHOT_CHECK(count == 12u);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_request(&semantic, &config, "changed", "submit",
        records, count, ATHENA_HTML20_FORM_METHOD_GET, changed, "", 7u));
    count = 0u;
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "text"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "");
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "check"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "single_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "single_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "multiple_c"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 0u, 0);
    records[count++] = html50_snapshot_record(html50_snapshot_find(&semantic, "area"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "");
    HTML50_SNAPSHOT_CHECK(html50_snapshot_request(&semantic, &config, "empty", 0,
        records, count, ATHENA_HTML20_FORM_METHOD_POST, "snapshot", "text=&single=a&area=", 3u));
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode(&semantic, &config, form,
        ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_SUCCESS);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_equal(request.body, initial_body) &&
        request.field_count == 7u);
    printf("snapshot|initial_again|POST|%.*s|%.*s|%u\n", (int)request.target.size,
        request.target.data, (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_b"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 1u, 0);
    records[1] = html50_snapshot_record(html50_snapshot_find(&semantic, "radio_a"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 1u, 0);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 2u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    records[1] = records[0];
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 2u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "text"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS, 1u, 0);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 1u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "file"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "fake");
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "file_form", records, 1u) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "other"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "wrong");
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 1u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "check"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS, 2u, 0);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 1u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    records[0] = html50_snapshot_record(html50_snapshot_find(&semantic, "text"),
        ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE, 0u, "x");
    records[0].value = athena_text_view_make(0, 1u);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", records, 1u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    malformed = html50_snapshot_view(records, 1u);
    malformed.struct_size = 0u;
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode_snapshot(&semantic, &config, form, 0,
        &malformed, ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    malformed = html50_snapshot_view(0, 1u);
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode_snapshot(&semantic, &config, form, 0,
        &malformed, ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output),
        &request) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode(&semantic, &config,
        html50_snapshot_find(&semantic, "keygen_form"), ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode(&semantic, &config,
        html50_snapshot_find(&semantic, "object_form"), ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_SNAPSHOT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_SNAPSHOT_CHECK(html50_snapshot_status(&semantic, &config, "snapshot", 0, 0u) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_SNAPSHOT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0, 1u) ==
        ATHENA_STATUS_SUCCESS);
    malformed = html50_snapshot_view(0, 0u);
    HTML50_SNAPSHOT_CHECK(athena_html50_form_encode_snapshot(&semantic, &config, form, 0,
        &malformed, ATHENA_HTML20_FORM_METHOD_POST, output, 1u,
        &request) == ATHENA_STATUS_OUT_OF_MEMORY);
    printf("html5.0 snapshots: value/checked/selected overrides, validation and no retained state: success\n");
    return 0;
}
