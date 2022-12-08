#ifndef _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_
#define _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_

#include "athena_ecs.h"
#include "std/athena_string.h"
#include "athena_preprocessor.h"

typedef enum
{
	/// \~english @brief cm
	kLengthUnit_Centimeters,

	/// \~english @brief mm
	kLengthUnit_Millimeters,

	/// \~english @brief Q
	kLengthUnit_QuarterMillimeters,

	/// \~english @brief in
	kLengthUnit_Inches,

	/// \~english @brief pc
	kLengthUnit_Picas,

	/// \~english @brief pt
	kLengthUnit_Points,

	/// \~english @brief px
	kLengthUnit_Pixels,

	/// \~english @brief %
	kLengthUnit_Percentage,

	/// \~english @brief em, Font size of the parent, in the case of
	/// typographical properties like font-size, and font size of the element
	/// itself, in the case of other properties like width.
	kLengthUnit_EM,
	/// \~english @brief ex, x-height of the element's font.
	kLengthUnit_EX,
	/// \~english @brief ch, The advance measure (width) of the glyph "0" of the
	/// element's font.
	kLengthUnit_CH,
	/// \~english @brief rem, Font size of the root element.
	kLengthUnit_REM,
	/// \~english @brief lh, Line height of the element.
	kLengthUnit_LH,
	/// \~english @brief rlh, Line height of the root element. When used on the
	/// font-size or line-height properties of the root element, it refers to
	/// the properties' initial value.
	kLengthUnit_RLH,
	/// \~english @brief vw, 1% of the viewport's width.
	kLengthUnit_VW,
	/// \~english @brief vh, 1% of the viewport's height.
	kLengthUnit_VH,
	/// \~english @brief vmin, 1% of the viewport's smaller dimension.
	kLengthUnit_VMIN,
	/// \~english @brief vmax, 1% of the viewport's larger dimension.
	kLengthUnit_VMAX,
	/// \~english @brief vb, 1% of the size of the initial containing block in
	/// the direction of the root element's block axis.
	kLengthUnit_VB,
	/// \~english @brief vi, 1% of the size of the initial containing block in
	/// the direction of the root element's inline axis.
	kLengthUnit_VI,
	/// \~english @brief svw, 1% of the small viewport's width
	kLengthUnit_SVW,
	/// \~english @brief svh, 1% of the small viewport's height
	kLengthUnit_SVH,
	/// \~english @brief lvw, 1% of the large viewport's width
	kLengthUnit_LVW,
	/// \~english @brief lvh, 1% of the large viewport's height
	kLengthUnit_LVH,
	/// \~english @brief dvw, 1% of the dynamic viewport's width
	kLengthUnit_DVW,
	/// \~english @brief dvh, 1% of the dynamic viewport's height
	kLengthUnit_DVH,
	/// \~english @brief this value represents invalid state of initialized
	/// field, it is our standard. For example, if you see a field in some
	/// structure that contains a such type with following value like -1 or
	/// kLengthUnit_Unknown (or other enum interpretations of -1 value) it means that this
	/// field is NOT initialized at all.
	kLengthUnit_Unknown = -1
} eAthenaCSSLengthUnitType;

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
	eAthenaCSSLengthUnitType m_unit_type;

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

	/// \~english @brief from CSS 1.0
	float m_padding_top;
	/// \~english @brief from CSS 1.0
	float m_padding_right;
	/// \~english @brief from CSS 1.0
	float m_padding_bottom;
	/// \~english @brief from CSS 1.0
	float m_padding_left;
} athena_component_css_declaration_padding;

typedef enum 
{
	/// \~english @brief this is from CSS 1.0
	kDisplay_Block,
	/// \~english @brief this is from CSS 1.0
	kDisplay_Inline,
	/// \~english @brief this is from CSS 1.0
	kDisplay_ListItem,

	/// \~english @brief by our standard we specify every 'None' or 'Unknown'
	/// state as -1 (or any negative value)
	kDisplay_None = -1
} eAthenaCSSDeclarationDisplayType;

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

typedef enum
{
	/// \~english @brief from CSS 1.0
	kTextAlignRight,
	/// \~english @brief from CSS 1.0
	kTextAlignCenter,
	/// \~english @brief from CSS 1.0
	kTextAlignJustify
} eAthenaCSSTextAlignType;

typedef struct athena_component_css_declaration_text_align
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSTextAlignType m_text_align_type;
} athena_component_css_declaration_text_align;

typedef enum
{
	/// \~english @brief from CSS 1.0
	kFontWeight_Normal,
	/// \~english @brief from CSS 1.0
	kFontWeight_Bold,
	/// \~english @brief from CSS 1.0
	kFontWeight_Bolder,
	/// \~english @brief from CSS 1.0
	kFontWeight_Lighter,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_100 = 100,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_200 = 200,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_300 = 300,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_400 = 400,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_500 = 500,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_600 = 600,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_700 = 700,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_800 = 800,
	/// \~english @brief from CSS 1.0, it is a reversed value in this enum
	kFontWeight_900 = 900
} eAthenaCSSFontWeight;

typedef struct athena_component_css_declaration_font_weight
{
	athena_entity_t m_ecs_enum_id;
	/// \~english @brief from CSS 1.0, accepts a value like (from 100 to 900) or
	/// casted value through static_cast or reinterpret_cast to int and its enum
	/// field of eAthenaCSSFontWeight
	int m_font_weight;
} athena_component_css_declaration_font_weight;

typedef enum
{
	/// \~english @brief from CSS 1.0
	kFontStyle_Normal,
	/// \~english @brief from CSS 1.0
	kFontStyle_Italic,
	/// \~english @brief from CSS 1.0
	kFontStyle_Oblique
} eAthenaCSSFontStyleType;

