#include "../include/athena_document_css_engine.h"
#include "../include/athena_document.h"
#include "../include/athena_context.h"
#include "../include/std/athena_log.h"
#include "../include/athena_api.h"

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
// TODO: add condition if we have further version of html like html 3 or html 5
// and if the defaults are different we use only last default so in this case we
// ignore html 2 if html 5 overrides body's default components and its values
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
						athena_string_view_xercesc tag_name(
							p_node->getNodeName());

						if (tag_name == ATHENA_TEXT_XERCES("head") ||
							tag_name == ATHENA_TEXT_XERCES("link") ||
							tag_name == ATHENA_TEXT_XERCES("meta"))
						{
							athena_component_css_declaration_display*
								p_component = static_cast<
									athena_component_css_declaration_display*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Display));

							p_component->m_display_type =
								eAthenaCSSDeclarationDisplayType::kNone;

							this->m_tags[tag_name.data()]
										[p_component->m_ecs_enum_id] =
								p_component;
						}

						if (tag_name == ATHENA_TEXT_XERCES("body"))
						{
							athena_component_css_declaration_color* p_color =
								static_cast<
									athena_component_css_declaration_color*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Color));

							this->initialize_color_by_default_keyword(
								p_color, kBlack);

							this->m_tags[tag_name.data()]
										[p_color->m_ecs_enum_id] = p_color;

							athena_component_css_declaration_background_color*
								p_background_color = static_cast<
									athena_component_css_declaration_background_color*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Background_Color));

							this->initialize_color_by_default_keyword(
								&p_background_color->m_color, kWhite);

							this->m_tags[tag_name.data()]
										[p_background_color->m_ecs_enum_id] =
								p_background_color;

							athena_component_css_declaration_font_family*
								p_font_family = static_cast<
									athena_component_css_declaration_font_family*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Font_Family));

							memcpy_s(p_font_family->m_strings[0],
								sizeof(athena_char_t) *
									ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_LENGTH,
								ATHENA_TEXT("serif"),
								sizeof(athena_char_t) * 6);

							this->m_tags[tag_name.data()]
										[p_font_family->m_ecs_enum_id] =
								p_font_family;

							athena_component_css_declaration_line_height*
								p_line_height = static_cast<
									athena_component_css_declaration_line_height*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Line_Height));

							p_line_height->m_height = 1.1f;

							this->m_tags[tag_name.data()]
										[p_line_height->m_ecs_enum_id] =
								p_line_height;

							athena_component_css_declaration_margin* p_margin =
								static_cast<
									athena_component_css_declaration_margin*>(
									this->m_p_context->create_component(
										kComponent_CSS_Declaration_Margin));

							// TODO: create watch values for 1em thing, so they
							// need to be dynamically updated and etc

							this->m_tags[tag_name.data()]
										[p_margin->m_ecs_enum_id] = p_margin;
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
}
void athena_document_css_engine_t::initialize_color_by_default_keyword(
	athena_component_css_declaration_color* p_component,
	eAthenaCSSDeclarationColorKeyword default_color_name)
{
	if (p_component)
	{
		switch (default_color_name)
		{
		case eAthenaCSSDeclarationColorKeyword::kAqua:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kBlack:
		{
			this->initialize_color_by_rgb(p_component, 0, 0, 0);
		}
		case eAthenaCSSDeclarationColorKeyword::kBlue:
		{
			this->initialize_color_by_rgb(p_component, 0, 0, 255);
		}
		case eAthenaCSSDeclarationColorKeyword::kFuchsia:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kGray:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kGreen:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kLime:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kMaroon:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kNavy:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kOlive:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kPurple:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kRed:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kSilver:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kTeal:
		{
		}
		case eAthenaCSSDeclarationColorKeyword::kWhite:
		{
			this->initialize_color_by_rgb(p_component, 255, 255, 255);
		}
		case eAthenaCSSDeclarationColorKeyword::kYellow:
		{
		}
		default:
		{
		}
		}
	}
	else
	{
		ATHENA_MESSAGE(
			"! you passed an invalid component of css declaration: 'color'. "
			"Can't initialize component color with followed keyword: {}",
			athena_translate_enum_athenacssdeclarationcolorkeyword(
				default_color_name));
	}
}

void athena_document_css_engine_t::initialize_color_by_rgb(
	athena_component_css_declaration_color* p_component, int red, int green,
	int blue)
{
	if (p_component)
	{
		p_component->m_red = static_cast<float>(red / 255.0f);
		p_component->m_green = static_cast<float>(green / 255.0f);
		p_component->m_blue = static_cast<float>(blue / 255.0f);
	}
	else
	{
		ATHENA_MESSAGE(
			"! you passed an invalid component of css declaration: 'color'. "
			"Can't initialize component color with followed RGB scheme: "
			"red[{}] green[{}] blue[{}]",
			red, green, blue);
	}
}
#endif