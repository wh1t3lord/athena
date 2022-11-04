#ifndef _ATHENA_DOCUMENT_CSS_ENGINE_INCLUDE_GUARD_
#define _ATHENA_DOCUMENT_CSS_ENGINE_INCLUDE_GUARD_

#include "std/athena_unordered_map.h"
#include "athena_ecs.h"
#include "athena_ecs_components_css.h"

class athena_document_t;

class athena_document_css_engine_t
{
public:
	athena_document_css_engine_t(athena_document_t* p_document);
	~athena_document_css_engine_t(void);

	void calculate(void);

private:
	void apply_default(void);
	void apply_loaded_document(void);
	void apply_inline_styles(void);

private:
	athena_document_t* m_p_document;
	athena_unordered_map<athena_entity_t, void*> m_tags;
	athena_unordered_map<athena_entity_t, void*> m_class_tags;
	athena_unordered_map<athena_entity_t, void*> m_id_tags;
};

#endif