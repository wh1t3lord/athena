#ifndef _ATHENA_DOCUMENT_INCLUDE_GUARD_
#define _ATHENA_DOCUMENT_INCLUDE_GUARD_

#include "std/athena_string.h"
#include "std/athena_filesystem_path.h"
#include "std/athena_unordered_map.h"
#include "athena_preprocessor.h"
#include "athena_ecs.h"

#ifdef ATHENA_USE_HTML_PARSER
	#include <xercesc/parsers/XercesDOMParser.hpp>
	#include <xercesc/framework/MemBufInputSource.hpp>
	#include <xercesc/sax/HandlerBase.hpp>
#endif

class athena_context_t;
class athena_document_css_engine_t;

class athena_document_t
{
public:
	athena_document_t(athena_context_t* p_context,
		const athena_string document_name, athena_entity_t id);
	~athena_document_t();

	void set_document_name(
		const athena_string& document_name) ATHENA_CPP_KEYWORD_NOEXCEPT;

	const athena_char_t* get_document_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	void set_file_path_name(
		const athena_path& full_path_to_file_name) ATHENA_CPP_KEYWORD_NOEXCEPT;
	const athena_path& get_file_path_name(
		void) const ATHENA_CPP_KEYWORD_NOEXCEPT;

	athena_entity_t get_id() const ATHENA_CPP_KEYWORD_NOEXCEPT;

	/* ECS */
	void add_component(void* p_component) ATHENA_CPP_KEYWORD_NOEXCEPT;
	void* get_component(eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT;

	/// @brief be careful this is a local deleter function for map, it will not
	/// deallocate your allocated memory!
	void delete_component(eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT;

	/* LOADERS */

	/// \~english @brief loads specified file (html) by absolute path. If user
	/// disabled ATHENA_FILESYSTEM it means he must resolve the question with
	/// passing those absolute files to athena
	/// @param full_path_to_file absolute path to file for loading file
	/// \~russian @brief загружает файл (html) по указаному пути, путь должен
	/// быть абсолютным, а не относительным. Если ATHENA_FILESYSTEM отключено,
	/// то пользователь обязан разрешить вопрос с передачей абсолютного пути
	/// @param full_path_to_file абсолютный путь, который пользователь должен
	/// передавать чтобы загрузить файл
	bool load_htlm(
		const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT;

	/// \~english @brief loads all css that htlm contains for loading
	/// \~russian @brief загружает все css файлы которые указаны для загрузки в
	/// html
	bool load_css() ATHENA_CPP_KEYWORD_NOEXCEPT;

	void validate(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

	/// @brief This method returns xercesc::DOMDocument* if user doesn't install
	/// XercesC dependency this method will return nullptr
	/// @param void, nothing
	/// @return void* but it is xercesc::DOMDocument*
	void* get_xerces_document(void) const;

	void update(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
	void load_html(const std::string& content) ATHENA_CPP_KEYWORD_NOEXCEPT;

	void validate_by_html_2_0_standard(void) ATHENA_CPP_KEYWORD_NOEXCEPT;

private:
#ifdef ATHENA_USE_HTML_PARSER
	xercesc::XercesDOMParser* m_p_dom;
#endif
	athena_context_t* m_p_context;
	athena_document_css_engine_t* m_p_css_engine;
	athena_entity_t m_id;
	athena_unordered_map<athena_entity_t, void*> m_component_storage;
	athena_path m_file_path_name;
	std::string m_document_name;
};

#endif