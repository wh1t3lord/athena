#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"
#include "../include/std/athena_log.h"
#include "../include/std/athena_filesystem_path.h"
#include "../include/std/athena_fstream.h"

#include <assert.h>

#ifdef ATHENA_USE_HTML_PARSER
	#include <xercesc/parsers/XercesDOMParser.hpp>
	#include <xercesc/framework/MemBufInputSource.hpp>
	#include <xercesc/sax/HandlerBase.hpp>
	#include <xercesc/dom/DOMNodeList.hpp>
	#include <xercesc/dom/DOMNamedNodeMap.hpp>
#endif

athena_context_t::athena_context_t(void) : m_p_manager_freetype{}
{
	this->clear_href_string_for_parsing();
	this->initialize_html_2_tag_storage();
}

athena_context_t::~athena_context_t(void)
{
	for (const auto& [string_hash_code, p_session] : this->m_sessions)
	{
		delete p_session;
	}
}

void athena_context_t::set_manager_freetype(
	athena_freetype_t* p_manager) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_p_manager_freetype = p_manager;
}

athena_freetype_t* athena_context_t::get_manager_freetype(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_p_manager_freetype;
}

athena_session_t* athena_context_t::create_session(
	const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_session_t* p_result{};

	if (this->m_sessions.find(session_name) == this->m_sessions.end())
	{
		p_result = new athena_session_t(this, session_name);
		this->m_sessions[session_name] = p_result;
	}
	else
	{
		p_result = this->m_sessions.at(session_name);
		assert(p_result && "you can't store an invalid session here");
	}

	return p_result;
}

athena_session_t* athena_context_t::get_session(
	const athena_string sessionname) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	athena_session_t* p_result{};

	std::string_view session_name = sessionname;

	if (session_name.empty())
		return p_result;

	if (this->m_sessions.find(sessionname) == this->m_sessions.end())
		return p_result;

	p_result = this->m_sessions.at(sessionname);

	assert(p_result &&
		"you got an nullptr from m_sessions, can't be, some data is "
		"corrupted!");

	return p_result;
}

void athena_context_t::register_default_ecs(void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->register_default_components();
	this->register_default_loaders();
	this->register_default_parsers();
	this->register_default_systems();
}

void* athena_context_t::create_component(
	eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	void* p_result{};

	if (this->m_callbacks_for_adding_components.find(id) ==
		this->m_callbacks_for_adding_components.end())
		return p_result;

	p_result = this->m_callbacks_for_adding_components.at(id)();

	athena_entity_t validation = kInvalidEntityID;

	memcpy_s(&validation, sizeof(athena_entity_t), p_result,
		sizeof(athena_entity_t));

	assert(validation == id &&
		"the created component doesn't represent your passed component id. IDs "
		"are not equal!");

	return p_result;
}

void athena_context_t::delete_component(
	eAthenaECSComponentID id, void* p_component) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	assert(p_component && "you can't pass an invalid pointer of component");

	athena_entity_t validation = kInvalidEntityID;

	memcpy_s(&validation, sizeof(athena_entity_t), p_component,
		sizeof(athena_entity_t));

	assert(validation == id &&
		"you must have a valid type that represents your component. Your "
		"passed id doesn't equal to component's id");

	assert(this->m_callbacks_for_deleting_components.find(id) !=
			this->m_callbacks_for_deleting_components.end() &&
		"you must register callback for deleting your component");

	this->m_callbacks_for_deleting_components.at(id)(p_component);
}

std::function<void(const void*, void*, void*)>
athena_context_t::get_callback_of_parsers(
	athena_entity_t id) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->m_callbacks_for_parsers.find(id) ==
		this->m_callbacks_for_parsers.end())
		return nullptr;

	return this->m_callbacks_for_parsers.at(id);
}

std::function<void(const void*, void*)>
athena_context_t::get_callback_of_loaders(
	athena_entity_t id) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->m_callbacks_for_loaders.find(id) ==
		this->m_callbacks_for_loaders.end())
		return nullptr;

	return this->m_callbacks_for_loaders.at(id);
}

