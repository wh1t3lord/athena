#ifndef _ATHENA_ECS_INCLUDE_GUARD_
#define _ATHENA_ECS_INCLUDE_GUARD_

/// \~english @brief Each document has an ECS's ID. It means that each document
/// when it will be created will have own ID. You can access any component by
/// that ID for your systems (e.g. callbacks, see ECS page in documentation)
/// what could be bind to this library.
/// \~russian @brief Данный индентификатор используется для получения
/// компонентов, которые будут добавляться к документу. Каждый документ имеет
/// свой уникальный индентификатор который можно получить при помощи метода
/// athena_document_t::get_id. Для полного понимания как построена система ECS в
/// данной библиотеке следует обратиться к соответствующему разделу в
/// документации.
typedef long long athena_entity_t;

typedef void* (*athena_callback_add_component)(void);
typedef void (*athena_callback_delete_component)(void*);
typedef void (*athena_callback_user_initialize_ecs)(void);

/// \~english @brief library guarantees that first value is
/// xercesc::DOMDocument*
typedef void (*athena_callback_user_parser_tag)(const void*, void*, void*);

// TODO: think well about this callback signature for user
typedef void (*athena_callback_user_loaders)(void*);

const athena_entity_t kInvalidEntityID = -1;

typedef enum
{
	/// \~english @brief see https://www.w3.org/TR/CSS1
	/// https://docstore.mik.ua/orelly/web2/css/appb_01.htm
	/// \~russian @brief смотреть https://www.w3.org/TR/CSS1
	/// https://docstore.mik.ua/orelly/web2/css/appb_01.htm
	kComponent_CSS_Standard_1_0,

	kComponent_CSS_Standard_2_1,

	kComponent_CSS_Standard_3_0,

	/// \~english @brief see
	/// https://www.w3.org/MarkUp/html-spec/html-spec_toc.html
	/// \~russian @brief смотреть
	/// https://www.w3.org/MarkUp/html-spec/html-spec_toc.html
	kComponent_Validation_HTML_2_0,

	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Margin,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Padding,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Display,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Color,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Background_Color,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Font_Family,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Line_Height,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Text_Align,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Font_Weight,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Font_Style,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Font_Size,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_White_Space,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_List_Style_Type,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_List_Style_Position,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_List_Style_Image,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_List_Style,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Border,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Border_Width,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Border_Style,
	/// @brief from CSS 1.0
	kComponent_CSS_Declaration_Border_Color,

	kParserTagLinkFor_CSS,
	kParserTagLinkFor_Image,
	kParserTagLinkFor_Video,
	kParserTagLinkFor_Model,

	kLoaderFor_CSS,

	// TODO: add cmake thing for disabling/enabling image formats
	kLoaderFor_Image_APNG,
	kLoaderFor_Image_PNG,
	kLoaderFor_Image_GIF,
	kLoaderFor_Image_JPEG,
	kLoaderFor_Image_SVG,
	kLoaderFor_Image_WEBP,
	kLoaderFor_Image_ICO,
	kLoaderFor_Image_TIFF,
	kLoaderFor_Image_BMP,
	kLoaderFor_Image_XBM,

	/// @brief synonym for AVIF
	kLoaderFor_Video_AV1,
	kLoaderFor_Video_AVIF,

	kLoaderFor_Model_GLTF_JSON,
	kLoaderFor_Model_GLTF_Binary
} eAthenaECSComponentID;

#endif
