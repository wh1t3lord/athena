#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"

#include <assert.h>

athena_context_t::athena_context_t(void) : m_p_manager_freetype{} {}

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
		p_result = new athena_session_t(session_name);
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
}

void athena_context_t::register_default_systems(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
}

void athena_context_t::register_default_parsers(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{

}

void athena_context_t::register_default_loaders(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
}