#include "athena.h"

#include <etl/array.h>
#include <etl/vector.h>
#include <etl/unordered_map.h>
#include <etl/unordered_set.h>
#include <etl/string.h>
#include <etl/string_view.h>

#define ATHENA_CAST_TO_CONTEXT(ctx) static_cast<athena_context_t*>(ctx.m_p_data)
#define ATHENA_CAST_TO_SESSION(ctx) static_cast<athena_session_t*>(ctx.m_p_data)

class athena_string_streamer_t;
class athena_string_manager_t;
class athena_parser_html_t;
class athena_parser_css_t;
class athena_session_t;
class athena_context_t;

/* TYPEDEF */

using athena_string_streaming_t = etl::string<ATHENA_DEF_STREAMING_STRING_SIZE>;
using athena_string_path_t = etl::string<ATHENA_DEF_OS_PATH_LENGTH>;
using athena_string_tag_t = etl::string<ATHENA_DEF_HTML_MAX_TAG_LENGTH>;
using athena_string_tag_attribute_t =
	etl::string<ATHENA_DEF_HTML_MAX_TAG_ATTRIBUTE_LENGTH>;

/* TYPEDEF */

/* ENUM */

enum athena_validation_type_e
{
	kType_Context,
	kType_Session,
	kType_Unknown = -1
};

enum athena_html_tag_type_e
{
	kTag_TITLE,
	kTag_NEXTID,
	kTag_A,
	kTag_ISINDEX,
	kTag_PLAINTEXT,
	kTag_LISTING,
	kTag_P,
	kTag_H1,
	kTag_H2,
	kTag_H3,
	kTag_H4,
	kTag_H5,
	kTag_H6,
	kTag_ADDRESS,
	kTag_UL,
	kTag_LI,
	kTag_HP1,
	kTag_HP2,
	kTag_HP3,
	kTag_HP4,
	kTag_HP5,
	kTag_HP6,
	kTag_EndOfEnum
};

/* ENUM */

/* FUNCTION */

athena_string_tag_t athena_tag_to_string(athena_html_tag_type_e type)
{
	switch (type)
	{
	case athena_html_tag_type_e::kTag_A:
	{
		return "a";
	}
	case athena_html_tag_type_e::kTag_ADDRESS:
	{
		return "address";
	}
	case athena_html_tag_type_e::kTag_H1:
	{
		return "h1";
	}
	case athena_html_tag_type_e::kTag_H2:
	{
		return "h2";
	}
	case athena_html_tag_type_e::kTag_H3:
	{
		return "h3";
	}
	case athena_html_tag_type_e::kTag_H4:
	{
		return "h4";
	}
	case athena_html_tag_type_e::kTag_H5:
	{
		return "h5";
	}
	case athena_html_tag_type_e::kTag_H6:
	{
		return "h6";
	}
	case athena_html_tag_type_e::kTag_HP1:
	{
		return "hp1";
	}
	case athena_html_tag_type_e::kTag_HP2:
	{
		return "hp2";
	}
	case athena_html_tag_type_e::kTag_HP3:
	{
		return "hp3";
	}
	case athena_html_tag_type_e::kTag_HP4:
	{
		return "hp4";
	}
	case athena_html_tag_type_e::kTag_HP5:
	{
		return "hp5";
	}
	case athena_html_tag_type_e::kTag_HP6:
	{
		return "hp6";
	}
	case athena_html_tag_type_e::kTag_ISINDEX:
	{
		return "isindex";
	}
	case athena_html_tag_type_e::kTag_LI:
	{
		return "li";
	}
	case athena_html_tag_type_e::kTag_LISTING:
	{
		return "listing";
	}
	case athena_html_tag_type_e::kTag_NEXTID:
	{
		return "nextid";
	}
	case athena_html_tag_type_e::kTag_P:
	{
		return "p";
	}
	case athena_html_tag_type_e::kTag_PLAINTEXT:
	{
		return "plaintext";
	}
	case athena_html_tag_type_e::kTag_TITLE:
	{
		return "title";
	}
	case athena_html_tag_type_e::kTag_UL:
	{
		return "ul";
	}
	default:
	{
		return "";
	}
	}
}

/* FUNCTION */

/* CLASS */

class athena_string_manager_t
{
public:
	athena_string_manager_t() : m_allocated_strings_count{} {}
	~athena_string_manager_t() {}

	const char* allocate_string()
	{
		const char* p_result{};
		if (this->m_allocated_strings_count >=
			ATHENA_DEF_STRING_STORAGE_SIZE - 1)
			return p_result;

		p_result = this->m_storage[this->m_allocated_strings_count].data();

		return p_result;
	}

private:
	int m_allocated_strings_count;
	etl::vector<etl::string<ATHENA_DEF_STRING_STORAGE_LENGTH>,
		ATHENA_DEF_STRING_STORAGE_SIZE>
		m_storage;
};

class athena_parser_html_t
{
public:
	athena_parser_html_t() {}
	~athena_parser_html_t() {}

	void parse(athena_html_parser_type_e type) {}

private:
};

class athena_parser_css_t
{
public:
	athena_parser_css_t() {}
	~athena_parser_css_t() {}

	void parse(athena_css_parser_type_e type) {}

private:
};

