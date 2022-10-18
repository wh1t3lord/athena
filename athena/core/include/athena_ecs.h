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

enum eAthenaECSComponentIDForDocument
{
	kComponent_CSS_Standard_1_0,
	kComponent_CSS_Standard_2_1,
	kComponent_CSS_Standard_3_0
};

enum eAthenaECSComponentIDForDocumentElement
{
};

#endif
