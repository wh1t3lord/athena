#include "../include/athena_api.h"
#include "../include/athena_context.h"
#include "../include/athena_freetype.h"
#include "../include/athena_session.h"
#include "../include/athena_document.h"

#include <assert.h>

#ifdef _WIN32
	#include <windows.h>
#endif

#ifdef ATHENA_USE_HTML_PARSER
	#include <xercesc/util/PlatformUtils.hpp>
#endif

enum class eAthenaType : int
{
	kAthenaType_Context,
	kAthenaType_Session,
	kAthenaType_Document,
	kAthenaType_Invalid = -1
};

athena_handle_t athena_initialize_library()
{
	athena_context_t* p_context = new athena_context_t();

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = new athena_freetype_t();
	p_freetype->initialize();
	p_context->set_manager_freetype(p_freetype);
#endif

#ifdef _WIN32
	SetConsoleOutputCP(65001);
#endif

#ifdef ATHENA_USE_HTML_PARSER
	xercesc::XMLPlatformUtils::Initialize();
#endif

	return {p_context, static_cast<int>(eAthenaType::kAthenaType_Context)};
}

void athena_shutdown_library(athena_handle_t handle)
{
	assert(handle.m_p_data &&
		"you must pass a valid pointer of athena_context_t. Context wasn't "
		"initialized or it was deleted!");
	assert(
		handle.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"you must pass a handle that contains athena_context_t!!!!");

	athena_context_t* p_context =
		static_cast<athena_context_t*>(handle.m_p_data);

#ifdef ATHENA_USE_FREETYPE
	athena_freetype_t* p_freetype = p_context->get_manager_freetype();
	p_freetype->shutdown();

	delete p_freetype;
#endif

	delete p_context;

#ifdef ATHENA_USE_HTML_PARSER
	xercesc::XMLPlatformUtils::Terminate();
#endif
}

void athena_initialize_ecs(athena_handle_t context,
	athena_callback_user_initialize_ecs p_callback,
	bool need_to_add_standard_components_from_athena_library)
{
	assert(context.m_p_data &&
		"you need to pass a valid handle that will contain a valid pointer of "
		"athena_library_t instance!");
	assert(
		context.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"the m_type field doesn't represent athena_context_t type!");

	athena_context_t* p_context =
		static_cast<athena_context_t*>(context.m_p_data);

	if (need_to_add_standard_components_from_athena_library == true)
	{
		p_context->register_default_ecs();
	}
	else
	{
		assert(p_callback &&
			"user must pass a valid instance of "
			"athena_callback_user_initialize_ecs!");
	}

	if (p_callback)
	{
		p_callback();
	}
}

void* athena_ecs_get_component_from_document(
	athena_handle_t document, eAthenaECSComponentID component_id)
{
	assert(document.m_p_data &&
		"you must pass a valid pointer of athena_document_t!");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a handle that represents a type of athena_document_t!");

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	void* p_result = p_document->get_component(component_id);

	return p_result;
}

bool athena_ecs_delete_component_to_document(athena_handle_t context,
	athena_handle_t document, eAthenaECSComponentID component_id)
{
	assert(context.m_p_data &&
		"you must pass a valid pointer of athena_context_t!");
	assert(
		context.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"you must pass a type that represents an athena_context_t instance");

	assert(document.m_p_data &&
		"you must pass a valid pointer of athena_documen_t!");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a type that represents an athena_document_t instance");

	athena_context_t* p_context =
		static_cast<athena_context_t*>(context.m_p_data);

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	p_context->delete_component(
		component_id, p_document->get_component(component_id));
	p_document->delete_component(component_id);

	return true;
}

bool athena_ecs_add_component_to_document(athena_handle_t context,
	athena_handle_t document, eAthenaECSComponentID component_id)
{
	assert(context.m_p_data &&
		"you must pass a valid pointer of athena_context_t!");
	assert(
		context.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"you must pass a type that represents an athena_context_t instance");

	assert(document.m_p_data &&
		"you must pass a valid pointer of athena_documen_t!");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a type that represents an athena_document_t instance");

	athena_context_t* p_context =
		static_cast<athena_context_t*>(context.m_p_data);

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	void* p_component = p_context->create_component(component_id);

	if (p_component == nullptr)
		return false;

	p_document->add_component(p_component);

	return true;
}

bool athena_context_create_session(
	athena_handle_t context, const athena_string session_name)
{
	assert(context.m_p_data && "you can't pass an invalid context here");

	assert(
		context.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"you must pass a handle that contains athena_context_t!!!!");

	athena_context_t* p_context =
		static_cast<athena_context_t*>(context.m_p_data);

	auto* p_result = p_context->create_session(session_name);

	return !!(p_result);
}

athena_handle_t athena_context_get_session(
	athena_handle_t context, const athena_string session_name)
{
	assert(context.m_p_data && "you can't pass an invalid context here");
	assert(
		context.m_type == static_cast<int>(eAthenaType::kAthenaType_Context) &&
		"you must pass a handle that contains athena_context_t!!!!");

	athena_session_t* p_result{};

	athena_context_t* p_context =
		static_cast<athena_context_t*>(context.m_p_data);

	p_result = p_context->get_session(session_name);

	return {p_result, static_cast<int>(eAthenaType::kAthenaType_Session)};
}

void athena_context_destroy_session(
	athena_handle_t p_context, const athena_string session_name)
{
}

bool athena_session_create_document(
	athena_handle_t session, const athena_string document_name)
{
	assert(session.m_p_data && "you must pass a valid pointer of session");
	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!!!");

	athena_session_t* p_session =
		static_cast<athena_session_t*>(session.m_p_data);

	bool status = p_session->create_document(document_name);

	return status;
}

