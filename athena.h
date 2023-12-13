#ifndef _ATHENA_API_INCLUDE_GUARD_
#define _ATHENA_API_INCLUDE_GUARD_

#ifndef __cplusplus
	#include <stdbool.h>
#endif

#define ATHENA_DEF_STREAMING_STRING_SIZE 256
#define ATHENA_DEF_STRING_STORAGE_LENGTH 32768
#define ATHENA_DEF_STRING_STORAGE_SIZE 10
#define ATHENA_DEF_SESSION_COUNT 10
#define ATHENA_DEF_OS_PATH_LENGTH 260
#define ATHENA_DEF_MAX_CSS_FILES_PER_SESSION 3
#define ATHENA_DEF_HTML_MAX_TAG_LENGTH 32
#define ATHENA_DEF_HTML_MAX_TAG_ATTRIBUTE_LENGTH 32
#define ATHNEA_DEF_HTML_MAX_TAG_ATTRIBUTE_COUNT 10

typedef struct athena_handle_t
{
	void* m_p_data;
	int m_type;
} athena_handle_t;

enum athena_html_parser_type_e
{
	kHTML_1_0,
	kHTML_2_0,
	kHTML_3_2,
	kHMTL_4_0,
	kHTML_5_0
};

enum athena_css_parser_type_e
{
	kCSS_1_0,
	kCSS_2_0,
	kCSS_3_0
};

enum athena_load_file_error_codes_e
{
	kSuccess,
	kInvalidPath,
	kEmptyPath,
	kFileWithCorruptedHTML,
	kFileIsEmpty,
	kFailed = -1
};

#ifdef __cplusplus
	#define ATHENA_TEXT(text) reinterpret_cast<const char*>(u8##text)
#else
	#define ATHENA_TEXT(text) u8##text
#endif

#ifdef __cplusplus
extern "C"
{
#endif

	athena_handle_t athena_initialize_context();
	void athena_shutdown_context(athena_handle_t context);

	athena_handle_t athena_create_session(athena_handle_t context);
	void athena_shutdown_session(
		athena_handle_t context, athena_handle_t session);

	int athena_get_session_id(athena_handle_t context, athena_handle_t session);
	athena_handle_t athena_get_session_by_id(int session_id);

	int athena_get_html_parser_standard_from_session(
		athena_handle_t context, athena_handle_t session);
	int athena_get_css_parser_standard_from_session(
		athena_handle_t context, athena_handle_t session);
	const char* athena_get_html_filename_from_session(
		athena_handle_t context, athena_handle_t session);
	const char* athena_get_css_filename_from_session(
		athena_handle_t context, athena_handle_t session);

	bool athena_set_html_parser_for_session(athena_handle_t context,
		athena_handle_t session, int html_standard_version);
	bool athena_set_css_parser_for_session(athena_handle_t context,
		athena_handle_t session, int css_standard_version);

	int athena_load_html_file_for_session(athena_handle_t context,
		athena_handle_t session, const char* p_path_to_file);
	int athena_load_css_file_for_session(athena_handle_t context,
		athena_handle_t session, const char* p_path_to_file);

	void athena_shutdown_all_sessions(athena_handle_t context);
	athena_handle_t* athena_get_all_active_sessions(
		athena_handle_t context, int* p_count);

#ifdef __cplusplus
}
#endif

#endif