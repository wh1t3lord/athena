#ifndef _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_
#define _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_

#include "athena_ecs.h"
#include "std/athena_string.h"
#include "athena_preprocessor.h"

/// \~english @brief This component enables CSS 1.0 standard for HTML document.
/// (for detailed description how CSS components work you need to see section )
/// \~russian @brief
typedef struct athena_component_css_standard_1_0
{
	athena_entity_t m_ecs_enum_id;
} athena_component_css_standard_1_0;

/// \~english @brief This component enables CSS 2.0/+2 (but it is last of +2)
/// standard for HTML document. There is no reason for implementing 2.0
/// standard. (for detailed description how CSS components work you need to see
/// section )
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

	/// \~english @brief from CSS 1.0
	float m_margin_top;
	/// \~english @brief from CSS 1.0
	float m_margin_right;
	/// \~english @brief from CSS 1.0
	float m_margin_bottom;
	/// \~english @brief from CSS 1.0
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
	/// state as -1 (or any negative value)
	kNone = -1
};

typedef struct athena_component_css_declaration_display
{
	athena_entity_t m_ecs_enum_id;

	int m_display_type;
} athena_component_css_declaration_display;

typedef enum
{
	/// \~english @brief CSS 1.0 colors
	kAqua,
	/// \~english @brief CSS 1.0 colors
	kBlack,
	/// \~english @brief CSS 1.0 colors
	kBlue,
	/// \~english @brief CSS 1.0 colors
	kFuchsia,
	/// \~english @brief CSS 1.0 colors
	kGray,
	/// \~english @brief CSS 1.0 colors
	kGreen,
	/// \~english @brief CSS 1.0 colors
	kLime,
	/// \~english @brief CSS 1.0 colors
	kMaroon,
	/// \~english @brief CSS 1.0 colors
	kNavy,
	/// \~english @brief CSS 1.0 colors
	kOlive,
	/// \~english @brief CSS 1.0 colors
	kPurple,
	/// \~english @brief CSS 1.0 colors
	kRed,
	/// \~english @brief CSS 1.0 colors
	kSilver,
	/// \~english @brief CSS 1.0 colors
	kTeal,
	/// \~english @brief CSS 1.0 colors
	kWhite,
	/// \~english @brief CSS 1.0 colors
	kYellow
} eAthenaCSSDeclarationColorKeyword;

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

typedef enum
{
	kRepeat,
	kRepeatX,
	kRepeatY,
	kNoRepeat
} eAthenaCSSDeclarationBackgroundRepeatType;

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

typedef enum
{
	kTop,
	kRight,
	kBottom,
	kLeft,
	kCenter
} eAthenaCSSDeclarationBackgroundPositionType;

typedef struct athena_component_css_declaration_background_position
{
	athena_entity_t m_ecs_enum_id;
	float m_background_width;
	float m_background_height;
} athena_component_css_declaration_background_position;

typedef struct athena_component_css_declaration_font_family
{
	athena_entity_t m_ecs_enum_id;
	// TODO: make configurable for user both values the amount of strings and
	// the length of each string
	athena_char_t
		m_strings[ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_AMOUNT]
				 [ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_LENGTH];
} athena_component_css_declaration_font_family;

typedef struct athena_component_css_declaration_line_height
{
	athena_entity_t m_ecs_enum_id;
	/// \~english @brief from CSS 1.0
	float m_height;
} athena_component_css_declaration_line_height;

#endif