bool athena_session_load_document(athena_handle_t session,
	const athena_string document_name,
	const athena_char_t* p_string_full_path_to_file)
{
	bool status{};

	assert(session.m_p_data && "you must pass a valid pointer of session");
	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!!!");
	assert(p_string_full_path_to_file != nullptr &&
		"you must pass a not empty string!");

	athena_session_t* p_session =
		static_cast<athena_session_t*>(session.m_p_data);

	status =
		p_session->load_document(document_name, p_string_full_path_to_file);

	return status;
}

void athena_session_delete_document(
	athena_handle_t session, const athena_string document_name)
{
	assert(session.m_p_data &&
		"you must pass a valid pointer of athena_session_t!");

	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!");
}

athena_handle_t athena_session_get_document(
	athena_handle_t session, const athena_string document_name)
{
	assert(session.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_session_t!");
	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!");

	athena_session_t* p_session =
		static_cast<athena_session_t*>(session.m_p_data);

	athena_document_t* p_document = p_session->get_document(document_name);

	assert(
		p_document && "you must pass a valid name of document what you loaded");

	return {p_document, static_cast<int>(eAthenaType::kAthenaType_Document)};
}

void athena_session_set_width(athena_handle_t session, float width)
{
	assert(session.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_session_t!");
	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!");

	athena_session_t* p_session =
		static_cast<athena_session_t*>(session.m_p_data);

	p_session->set_width(width);
}

void athena_session_set_height(athena_handle_t session, float height)
{
	assert(session.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_session_t!");
	assert(
		session.m_type == static_cast<int>(eAthenaType::kAthenaType_Session) &&
		"you must pass a handle that contains athena_session_t!");

	athena_session_t* p_session =
		static_cast<athena_session_t*>(session.m_p_data);

	p_session->set_height(height);
}

bool athena_document_load_css(athena_handle_t document)
{
	bool result{};

	assert(document.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_document_t");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a handle that contains athena_document_t!");

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	result = p_document->load_css();

	return result;
}

void athena_document_validate(athena_handle_t document)
{
	assert(document.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_document_t");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a handle that contains athena_document_t!");

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	p_document->validate();
}

void athena_document_update(athena_handle_t document)
{
	assert(document.m_p_data != nullptr &&
		"you must pass a valid pointer of athena_document_t");
	assert(document.m_type ==
			static_cast<int>(eAthenaType::kAthenaType_Document) &&
		"you must pass a handle that contains athena_document_t!");

	athena_document_t* p_document =
		static_cast<athena_document_t*>(document.m_p_data);

	p_document->update();
}

const athena_char_t* athena_translate_enum_athenaecscomponentid(
	eAthenaECSComponentID id)
{
	switch (id)
	{
	case kComponent_CSS_Standard_1_0:
	{
		return ATHENA_TEXT("kComponent_CSS_Standard_1_0");
	}
	case kComponent_CSS_Standard_2_1:
	{
		return ATHENA_TEXT("kComponent_CSS_Standard_2_1");
	}
	case kComponent_CSS_Standard_3_0:
	{
		return ATHENA_TEXT("kComponent_CSS_Standard_3_0");
	}
	case kComponent_Validation_HTML_2_0:
	{
		return ATHENA_TEXT("kComponent_Validation_HTML_2_0");
	}
	default:
	{
		return ATHENA_TEXT("UNKNOWN_VALIDATION_HTML_VERSION");
	}
	}
}

const athena_char_t* athena_translate_enum_athenacssdeclarationcolorkeyword(
	eAthenaCSSDeclarationColorKeyword keyword)
{
	switch (keyword)
	{
	case eAthenaCSSDeclarationColorKeyword::kAqua:
	{
		return ATHENA_TEXT("Aqua");
	}
	case eAthenaCSSDeclarationColorKeyword::kBlack:
	{
		return ATHENA_TEXT("Black");
	}
	case eAthenaCSSDeclarationColorKeyword::kBlue:
	{
		return ATHENA_TEXT("Blue");
	}
	case eAthenaCSSDeclarationColorKeyword::kFuchsia:
	{
		return ATHENA_TEXT("Fuchsia");
	}
	case eAthenaCSSDeclarationColorKeyword::kGray:
	{
		return ATHENA_TEXT("Gray");
	}
	case eAthenaCSSDeclarationColorKeyword::kGreen:
	{
		return ATHENA_TEXT("Green");
	}
	case eAthenaCSSDeclarationColorKeyword::kLime:
	{
		return ATHENA_TEXT("Lime");
	}
	case eAthenaCSSDeclarationColorKeyword::kMaroon:
	{
		return ATHENA_TEXT("Maroon");
	}
	case eAthenaCSSDeclarationColorKeyword::kNavy:
	{
		return ATHENA_TEXT("Navy");
	}
	case eAthenaCSSDeclarationColorKeyword::kOlive:
	{
		return ATHENA_TEXT("Olive");
	}
	case eAthenaCSSDeclarationColorKeyword::kPurple:
	{
		return ATHENA_TEXT("Purple");
	}
	case eAthenaCSSDeclarationColorKeyword::kRed:
	{
		return ATHENA_TEXT("Red");
	}
	case eAthenaCSSDeclarationColorKeyword::kSilver:
	{
		return ATHENA_TEXT("Silver");
	}
	case eAthenaCSSDeclarationColorKeyword::kTeal:
	{
		return ATHENA_TEXT("Teal");
	}
	case eAthenaCSSDeclarationColorKeyword::kWhite:
	{
		return ATHENA_TEXT("White");
	}
	case eAthenaCSSDeclarationColorKeyword::kYellow:
	{
		return ATHENA_TEXT("Yellow");
	}
	default:
	{
		return ATHENA_TEXT("UNKNOWN_COLOR_KEYWORD");
	}
	}
}
