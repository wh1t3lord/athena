#ifndef _ATHENA_API_INCLUDE_GUARD_
#define _ATHENA_API_INCLUDE_GUARD_

#ifndef __cplusplus
	#include <stdbool.h>
#endif

typedef struct athena_handle_t
{
	void* data;
	int type;
} athena_handle_t;

enum eAthenaStatusCodes
{
	kSuccess,
	kInvalidPath,
	kEmptyPath,
	kFileIsEmpty,
	kFailed = -1
};

	enum class eAthenaTagType : int
	{
		kButton,
		kTable,
		kVideo,
		kImageRaster,
		kImageSVG,
		kText,
		kList,
		kUnknown = -1
	};

	enum eAthenaTagBehaviour
	{
		kNone = 0
		kClickable = 1 << 1,
		kHoverable = 1 << 2,
		kFocusable = 1 << 3,
		kDraggable = 1 << 4,
		kScrollable = 1 << 5,
		kResizable = 1 << 6,
		kSelectable = 1 << 7,
		kEditable = 1 << 8
	};

#define ATHENA_SESSION_NAME_LENGTH 4 
#define ATHENA_IMAGE_NAME_LENGTH 8
#define ATHENA_MAX_SESSIONS_COUNT 1
#define ATHENA_MAX_PAGES_COUNT 1
#define ATHENA_MAX_TAG_COUNT_PER_PAGE 256
#define ATHENA_SUPPORT_REALLOCATION 0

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

	unsigned int athena_get_version();

#ifdef __cplusplus
}
#endif

#endif