#ifndef _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_
#define _ATHENA_ECS_COMPONENTS_CSS_INCLUDE_GUARD_

#include "athena_ecs.h"

/// \~english @brief This component enables CSS 1.0 standard for HTML document.
/// (for detailed description how CSS components work you need to see section )
/// \~russian @brief
typedef struct athena_component_css_standard_1_0
{
	athena_entity_t m_ecs_enum_id;
} athena_component_css_standard_1_0;

/// \~english @brief This component enables CSS 2.0/2.1 (but it is 2.1) standard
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

#endif