void athena_context_t::register_default_components(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_shared_component_css_standard_1_0.m_ecs_enum_id =
		eAthenaECSComponentID::kComponent_CSS_Standard_1_0;

	void* pointer_to_component_css_standard_1_0 =
		&this->m_shared_component_css_standard_1_0;

	auto p_callback_add_component_css_standard_1_0 =
		[pointer_to_component_css_standard_1_0](void) -> void*
	{ return pointer_to_component_css_standard_1_0; };

	// nothing here but we must provide a deleter function (callback) by our
	// standard
	auto p_callback_delete_component_css_standard_1_0 = [](void*) -> void {};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_1_0] =
		p_callback_add_component_css_standard_1_0;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_1_0] =
		p_callback_delete_component_css_standard_1_0;

	this->m_shared_component_css_standard_2_1.m_ecs_enum_id =
		eAthenaECSComponentID::kComponent_CSS_Standard_2_1;

	void* pointer_to_component_css_standard_2_1 =
		&this->m_shared_component_css_standard_2_1;

	auto p_callback_add_component_css_standard_2_1 =
		[pointer_to_component_css_standard_2_1](void) -> void*
	{ return pointer_to_component_css_standard_2_1; };

	auto p_callback_delete_component_css_standard_2_1 = [](void*) -> void {};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_2_1] =
		p_callback_add_component_css_standard_2_1;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_2_1] =
		p_callback_delete_component_css_standard_2_1;

	this->m_shared_component_css_standard_3_0.m_ecs_enum_id =
		eAthenaECSComponentID::kComponent_CSS_Standard_3_0;

	void* pointer_to_component_css_standard_3_0 =
		&this->m_shared_component_css_standard_3_0;

	auto p_callback_add_component_css_standard_3_0 =
		[pointer_to_component_css_standard_3_0](void) -> void*
	{ return pointer_to_component_css_standard_3_0; };

	auto p_callback_delete_component_css_standard_3_0 = [](void*) -> void {};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_3_0] =
		p_callback_add_component_css_standard_3_0;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Standard_3_0] =
		p_callback_delete_component_css_standard_3_0;

	this->m_shared_component_html_standard_2_0_validation.m_ecs_enum_id =
		kComponent_Validation_HTML_2_0;

	void* pointer_to_component_html_2_0_validation =
		&this->m_shared_component_html_standard_2_0_validation;

	auto p_callback_add_component_html_2_0_validation =
		[pointer_to_component_html_2_0_validation](void) -> void*
	{ return pointer_to_component_html_2_0_validation; };

	auto p_callback_delete_component_html_2_0_validation = [](void*) -> void {};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_Validation_HTML_2_0] =
		p_callback_add_component_html_2_0_validation;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_Validation_HTML_2_0] =
		p_callback_delete_component_html_2_0_validation;

	auto p_callback_add_component_css_declaration_display = [](void) -> void*
	{
		athena_component_css_declaration_display* p_result =
			new athena_component_css_declaration_display();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Display;
		p_result->m_display_type = eAthenaCSSDeclarationDisplayType::kDisplay_Block;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_display =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Display] =
		p_callback_add_component_css_declaration_display;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Display] =
		p_callback_delete_component_css_declaration_display;

	auto p_callback_add_component_css_declaration_color = [](void) -> void*
	{
		athena_component_css_declaration_color* p_result =
			new athena_component_css_declaration_color();

		// aka Half-life error-texture :)
		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Color;
		p_result->m_red = 1.0f;
		p_result->m_green = 0.0f;
		p_result->m_blue = 1.0f;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_color =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Color] =
		p_callback_add_component_css_declaration_color;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Color] =
		p_callback_delete_component_css_declaration_color;

	auto p_callback_add_component_css_declaration_background_color =
		[](void) -> void*
	{
		athena_component_css_declaration_background_color* p_result =
			new athena_component_css_declaration_background_color();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Background_Color;
		p_result->m_color.m_ecs_enum_id = kComponent_CSS_Declaration_Color;
		p_result->m_color.m_red = 1.0f;
		p_result->m_color.m_green = 0.0f;
		p_result->m_color.m_blue = 1.0f;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_background_color =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Background_Color] =
		p_callback_add_component_css_declaration_background_color;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Background_Color] =
		p_callback_delete_component_css_declaration_background_color;

	auto p_callback_add_component_css_declaration_font_family =
		[](void) -> void*
	{
		athena_component_css_declaration_font_family* p_result =
			new athena_component_css_declaration_font_family();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Font_Family;

		for (size_t i = 0;
			 i < ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_AMOUNT; ++i)
		{
			memset(p_result->m_strings[i], 0,
				sizeof(athena_char_t) *
					ATHENA_USE_CSS_DECLARATION_FONT_FAMILY_STRING_LENGTH);
		}

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_font_family =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Font_Family] =
		p_callback_add_component_css_declaration_font_family;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Font_Family] =
		p_callback_delete_component_css_declaration_font_family;

	auto p_callback_add_component_css_declaration_line_height =
		[](void) -> void*
	{
		athena_component_css_declaration_line_height* p_result =
			new athena_component_css_declaration_line_height();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Line_Height;
		p_result->m_height = 1.0f;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_line_height =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Line_Height] =
		p_callback_add_component_css_declaration_line_height;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Line_Height] =
		p_callback_delete_component_css_declaration_line_height;

	auto p_callback_add_component_css_declaration_margin = [](void) -> void*
	{
		athena_component_css_declaration_margin* p_result =
			new athena_component_css_declaration_margin();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Margin;
		p_result->m_unit_type = kLengthUnit_Pixels;
		p_result->m_margin_left = 0.0f;
		p_result->m_margin_right = 0.0f;
		p_result->m_margin_top = 0.0f;
		p_result->m_margin_bottom = 0.0f;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_margin =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Margin] =
		p_callback_add_component_css_declaration_margin;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Margin] =
		p_callback_delete_component_css_declaration_margin;

	auto p_callback_add_component_css_declaration_text_align = [](void) -> void*
	{
		athena_component_css_declaration_text_align* p_result =
			new athena_component_css_declaration_text_align();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Text_Align;
		p_result->m_text_align_type = kTextAlignCenter;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_text_align =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Text_Align] =
		p_callback_add_component_css_declaration_text_align;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Text_Align] =
		p_callback_delete_component_css_declaration_text_align;

	auto p_callback_add_component_css_declaration_font_weight =
		[](void) -> void*
	{
		athena_component_css_declaration_font_weight* p_result =
			new athena_component_css_declaration_font_weight();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Font_Weight;
		p_result->m_font_weight = 100;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_font_weight =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Font_Weight] =
		p_callback_add_component_css_declaration_font_weight;
	this->m_callbacks_for_deleting_components
		[eAthenaECSComponentID::kComponent_CSS_Declaration_Font_Weight] =
		p_callback_delete_component_css_declaration_font_weight;

	auto p_callback_add_component_css_declaration_font_style = [](void) -> void*
	{
		athena_component_css_declaration_font_style* p_result =
			new athena_component_css_declaration_font_style();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Font_Style;
		p_result->m_style = eAthenaCSSFontStyleType::kFontStyle_Normal;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_font_style =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_Font_Style] =
		p_callback_add_component_css_declaration_font_style;

	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_Font_Style] =
		p_callback_delete_component_css_declaration_font_style;

	auto p_callback_add_component_css_declaration_font_size = [](void) -> void*
	{
		athena_component_css_declaration_font_size* p_result =
			new athena_component_css_declaration_font_size();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Font_Size;
		p_result->m_font_size_type = eAthenaCSSFontSizeType::kFontSize_Medium;
		p_result->m_unit_type = eAthenaCSSLengthUnitType::kLengthUnit_Unknown;
		p_result->m_font_size = 0.0f;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_font_size =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_Font_Size] =
		p_callback_add_component_css_declaration_font_size;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_Font_Size] =
		p_callback_delete_component_css_declaration_font_size;

	auto p_callback_add_component_css_declaration_white_space =
		[](void) -> void*
	{
		athena_component_css_declaration_white_space* p_result =
			new athena_component_css_declaration_white_space();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_White_Space;
		p_result->m_white_space_type = eAthenaCSSWhiteSpaceType::kWhiteSpace_Normal;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_white_space =
		[](void* p_component) -> void
	{
		if (p_component)
		{
			delete p_component;
		}
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_White_Space] =
		p_callback_add_component_css_declaration_white_space;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_White_Space] =
		p_callback_delete_component_css_declaration_white_space;

	auto p_callback_add_component_css_declaration_list_style_type =
		[](void) -> void*
	{
		athena_component_css_declaration_list_style_type* p_result =
			new athena_component_css_declaration_list_style_type();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_List_Style_Type;
		p_result->m_list_style_type = eAthenaCSSListStyleType::kListStyle_None;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_list_style_type =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_List_Style_Type] =
		p_callback_add_component_css_declaration_list_style_type;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_List_Style_Type] =
		p_callback_delete_component_css_declaration_list_style_type;

	auto p_callback_add_component_css_declaration_list_style_position =
		[](void) -> void*
	{
		athena_component_css_declaration_list_style_position* p_result =
			new athena_component_css_declaration_list_style_position();

		p_result->m_ecs_enum_id =
			kComponent_CSS_Declaration_List_Style_Position;
		p_result->m_position_type = eAthenaCSSStylePositionType::kInside;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_list_style_position =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_List_Style_Position] =
		p_callback_add_component_css_declaration_list_style_position;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_List_Style_Position] =
		p_callback_delete_component_css_declaration_list_style_position;

	auto p_callback_add_component_css_declaration_list_style_image =
		[](void) -> void*
	{
		athena_component_css_declaration_list_style_image* p_result =
			new athena_component_css_declaration_list_style_image();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_List_Style_Image;
		memset(p_result->m_url, 0, sizeof(p_result->m_url));

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_list_style_image =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_List_Style_Image] =
		p_callback_add_component_css_declaration_list_style_image;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_List_Style_Image] =
		p_callback_delete_component_css_declaration_list_style_image;

	auto p_callback_add_component_css_declaration_list_style =
		[p_callback_add_component_css_declaration_list_style_type,
			p_callback_add_component_css_declaration_list_style_position,
			p_callback_add_component_css_declaration_list_style_image](
			void) -> void*
	{
		athena_component_css_declaration_list_style* p_result =
			new athena_component_css_declaration_list_style();

		p_result->m_p_list_style_type =
			static_cast<athena_component_css_declaration_list_style_type*>(
				p_callback_add_component_css_declaration_list_style_type());

		p_result->m_p_list_style_position =
			static_cast<athena_component_css_declaration_list_style_position*>(
				p_callback_add_component_css_declaration_list_style_position());

		p_result->m_p_list_style_image =
			static_cast<athena_component_css_declaration_list_style_image*>(
				p_callback_add_component_css_declaration_list_style_image());

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_list_style =
		[p_callback_delete_component_css_declaration_list_style_type,
			p_callback_delete_component_css_declaration_list_style_position,
			p_callback_delete_component_css_declaration_list_style_image](
			void* p_component) -> void
	{
		if (p_component)
		{
			athena_component_css_declaration_list_style* p_casted =
				static_cast<athena_component_css_declaration_list_style*>(
					p_component);
			p_callback_delete_component_css_declaration_list_style_type(
				p_casted->m_p_list_style_type);
			p_callback_delete_component_css_declaration_list_style_image(
				p_casted->m_p_list_style_image);
			p_callback_delete_component_css_declaration_list_style_position(
				p_casted->m_p_list_style_position);
		}

		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_List_Style] =
		p_callback_add_component_css_declaration_list_style;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_List_Style] =
		p_callback_delete_component_css_declaration_list_style;

	auto p_callback_add_component_css_declaration_border_style =
		[](void) -> void*
	{
		athena_component_css_declaration_border_style* p_result =
			new athena_component_css_declaration_border_style();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Border_Style;
		p_result->m_border_style_type = eAthenaCSSBorderStyleType::kNone;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_border_style =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_Border_Style] =
		p_callback_add_component_css_declaration_border_style;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_Border_Style] =
		p_callback_delete_component_css_declaration_border_style;

	auto p_callback_add_component_css_declaration_border_width =
		[](void) -> void*
	{
		athena_component_css_declaration_border_width* p_result =
			new athena_component_css_declaration_border_width();

		p_result->m_ecs_enum_id = kComponent_CSS_Declaration_Border_Width;
		p_result->m_border_width_bottom = 0.0f;
		p_result->m_border_width_left = 0.0f;
		p_result->m_border_width_right = 0.0f;
		p_result->m_border_width_top = 0.0f;
		p_result->m_unit_type = eAthenaCSSLengthUnitType::kLengthUnit_Pixels;

		return p_result;
	};

	auto p_callback_delete_component_css_declaration_border_width =
		[](void* p_component) -> void
	{
		if (p_component)
			delete p_component;
	};

	this->m_callbacks_for_adding_components
		[kComponent_CSS_Declaration_Border_Width] =
		p_callback_add_component_css_declaration_border_width;
	this->m_callbacks_for_deleting_components
		[kComponent_CSS_Declaration_Border_Width] =
		p_callback_delete_component_css_declaration_border_width;
}

