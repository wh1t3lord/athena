#include "athena.h"

#include <vector>
#include <memory_resource>

#define ATHENA_VERSION 0,0,1

#define ATHENA_MAKE_VERSION(major, minor, patch) \
    ((((uint32_t)(major)) << 22) | (((uint32_t)(minor)) << 12) | ((uint32_t)(patch)))


/*

*/

namespace athena
{
	enum class ColorFormat {
		RGBA,  // 0xRRGGBBAA
		ARGB,  // 0xAARRGGBB  
		ABGR,  // 0xAABBGGRR
		BGRA   // 0xBBGGRRAA
	};

	template<ColorFormat Format = ColorFormat::RGBA>
	inline uint32_t pack_color(float r, float g, float b, float a) {
		uint32_t R = static_cast<uint32_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f);
		uint32_t G = static_cast<uint32_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
		uint32_t B = static_cast<uint32_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f);
		uint32_t A = static_cast<uint32_t>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
		
		if constexpr (Format == ColorFormat::RGBA) {
			return (R << 24) | (G << 16) | (B << 8) | A;
		} else if constexpr (Format == ColorFormat::ARGB) {
			return (A << 24) | (R << 16) | (G << 8) | B;
		} else if constexpr (Format == ColorFormat::ABGR) {
			return (A << 24) | (B << 16) | (G << 8) | R;
		} else if constexpr (Format == ColorFormat::BGRA) {
			return (B << 24) | (G << 16) | (R << 8) | A;
		}
	}

	struct blending_manager_t
	{

	};

	struct transition_manager_t
	{

	};

	struct style_t
	{
		bool animating;
		// packed RGBA
		unsigned int color;
		char image_name[ATHENA_IMAGE_NAME_LENGTH];
	};

	struct tag_t
	{
		eTagType type = eTagType::kUnknown;
		eTagFunctions behaviour = eTagFunctions::kNone;

	};

	struct page_t
	{
		std::pmr::vector<tag_t> tags;
	};

	struct session_t
	{
		std::pmr::vector<page_t> pages;
		char name[ATHENA_SESSION_NAME_LENGTH];
	};

	struct context_t
	{
		std::pmr::vector<session_t> sessions;
	};
}

athena_handle_t athena_initialize_context()
{

}

void athena_shutdown_context(athena_handle_t context)
{

}

athena_handle_t athena_create_session(athena_handle_t context)
{

}

void athena_shutdown_session(
		athena_handle_t context, athena_handle_t session)
{

}

int athena_get_session_id(athena_handle_t context, athena_handle_t session)
{}

athena_handle_t athena_get_session_by_id(int session_id)
{

}

unsigned int athena_get_version() 
{
	return unsigned int(ATHENA_MAKE_VERSION(ATHENA_VERSION));
}