#include "../include/athena_document_css_engine.h"
#include "../include/athena_document.h"
#include "../include/std/athena_log.h"

#ifdef ATHENA_USE_HTML_PARSER

	#include <xercesc/dom/DOMNodeList.hpp>
	#include <xercesc/dom/DOMNamedNodeMap.hpp>

#endif

athena_document_css_engine_t::athena_document_css_engine_t(
	athena_document_t* p_document) :
	m_p_document{p_document}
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

					if (p_node->getNodeType() ==
						xercesc::DOMNode::NodeType::TEXT_NODE)
					{
						ATHENA_MESSAGE("text node is: {}",
							convert_wide_to_utf8(p_node->getNodeValue()));
					}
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