void athena_context_t::register_default_systems(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
}

void athena_context_t::register_default_parsers(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	auto p_callback_parser_tag_link_for_css =
		[this](const void* p_full_path_of_document, void* p_xerces_document,
			void* p_return_data) -> void
	{
		xercesc::DOMDocument* p_document =
			static_cast<xercesc::DOMDocument*>(p_xerces_document);

		auto* p_elements =
			p_document->getElementsByTagName(ATHENA_TEXT_XERCES("link"));

		athena_char_t* p_string_for_writing =
			static_cast<athena_char_t*>(p_return_data);

		const athena_char_t* p_full_path_of_file =
			static_cast<const athena_char_t*>(p_full_path_of_document);

		// TODO: support loading for multi documents but for current moment we
		// support only one loading css file
		if (p_elements)
		{
			size_t size = p_elements->getLength();

			for (size_t i = 0; i < size; ++i)
			{
				auto* p_node = p_elements->item(i);

				if (p_node)
				{
					auto* p_attributes = p_node->getAttributes();

					if (p_attributes)
					{
						if (p_attributes->getLength())
						{
							auto* p_type = p_attributes->getNamedItem(
								ATHENA_TEXT_XERCES("type"));
							auto* p_href = p_attributes->getNamedItem(
								ATHENA_TEXT_XERCES("href"));

							athena_string_std format;
							if (p_type)
							{
								format = xercesc::XMLString::transcode(
									p_type->getNodeValue());

								if (format.empty() == false)
								{
									if (format.find('/') ==
										athena_string_std::npos)
									{
										ATHENA_MESSAGE(
											"! there's no MIME type without / "
											"if you know just create a pull "
											"request/issue on repository: "
											"https://github.com/russische-klub/"
											"athena/pulls, "
											"https://github.com/russische-klub/"
											"athena/issues");
									}
									else
									{
										format =
											format.substr(format.find('/') + 1);

										ATHENA_MESSAGE(
											"obtained format for loading: {}",
											format.c_str());
									}
								}
							}

							if (p_href)
							{
								athena_path href_path(p_href->getNodeValue());

								if (href_path.empty())
								{
									ATHENA_MESSAGE(
										"! you passed an empty string, library "
										"can't obtain file path to your file. "
										"Specify some string in your href "
										"attribute in tag link.");
								}
								else
								{
									if (href_path.has_extension() == false)
									{
										if (format.empty())
										{
											ATHENA_MESSAGE(
												"! We can't understand what "
												"the file is because you "
												"forgot to add type attribute "
												"to link tag. It means that "
												"your href contains some name "
												"without extension, so we "
												"can't build the path to your "
												"file!");
											continue;
										}

										href_path.replace_extension(format);
									}

									if (href_path.is_absolute())
									{
										if (std::filesystem::exists(
												href_path) == false)
										{
											ATHENA_MESSAGE(
												"! Your absolute path that was "
												"written in href attribute of "
												"link tag is not valid! [{}]",
												reinterpret_cast<const char*>(
													href_path.u8string()
														.c_str()));
											continue;
										}

										const auto& casted =
											href_path.u8string();
										memcpy_s(p_string_for_writing,
											ATHENA_USE_HREF_STRING_LENGTH_FOR_PARSING,
											reinterpret_cast<const char*>(
												casted.c_str()),
											casted.size());
										break;
									}
									else
									{
										athena_path path_to_construct =
											p_full_path_of_file;

										path_to_construct =
											path_to_construct.parent_path();

										path_to_construct /= href_path;

										if (std::filesystem::exists(
												path_to_construct) == false)
										{
											ATHENA_MESSAGE(
												"! something is wrong, the "
												"constructed path is not "
												"exist! [{}]",
												reinterpret_cast<const char*>(
													path_to_construct.u8string()
														.c_str()));
											continue;
										}

										const auto& casted =
											path_to_construct.u8string();

										memcpy_s(p_string_for_writing,
											ATHENA_USE_HREF_STRING_LENGTH_FOR_PARSING,
											reinterpret_cast<const char*>(
												casted.c_str()),
											casted.size());
										break;
									}
								}
							}
							else
							{
								ATHENA_MESSAGE(
									"! you didn't specify href for loading "
									"document, ingoring");
							}
						}
						else
						{
							ATHENA_MESSAGE(
								"! link is ignored for loading css, because "
								"the "
								"attribute count is lower than 1. You must "
								"specify href with extension or href without "
								"extension and type that specifies the "
								"extension");
						}
					}
				}
			}
		}
		else
		{
			// TODO: create a method for initialize without css
		}
	};

	this->m_callbacks_for_parsers[kParserTagLinkFor_CSS] =
		p_callback_parser_tag_link_for_css;
}