class athena_dom_tree_t
{
public:
	athena_dom_tree_t() {}
	~athena_dom_tree_t() {}
};

class athena_session_t
{
public:
	athena_session_t() : m_session_id{-1} {}
	~athena_session_t() {}

	void set_id(int session_id) { this->m_session_id = session_id; }
	int get_id() const noexcept { return this->m_session_id; }

	void clear_my_data()
	{
		std::memset(this->m_csses.data(), 0,
			ATHENA_DEF_OS_PATH_LENGTH * ATHENA_DEF_MAX_CSS_FILES_PER_SESSION);
		std::memset(this->m_html_path.data(), 0, ATHENA_DEF_OS_PATH_LENGTH);
		this->m_session_id = -1;
	}

	bool is_deallocated()
	{
		return this->m_session_id == -1 && this->m_html_path.empty();
	};

private:
	int m_session_id;
	athena_string_path_t m_html_path;
	etl::vector<athena_string_path_t, ATHENA_DEF_MAX_CSS_FILES_PER_SESSION>
		m_csses;
};

class athena_resource_manager_t
{
public:
	athena_resource_manager_t()
	{
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_A] = "a";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_TITLE] =
			"title";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_NEXTID] =
			"nextid";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_ISINDEX] =
			"isindex";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_PLAINTEXT] =
			"plaintext";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_LISTING] =
			"listing";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_P] = "p";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H1] = "h1";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H2] = "h2";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H3] = "h3";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H4] = "h4";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H5] = "h5";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H6] = "h6";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_ADDRESS] =
			"address";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_UL] = "ul";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_LI] = "li";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP1] = "hp1";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP2] = "hp2";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP3] = "hp3";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP4] = "hp4";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP5] = "hp5";
		m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP6] = "hp6";
	}
	~athena_resource_manager_t() {}

	const char* convert_tag_type_to_string(athena_html_tag_type_e tag)
	{
		return this->m_html_tags_type_to_string.at(tag).c_str();
	}

	athena_html_tag_type_e convert_string_to_tag_type(const char* str)
	{
		assert(str && "must be a valid string!");
		assert(strlen(str) && "must be a not empty string!");

		return this->m_html_string_to_tags_type.at(str);
	}

private:
	etl::unordered_map<athena_html_tag_type_e, athena_string_tag_t,
		athena_html_tag_type_e::kTag_EndOfEnum>
		m_html_tags_type_to_string;
	etl::unordered_map<athena_string_tag_t, athena_html_tag_type_e,
		athena_html_tag_type_e::kTag_EndOfEnum>
		m_html_string_to_tags_type;
	athena_string_manager_t m_manager_string;
};

class athena_context_t
{
public:
	athena_context_t() : m_active_sessions{} {}
	~athena_context_t() {}

	athena_session_t* allocate_session()
	{
		athena_session_t* p_result{};
		if (this->m_active_sessions >= ATHENA_DEF_SESSION_COUNT - 1)
			return p_result;

		p_result = &this->m_sessions[this->m_active_sessions];

		p_result->set_id(this->m_active_sessions);
		++this->m_active_sessions;

		return p_result;
	}

	void deallocate_session(athena_session_t* p_session)
	{
		assert(p_session && "must pass a valid session");

		if (p_session)
		{
			p_session->clear_my_data();
		}

		--this->m_active_sessions;
	}

	athena_session_t* get_session(int session_id)
	{
		assert((session_id >= 0 && session_id < ATHENA_DEF_SESSION_COUNT) &&
			"session_id must be greater or equal to 0 and less than "
			"ATHENA_DEF_SESSION_COUNT!");

		athena_session_t* p_result = &this->m_sessions[session_id];

		assert(p_result->get_id() == session_id && "class has different data!");

		return p_result;
	}

	void shutdown_all_sessions()
	{
		if (!this->m_active_sessions)
			return;

		int current_sessions = this->m_active_sessions;
		for (int i = 0; i < current_sessions; ++i)
		{
			athena_session_t* p_session = &this->m_sessions[i];
			this->deallocate_session(p_session);
		}

		assert(this->m_active_sessions == 0);
	}

private:
	int m_active_sessions;
	athena_parser_html_t m_parser_html;
	athena_parser_css_t m_parser_css;
	athena_resource_manager_t m_resource_manager;
	etl::array<athena_session_t, ATHENA_DEF_SESSION_COUNT> m_sessions;
};

/* CLASS */

/* API */

athena_handle_t athena_initialize_context()
{
	athena_handle_t library;

	library.m_p_data = new athena_context_t();
	library.m_type = athena_validation_type_e::kType_Context;

	return library;
}

void athena_shutdown_context(athena_handle_t context)
{
	assert(
		context.m_p_data && "can't shutdown context because data is nullptr!");

	athena_shutdown_all_sessions(context);

	athena_context_t* p_context = ATHENA_CAST_TO_CONTEXT(context);

	delete p_context;
}

void athena_shutdown_all_sessions(athena_handle_t context)
{
	assert(context.m_p_data &&
		"can't shutdown all sessions because context contains invalid field "
		"m_p_data");

	athena_context_t* p_context = ATHENA_CAST_TO_CONTEXT(context);

	p_context->shutdown_all_sessions();
}
