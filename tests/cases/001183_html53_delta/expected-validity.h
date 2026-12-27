typedef struct athena_test_html53_validity_t {
    const char* id; uint16_t flags;
} athena_test_html53_validity_t;
static const athena_test_html53_validity_t expected_validity[] = {
    {"cyrillic", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"chinese", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"mixed", (uint16_t)(0u)},
    {"multiple", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"ascii", (uint16_t)(0u)},
    {"bad_space", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"bad_two_at", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"bad_bracket", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"bad_dot", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"bad_unicode_space", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
    {"bad_unicode_control", (uint16_t)(ATHENA_HTML50_FORM_VALIDITY_TYPE_MISMATCH)},
};