void athena_context_t::register_default_loaders(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	auto p_callback_loader_css = [](const void* p_path_to_file_name,
									 void* p_data_for_writing) -> void
	{
		const athena_char_t* path_to_file_name =
			static_cast<const athena_char_t*>(p_path_to_file_name);

		athena_string_std* p_string_for_writing =
			static_cast<athena_string_std*>(p_data_for_writing);
		athena_fstream file(path_to_file_name);

		if (file.good())
		{
			athena_string_std temp(
				(std::istreambuf_iterator<athena_char_t>(file)),
				std::istreambuf_iterator<athena_char_t>());

			*p_string_for_writing = temp;
		}
		else
		{
			ATHENA_MESSAGE("! something is wrong can't open file: [{}]",
				path_to_file_name);
		}
	};

	this->m_callbacks_for_loaders[kLoaderFor_CSS] = p_callback_loader_css;
}

athena_char_t* athena_context_t::get_href_string_for_writing(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_href_string_for_parsing;
}

const athena_char_t* athena_context_t::get_href_string_for_reading(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_href_string_for_parsing;
}

void athena_context_t::clear_href_string_for_parsing(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	memset(this->m_href_string_for_parsing, 0,
		ATHENA_USE_HREF_STRING_LENGTH_FOR_PARSING);
}

void athena_context_t::initialize_html_2_tag_storage(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("a"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("address"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("b"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("base"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("blockquote"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("body"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("br"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("cite"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("dd"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("dir"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("dl"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("em"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("form"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h1"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h2"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h3"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h4"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h5"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("h6"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("head"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("hr"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("html"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("i"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("img"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("input"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("isindex"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("kbd"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("li"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("link"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("listing"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("menu"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("meta"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("nextid"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("ol"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("option"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("p"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("plaintext"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("pre"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("samp"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("select"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("strong"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("textarea"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("title"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("tt"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("ul"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("var"));
	this->m_html_2_tags.insert(ATHENA_TEXT_XERCES("xmp"));
}

bool athena_context_t::is_tag_exist_for_html_2(
	const char16_t* p_tag_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool result{};

	if (!p_tag_name)
		return result;

	if (this->m_html_2_tags.find(p_tag_name) == this->m_html_2_tags.end())
		return result;

	result = true;

	return result;
}