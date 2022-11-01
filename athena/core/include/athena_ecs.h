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

	kParserTagLinkFor_CSS,
	kParserTagLinkFor_Image_PNG,
	kParserTagLinkFor_Video_AV1,
	kParserTagLinkFor_Model_GLTF_JSON,
	kParserTagLinkFor_Model_GLTF_Binary,

	kLoaderFor_CSS,
	kLoaderFor_Image_PNG,
	kLoaderFor_Video_AV1,
	kLoaderFor_Model_GLTF_JSON,
	kLoaderFor_Model_GLTF_Binary
} eAthenaECSComponentID;

#endif
