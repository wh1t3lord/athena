#ifndef _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_
#define _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_

#include "athena_ecs.h"
#include "std/athena_string.h"

/// \~english @brief This component enables CSS 1.0 standard for HTML document.
/// (for detailed description how CSS components work you need to see section )
/// \~russian @brief
typedef struct athena_component_css_standard_1_0
{
	athena_entity_t m_ecs_enum_id;
} athena_component_css_standard_1_0;

/// \~english @brief This component enables CSS 2.0/+2 (but it is last of +2) standard
/// for HTML document. There is no reason for implementing 2.0 standard. (for
/// detailed description how CSS components work you need to see section )
typedef struct athena_component_css_standard_2_1
{
	athena_entity_t m_ecs_enum_id;
} athena_component_css_standard_2_1;

/// \~english @brief This component enables CSS 3.0 standard for HTML document.
/// (for detailed description how CSS components work you need to see section )
/// \~russian @brief
typedef struct athena_component_css_standard_3_0
{
	athena_entity_t m_ecs_enum_id;
} athena_component_css_standard_3_0;

/// \~english @brief This component stands for creating validation of HTML using
/// HTML 2.0 standard
/// \~russian @brief
typedef struct athena_component_html_2_0_validation
{
	athena_entity_t m_ecs_enum_id;
} athena_component_html_2_0_validation;

typedef struct athena_component_css_declaration_margin
{
	athena_entity_t m_ecs_enum_id;

	float m_margin_top;
	float m_margin_right;
	float m_margin_bottom;
	float m_margin_left;

} athena_component_css_formatting;

typedef struct athena_component_css_declaration_padding
{
	athena_entity_t m_ecs_enum_id;

	float m_padding_top;
	float m_padding_right;
	float m_padding_bottom;
	float m_padding_left;
} athena_component_css_declaration_padding;

enum eAthenaCSSDeclarationDisplayType
{
	/// \~english @brief this is from CSS 1.0
	kBlock,
	/// \~english @brief this is from CSS 1.0
	kInline,
	/// \~english @brief this is from CSS 1.0
	kListItem,

	/// \~english @brief by our standard we specify every 'None' or 'Unknown'
	/// state as -1
	kNone = -1
};

typedef struct athena_component_css_declaration_display
{
	athena_entity_t m_ecs_enum_id;

	int m_display_type;
} athena_component_css_declaration_display;

enum eAthenaCSSDeclarationColorKeyword
{
	/// @brief CSS 1.0 colors
	kAqua,
	/// @brief CSS 1.0 colors
	kBlack,
	/// @brief CSS 1.0 colors
	kBlue,
	/// @brief CSS 1.0 colors
	kFuchsia,
	/// @brief CSS 1.0 colors
	kGray,
	/// @brief CSS 1.0 colors
	kGreen,
	/// @brief CSS 1.0 colors
	kLime,
	/// @brief CSS 1.0 colors
	kMaroon,
	/// @brief CSS 1.0 colors
	kNavy,
	/// @brief CSS 1.0 colors
	kOlive,
	/// @brief CSS 1.0 colors
	kPurple,
	/// @brief CSS 1.0 colors
	kRed,
	/// @brief CSS 1.0 colors
	kSilver,
	/// @brief CSS 1.0 colors
	kTeal,
	/// @brief CSS 1.0 colors
	kWhite,
	/// @brief CSS 1.0 colors
	kYellow
};

typedef struct athena_component_css_declaration_color
{
	athena_entity_t m_ecs_enum_id;

	float m_red;
	float m_green;
	float m_blue;
} athena_component_css_declaration_color;

typedef struct athena_component_css_declaration_background_color
{
	athena_entity_t m_ecs_enum_id;
	athena_component_css_declaration_color m_color;
} athena_component_css_declaration_background_color;

typedef struct athena_component_css_declaration_background_image
{
	athena_entity_t m_ecs_enum_id;
	// TODO: make for changable for user by preprocessor
	athena_char_t m_url[260];
} athena_component_css_declaration_background_image;

enum eAthenaCSSDeclarationBackgroundRepeatType
{
	kRepeat,
	kRepeatX,
	kRepeatY,
	kNoRepeat
};

typedef struct athena_component_css_declaration_background_repeat
{
	athena_entity_t m_ecs_enum_id;
	int m_repeat_type;
} athena_component_css_declaration_background_repeat;

enum eAthenaCSSDeclarationBackgroundAttachmentType
{
	kScroll,
	kFixed
};

typedef struct athena_component_css_declaration_background_attachment
{
	athena_entity_t m_ecs_enum_id;
	int m_attachment_type;
} athena_component_css_declaration_background_attachment;

enum eAthenaCSSDeclarationBackgroundPositionType
{
	kTop,
	kRight,
	kBottom,
	kLeft,
	kCenter
};

typedef struct athena_component_css_declaration_background_position
{
	athena_entity_t m_ecs_enum_id;
	float m_background_width;
	float m_background_height;
} athena_component_css_declaration_background_position;

#endif