typedef struct athena_component_css_declaration_font_style
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSFontStyleType m_style;
} athena_component_css_declaration_font_style;

typedef enum
{
	/// @brief xx-small from CSS 1.0
	kFontSize_XXSmall,
	/// @brief x-small from CSS 1.0
	kFontSize_XSmall,
	/// @brief small from CSS 1.0
	kFontSize_Small,
	/// @brief medium from CSS 1.0
	kFontSize_Medium,
	/// @brief large from CSS 1.0
	kFontSize_Large,
	/// @brief x-large from CSS 1.0
	kFontSize_XLarge,
	/// @brief xx-large from CSS 1.0
	kFontSize_XXLarge,
	/// @brief larger from CSS 1.0
	kFontSize_Larger,
	/// @brief smaller from CSS 1.0
	kFontSize_Smaller,
	/// @brief this field represents an invalid state of field with a such type.
	kFontSize_Unknown = -1
} eAthenaCSSFontSizeType;

/// @brief this is a 'font-size' css declaration. If user doesn't define
/// m_font_size_type field like it equals to -1 or kUnknown it means that user
/// must initialize m_unit_type and m_font_size fields otherwise it is invalid
/// structure. If m_font_size_type doesn't equal to -1 it means that fields
/// m_font_size and m_unit_type are ignored. By default system initializes this
/// structure in the following manner: m_ecs_enum_id =
/// eAthenaECSComponentID::kComponent_CSS_Declaration_Font_Size;
/// m_font_size_type = eAthenaCSSFontSizeType::kMedium; m_unit_type =
/// eAthenaCSSLengthUnitType::kUnknown; m_font_size = 0;
typedef struct athena_component_css_declaration_font_size
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSFontSizeType m_font_size_type;
	eAthenaCSSLengthUnitType m_unit_type;
	float m_font_size;
} athena_component_css_declaration_font_size;

typedef enum
{
	kWhiteSpace_Normal,
	kWhiteSpace_Pre,
	kWhiteSpace_NoWrap
} eAthenaCSSWhiteSpaceType;

typedef struct athena_component_css_declaration_white_space
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSWhiteSpaceType m_white_space_type;
} athena_component_css_declaration_white_space;

typedef enum
{
	kListStyle_Disc,
	kListStyle_Circle,
	kListStyle_Square,
	kListStyle_Decimal,
	kListStyle_LowerRoman,
	kListStyle_UpperRoman,
	kListStyle_LowerAlpha,
	kListStyle_UpperAlpha,
	kListStyle_None = -1
} eAthenaCSSListStyleType;

typedef struct athena_component_css_declaration_list_style_type
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSListStyleType m_list_style_type;
} athena_component_css_declaration_list_style_type;

typedef struct athena_component_css_declaration_list_style_image
{
	athena_entity_t m_ecs_enum_id;
	// TODO: make for changable for user by preprocessor
	athena_char_t m_url[260];
} athena_component_css_declaration_list_style_image;

typedef enum
{
	kInside,
	kOutside,
} eAthenaCSSStylePositionType;

typedef struct athena_component_css_declaration_list_style_position
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSStylePositionType m_position_type;
} athena_component_css_declaration_list_style_position;

typedef struct athena_component_css_declaration_list_style
{
	athena_entity_t m_ecs_enum_id;
	athena_component_css_declaration_list_style_type* m_p_list_style_type;
	athena_component_css_declaration_list_style_position*
		m_p_list_style_position;
	athena_component_css_declaration_list_style_image* m_p_list_style_image;
} athena_component_css_declaration_list_style;

typedef enum
{
	kThin,
	kMedium,
	kThick,
	kUnknown = -1
} eAthenaCSSBorderWidthType;

/// @brief if m_unit_type = -1, it means that values in top, right, bottom, left
/// properties are eAthenaCSSBorderWidthType, otherwise it will not interpret as
/// enum's fields. For example, if m_border_width_top = 1 but the same value
/// represents kMedium field in eAthenaCSSBorderWidthType will be interpreted as
/// kMedium if m_unit_type = -1 otherwise it is just 1 in terms of selected
/// measurement see eAthenaCSSLengthUnitType. By default we initialize all
/// fields with 0px
typedef struct athena_component_css_declaration_border_width
{
	athena_entity_t m_ecs_enum_id;

	float m_border_width_top;
	float m_border_width_right;
	float m_border_width_bottom;
	float m_border_width_left;

	eAthenaCSSLengthUnitType m_unit_type;
} athena_component_css_declaration_border_width;

typedef struct athena_component_css_declaration_border_color
{
	athena_entity_t m_ecs_enum_id;
	athena_component_css_declaration_color* m_p_color;
} athena_component_css_declaration_border_color;

typedef enum
{
	kDotted,
	kDashed,
	kSolid,
	kDouble,
	kGroove,
	kRidge,
	kInset,
	kOutset,

	kNone = -1
} eAthenaCSSBorderStyleType;

/// @brief default value for m_border_style_type is kNone
typedef struct athena_component_css_declaration_border_style
{
	athena_entity_t m_ecs_enum_id;
	eAthenaCSSBorderStyleType m_border_style_type;
} athena_component_css_declaration_border_style;

typedef struct athena_component_css_declaration_border
{
	athena_entity_t m_ecs_enum_id;
	athena_component_css_declaration_border_width* m_p_border_width;
	athena_component_css_declaration_border_color* m_p_border_color;
	athena_component_css_declaration_border_style* m_p_border_style;
} athena_component_css_declaration_border;

#endif