#include "../include/athena_document_css_engine.h"
#include "../include/athena_document.h"
#include "../include/athena_context.h"
#include "../include/std/athena_log.h"

#ifdef ATHENA_USE_HTML_PARSER

	#include <xercesc/dom/DOMNodeList.hpp>
	#include <xercesc/dom/DOMNamedNodeMap.hpp>

#endif

athena_document_css_engine_t::athena_document_css_engine_t(
	athena_context_t* p_context, athena_document_t* p_document) :
	m_p_document{p_document},
	m_p_context{p_context}
{
}

athena_document_css_engine_t::~athena_document_css_engine_t(void) {}

void athena_document_css_engine_t::calculate(void)
{
	this->apply_default();
}

void athena_document_css_engine_t::apply_default(void)
{
	if (this->m_p_document)
	{
		void* p_valid = this->m_p_document->get_xerces_document();

		if (p_valid)
		{
			xercesc::DOMDocument* p_document =
				static_cast<xercesc::DOMDocument*>(p_valid);

			auto* p_nodes =
				p_document->getElementsByTagName(ATHENA_TEXT_XERCES("*"));

			for (size_t i = 0; i < p_nodes->getLength(); ++i)
			{
				auto* p_node = p_nodes->item(i);

				if (p_node)
				{
					ATHENA_MESSAGE("node name is: {}",
						convert_wide_to_utf8(p_node->getNodeName()));

#ifdef ATHENA_USE_HTML_PARSER
					this->apply_default_html_2(p_node);
					this->apply_default_html_3(p_node);
					this->apply_default_html_4(p_node);
					this->apply_default_html_5(p_node);
#endif
				}
			}
		}
		else
		{
			ATHENA_MESSAGE(
				"! something is wrong. athena_document_t::get_xerces_document "
				"method returned nullptr! It can't be legal, because it means "
				"you forgot to load your HTLM document and thus initialize "
				"your athena_document_t instance...");
		}
	}
}

void athena_document_css_engine_t::apply_loaded_document(void) {}

void athena_document_css_engine_t::apply_inline_styles(void) {}

#ifdef ATHENA_USE_HTML_PARSER
void athena_document_css_engine_t::apply_default_html_2(
	xercesc::DOMNode* p_node)
{
	if (this->m_p_document)
	{
		void* p_is_present_html_2 =
			this->m_p_document->get_component(kComponent_Validation_HTML_2_0);

		if (p_is_present_html_2)
		{
			if (this->m_p_context)
			{
				if (this->m_p_context->is_tag_exist_for_html_2(
						p_node->getNodeName()))
				{
					if (this->m_tags.find(p_node->getNodeName()) ==
						this->m_tags.end())
					{
						athena_string_view_xercesc compare(
							p_node->getNodeName());

						if (compare == ATHENA_TEXT_XERCES("head") ||
							compare == ATHENA_TEXT_XERCES("link") ||
							compare == ATHENA_TEXT_XERCES("meta"))
						{
							athena_component_css_declaration_display*
								p_component = static_cast<
									athena_component_css_declaration_display*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Display));

							p_component->m_display_type =
								eAthenaCSSDeclarationDisplayType::kNone;

							this->m_tags[p_node->getNodeName()] = p_component;
						}

						if (compare == ATHENA_TEXT_XERCES("body"))
						{

						}


					}
				}
			}
		}
	}
}

void athena_document_css_engine_t::apply_default_html_3(
	xercesc::DOMNode* p_node)
{
}

void athena_document_css_engine_t::apply_default_html_4(
	xercesc::DOMNode* p_node)
{
}

void athena_document_css_engine_t::apply_default_html_5(
	xercesc::DOMNode* p_node)
{
}
float athena_document_css_engine_t::convert_from_mm_to_px(float milimeters)
{
	return 0.0f;
}
float athena_document_css_engine_t::convert_from_cm_to_px(float centimeters)
{
	return 0.0f;
}
float athena_document_css_engine_t::convert_from_pt_to_px(float pt)
{
	return 0.0f;
}
float athena_document_css_engine_t::ocnvert_from_pc_to_px(float px)
{
	return 0.0f;
}
#endif