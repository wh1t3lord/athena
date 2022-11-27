#ifndef _ATHENA_DOCUMENT_CSS_ENGINE_INCLUDE_GUARD_
#define _ATHENA_DOCUMENT_CSS_ENGINE_INCLUDE_GUARD_

#include "std/athena_unordered_map.h"
#include "athena_ecs.h"
#include "athena_ecs_components_css.h"
#include "athena_preprocessor.h"

class athena_document_t;
class athena_context_t;

#ifdef ATHENA_USE_HTML_PARSER
	#include <xercesc/dom/DOMNode.hpp>
#endif

class athena_document_css_engine_t
{
public:
	athena_document_css_engine_t(
		athena_context_t* p_context, athena_document_t* p_document);
	~athena_document_css_engine_t(void);

	void calculate(void);

private:
	void apply_default(void);
	void apply_loaded_document(void);
	void apply_inline_styles(void);

#ifdef ATHENA_USE_HTML_PARSER
	void apply_default_style_from_html_2(xercesc::DOMNode* p_node);
	void apply_default_style_from_html_3(xercesc::DOMNode* p_node);
	void apply_default_style_from_html_4(xercesc::DOMNode* p_node);
	void apply_default_style_from_html_5(xercesc::DOMNode* p_node);
#endif

	void initialize_color_by_default_keyword(
		athena_component_css_declaration_color* p_component,
		eAthenaCSSDeclarationColorKeyword default_color_name);
	void initialize_color_by_rgb(
		athena_component_css_declaration_color* p_component, int red, int green,
		int blue);

	float convert_from_mm_to_px(float milimeters);
	float convert_from_cm_to_px(float centimeters);
	float convert_from_pt_to_px(float pt);
	float convert_from_pc_to_px(float px);

	void register_component_for_tags(const char16_t* p_tag_name,
		athena_component_css_declaration_list_style* p_component);

private:
	athena_document_t* m_p_document;
	athena_context_t* m_p_context;
	athena_unordered_map<athena_string_xercesc,
		athena_unordered_map<athena_entity_t, void*>>
		m_tags;
	athena_unordered_map<athena_string_xercesc,
		athena_unordered_map<athena_entity_t, void*>>
		m_class_tags;
	athena_unordered_map<athena_string_xercesc,
		athena_unordered_map<athena_entity_t, void*>>
		m_id_tags;
	athena_unordered_map<athena_string_xercesc, float*> m_tags_ems;
};

#endif