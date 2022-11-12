#ifndef _ATHENA_LIBRARY_INCLUDE_GUARD_
#define _ATHENA_LIBRARY_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_unordered_map.h"
#include "std/athena_unordered_set.h"
#include "athena_ecs_components_css.h"
#include "athena_preprocessor.h"
#include "athena_ecs.h"

#include <functional>

class athena_freetype_t;
class athena_session_t;

template <typename component_type, size_t size>
class athena_component_allocator_t
{
public:
	athena_component_allocator_t()
	{
		for (size_t i = 0; i < size; ++i)
			this->m_free_indecies.insert(i);
	}

	~athena_component_allocator_t() {}

	void* allocate(void) ATHENA_CPP_KEYWORD_NOEXCEPT
	{
		component_type* p_result{};

		if (this->m_used_indecies.size() == size)
			return p_result;

		if (this->m_free_indecies.empty() == false)
		{
			size_t index = *this->m_free_indecies.begin();

			p_result = &this->m_storage[index];
			this->m_free_indecies.erase(index);
			this->m_used_indecies.insert(index);
		}

		return p_result;
	}

	void deallocate(void) ATHENA_CPP_KEYWORD_NOEXCEPT
	{
		if (this->m_used_indecies.empty() == false)
		{
			size_t index = *this->m_used_indecies.begin();
			this->m_used_indecies.erase(index);
			this->m_free_indecies.insert(index);
		}
	}

private:
	component_type m_storage[size];
	athena_unordered_set<size_t> m_free_indecies;
	athena_unordered_set<size_t> m_used_indecies;
};

class athena_context_t
{
public:
	athena_context_t(void);
	~athena_context_t(void);

	void set_manager_freetype(
		athena_freetype_t* p_manager) ATHENA_CPP_KEYWORD_NOEXCEPT;
	athena_freetype_t* get_manager_freetype(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	athena_session_t* create_session(
		const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
	athena_session_t* get_session(
		const athena_string session_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void register_default_ecs(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void* create_component(
		eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void delete_component(eAthenaECSComponentID id,
		void* p_component) ATHENA_CPP_KEYWORD_NOEXCEPT;

	std::function<void(const void*, void*, void*)> get_callback_of_parsers(
		athena_entity_t id) const ATHENA_CPP_KEYWORD_NOEXCEPT;
	std::function<void(const void*, void*)> get_callback_of_loaders(
		athena_entity_t id) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	athena_char_t* get_href_string_for_writing(
		void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	const athena_char_t* get_href_string_for_reading(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;
	void clear_href_string_for_parsing(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

	// TODO: don't hardcode char, add possibility for changing char for xercesc
	void initialize_html_2_tag_storage(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	bool is_tag_exist_for_html_2(
		const char16_t* p_tag_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void initialize_html_3_tag_storage(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	bool is_tag_exist_for_html_3(
		const char16_t* p_tag_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
 
private:
	void register_default_components(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	void register_default_systems(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	void register_default_parsers(void) ATHENA_CPP_KEYWORD_NOEXCEPT;
	void register_default_loaders(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	athena_freetype_t* m_p_manager_freetype;

	athena_component_css_standard_1_0 m_shared_component_css_standard_1_0;
	athena_component_css_standard_2_1 m_shared_component_css_standard_2_1;
	athena_component_css_standard_3_0 m_shared_component_css_standard_3_0;
	athena_component_html_2_0_validation
		m_shared_component_html_standard_2_0_validation;

	athena_unordered_set<std::u16string> m_html_2_tags;
	athena_unordered_set<std::u16string> m_html_3_tags;
	athena_unordered_set<std::u16string> m_html_4_tags;
	athena_unordered_set<std::u16string> m_html_5_tags;

	athena_unordered_map<std::string, athena_session_t*> m_sessions;

	athena_unordered_map<athena_entity_t, std::function<void*(void)>>
		m_callbacks_for_adding_components;

	athena_unordered_map<athena_entity_t, std::function<void(void*)>>
		m_callbacks_for_deleting_components;

	athena_unordered_map<athena_entity_t,
		std::function<void(const void*, void*, void*)>>
		m_callbacks_for_parsers;

	/// \~english @brief user manages resource allocation by own, the second
	/// argument is only for writting to valid pointer! First argument is your
	/// path obtained from parser callback Second argument is your data to what
	/// the callback need to write There is no return type/value
	athena_unordered_map<athena_entity_t,
		std::function<void(const void*, void*)>>
		m_callbacks_for_loaders;

	athena_char_t
		m_href_string_for_parsing[ATHENA_USE_HREF_STRING_LENGTH_FOR_PARSING];
};

#endif