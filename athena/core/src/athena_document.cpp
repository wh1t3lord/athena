#include "../include/athena_document.h"
#include "../include/athena_context.h"
#include "../include/std/athena_log.h"
#include "../include/athena_document_css_engine.h"

#include <fstream>
#include <assert.h>

#ifdef ATHENA_USE_HTML_PARSER

	#include <xercesc/dom/DOMNodeList.hpp>
	#include <xercesc/dom/DOMNamedNodeMap.hpp>

#endif

athena_document_t::athena_document_t(athena_context_t* p_context,
	const athena_string document_name, athena_entity_t id) :
#ifdef ATHENA_USE_HTML_PARSER
	m_p_dom{},
#endif
	m_p_context{p_context}, m_p_css_engine{}, m_id{id}, m_file_path_name{},
	m_document_name{document_name}
{
	assert(this->m_p_context &&
		"you must initialize athena_context_t* field with valid pointer "
		"instance!");

#ifdef ATHENA_USE_HTML_PARSER
	this->m_p_dom = new xercesc::XercesDOMParser();
	this->m_p_dom->setValidationScheme(xercesc::XercesDOMParser::Val_Always);
	this->m_p_dom->setDoNamespaces(true);

	#ifdef ATHENA_DEBUG
	xercesc::ErrorHandler* p_error_handler = new xercesc::HandlerBase();
	this->m_p_dom->setErrorHandler(p_error_handler);
	#endif
#endif

	this->m_p_css_engine = new athena_document_css_engine_t(p_context, this);
}

athena_document_t::~athena_document_t()
{
#ifdef ATHENA_USE_HTML_PARSER
	if (this->m_p_dom)
	{
	#ifdef ATHENA_DEBUG
		if (this->m_p_dom->getErrorHandler())
		{
			xercesc::ErrorHandler* p_handler = this->m_p_dom->getErrorHandler();
			delete p_handler;
		}
	#endif

		delete m_p_dom;
		this->m_p_dom = nullptr;
	}
#endif

	if (this->m_p_css_engine)
	{
		delete this->m_p_css_engine;
		this->m_p_css_engine = nullptr;
	}
}

void* athena_document_t::get_xerces_document(void) const
{
#ifdef ATHENA_USE_HTML_PARSER
	if (this->m_p_dom)
	{
		return this->m_p_dom->getDocument();
	}
#endif

	return nullptr;
}

void athena_document_t::set_document_name(
	const athena_string& document_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_document_name = document_name;
}

const athena_char_t* athena_document_t::get_document_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_document_name.c_str();
}

void athena_document_t::set_file_path_name(
	const athena_path& full_path_to_file_name) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->m_file_path_name = full_path_to_file_name;
}

const athena_path& athena_document_t::get_file_path_name(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_file_path_name;
}

athena_entity_t athena_document_t::get_id(
	void) const ATHENA_CPP_KEYWORD_NOEXCEPT
{
	return this->m_id;
}

void athena_document_t::add_component(
	void* p_component) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	assert(p_component && "you must pass a valid component");

	athena_entity_t component_id = kInvalidEntityID;

	memcpy_s(&component_id, sizeof(athena_entity_t), p_component,
		sizeof(athena_entity_t));

	assert(this->m_component_storage.find(component_id) ==
			this->m_component_storage.end() &&
		"found duplicate in map!");

	this->m_component_storage[component_id] = p_component;
}

void* athena_document_t::get_component(
	eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	void* p_result{};
	if (this->m_component_storage.find(id) == this->m_component_storage.end())
		return p_result;

	p_result = this->m_component_storage.at(id);

	athena_entity_t validation = kInvalidEntityID;

	memcpy_s(&validation, sizeof(athena_entity_t), p_result,
		sizeof(athena_entity_t));

	assert(validation == id &&
		"your passed component id doesn't equal to id what the component has!");

	return p_result;
}

/// @brief be careful this is a local deleter function for map, it will not
/// deallocate your allocated memory!
void athena_document_t::delete_component(
	eAthenaECSComponentID id) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->m_component_storage.find(id) != this->m_component_storage.end())
	{
		this->m_component_storage.erase(id);
	}
}

bool athena_document_t::load_htlm(
	const athena_path& full_path_to_file) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool status{};

#ifdef ATHENA_USE_HTML_PARSER
	#ifdef ATHENA_USE_FILESYSTEM
	status = std::filesystem::exists(full_path_to_file);

	if (status == false)
	{
		ATHENA_MESSAGE("! failed to load document by the following path: {}",
			full_path_to_file);
		return status;
	}

	status = std::filesystem::is_directory(full_path_to_file);

	if (status)
	{
		ATHENA_MESSAGE("! failed to load document because your path specifies "
					   "the directory : {}",
			full_path_to_file);

		status = false;

		return status;
	}

	this->m_file_path_name = full_path_to_file;
	std::ifstream file(full_path_to_file);

	assert(file.good() && "failed to open file");

	std::string content;

	file.seekg(0, std::ios::end);
	content.reserve(file.tellg());
	file.seekg(0, std::ios::beg);

	content.assign(
		std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	#else

	std::string content = full_path_to_file.string();

	#endif

	this->load_html(content);

#endif

	status = true;
	return status;
}

bool athena_document_t::load_css() ATHENA_CPP_KEYWORD_NOEXCEPT
{
	bool status{};

	/*
	auto* p_node = this->get_element_by_tag(GUMBO_TAG_HEAD);

	if (p_node)
	{
	    const auto& links =
	        this->get_elements_from_children(p_node, GUMBO_TAG_LINK);

	    std::filesystem::path file_path;
	    std::string file_format_name;

	    bool is_found_file_name{};
	    bool is_stylesheet_link{};

	    if (links.empty() == false)
	        status = true;

	    for (auto* p_link : links)
	    {
	        is_stylesheet_link = false;

	        auto attributes = p_link->v.element.attributes;

	        for (int i = 0; i < attributes.length; ++i)
	        {
	            GumboAttribute* p_attribute =
	                static_cast<GumboAttribute*>(attributes.data[i]);

	            if (strcmp(p_attribute->name, "rel") == 0)
	            {
	                if (strcmp(p_attribute->value, "stylesheet") != 0)
	                {
	                    break;
	                }
	                else
	                {
	                    is_stylesheet_link = true;
	                }
	            }

	            if (strcmp(p_attribute->name, "type") == 0)
	            {
	                std::string_view temp = p_attribute->value;

	                if (temp.find('/') != std::string_view::npos)
	                {
	                    file_format_name = temp.substr(temp.find('/') + 1);
	                    std::cout
	                        << "User suggested a format: " << file_format_name
	                        << std::endl;
	                }
	                else
	                {
	                    std::cout << "can't deduce the MIME type: " << temp
	                              << std::endl;
	                    file_format_name = temp;
	                }
	            }

	            if (strcmp(p_attribute->name, "href") == 0)
	            {
	                std::string temp = p_attribute->value;

	                if (temp.empty())
	                {
	                    std::cout << "! You have an empty href attribute for "
	                                 "link at line "
	                              << p_link->v.element.start_pos.line
	                              << " and at column "
	                              << p_link->v.element.start_pos.column
	                              << std::endl;
	                }
	                else
	                {
	                    file_path = temp;

	                    if (!file_path.has_extension())
	                    {
	                        if (file_format_name.empty())
	                        {
	                            file_path.replace_extension("css");
	                        }
	                        else
	                        {
	                            file_path.replace_extension(file_format_name);
	                        }
	                    }

	                    auto path_to_file =
	                        this->m_file_path_name.parent_path();

	                    path_to_file /= file_path;

	                    file_path = path_to_file;
	                    is_found_file_name = true;
	                }
	            }
	        }

	        if (!is_found_file_name && is_stylesheet_link)
	        {
	            std::cout << "! file name wasn't found for a link at line "
	                      << p_link->v.element.start_pos.line << " and column "
	                      << p_link->v.element.start_pos.column << std::endl;
	            status = false;
	        }

	        std::cout << "loading css: " << file_path.string() << std::endl;
	    }
	}*/

#ifdef ATHENA_USE_HTML_PARSER
	// TODO: add custom parser for this thing like ecs example
	assert(
		this->m_p_dom && "you must initialize DOM before calling this method!");

	auto* p_document = this->m_p_dom->getDocument();

	auto callback =
		this->m_p_context->get_callback_of_parsers(kParserTagLinkFor_CSS);

	assert(callback != nullptr &&
		"you must have a callback for parsing tag 'link' for CSS loading");
	assert(this->m_file_path_name.empty() == false &&
		"you must provide full path to loaded document!");

	callback(reinterpret_cast<const char*>(
				 this->m_file_path_name.u8string().c_str()),
		p_document, this->m_p_context->get_href_string_for_writing());

	const athena_char_t* p_href =
		this->m_p_context->get_href_string_for_reading();

	ATHENA_MESSAGE("[CSS] file for loading: {}", p_href);

	// TODO: finish css loading
#endif

	return status;
}

void athena_document_t::validate(void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	this->validate_by_html_2_0_standard();
}

void athena_document_t::load_html(
	const std::string& content) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	assert(content.empty() == false && "you can't pass an empty string here");

#ifdef ATHENA_USE_HTML_PARSER
	xercesc::MemBufInputSource buffer(
		(const XMLByte*)content.c_str(), content.size(), "raw content of html");

	this->m_p_dom->parse(buffer);
#endif
}

void athena_document_t::validate_by_html_2_0_standard(
	void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->get_component(kComponent_Validation_HTML_2_0) == nullptr)
	{
		ATHENA_MESSAGE("! can't validate document by HTLM 2.0, because you "
					   "didn't add component kComponent_Validation_HTML_2_0");
		return;
	}

#ifdef ATHENA_USE_HTML_PARSER
	assert(this->m_p_dom &&
		"you must initialize xerces DOM before calling this method");

	auto* p_document = this->m_p_dom->getDocument();

	assert(p_document &&
		"xerces must return valid instance by calling getDocument method!");

	auto* p_elements =
		p_document->getElementsByTagName(ATHENA_TEXT_XERCES("head"));

	assert(p_elements);

	if (p_elements == nullptr)
	{
		ATHENA_MESSAGE(
			"! you enabled HTML 2.0 validation standard. You don't have HEAD "
			"tag in your HTML document: [{}]",
			(const char*)this->m_file_path_name.u8string().c_str());
	}

	assert(p_elements->getLength() == 1 &&
		"you enabled HTML 2.0 validation standard. you must specify only on "
		"HEAD tag");

	if (p_elements)
	{
		auto* p_node = p_elements->item(0);

		assert(p_node && "xerces must return a valid node!");

		if (p_node)
		{
			auto* p_child_nodes = p_node->getChildNodes();

			assert(p_child_nodes &&
				"xerces must return a valid nodelist of HEAD tag. your HEAD "
				"tag must contain at least one child node.");
			assert(p_child_nodes->getLength() &&
				"you enabled HTML 2.0 validation standard. your HEAD tag must "
				"contain at least one child node.");

			if (p_child_nodes)
			{
				bool is_title_found = false;
				for (size_t i = 0; i < p_child_nodes->getLength(); ++i)
				{
					auto* p_node = p_child_nodes->item(i);

					if (p_node)
					{
						if (p_node->getNodeType() ==
							xercesc::DOMNode::NodeType::ELEMENT_NODE)
						{
							std::u16string_view cmp(p_node->getNodeName());
							if (cmp == ATHENA_TEXT_XERCES("title"))
							{
								is_title_found = true;
								break;
							}
						}
					}
				}

				assert(is_title_found &&
					"you enabled HTML 2.0 validation standard. you MUST have "
					"TITLE tag in your HEAD tag.");
			}
		}
	}

	auto* p_all_nodes =
		p_document->getElementsByTagName(ATHENA_TEXT_XERCES("*"));

	assert(p_all_nodes && "xercesc must return all nodes by '*'");

	if (p_all_nodes)
	{
		bool is_exist{};
		for (size_t i = 0; i < p_all_nodes->getLength(); ++i)
		{
			auto* p_node = p_all_nodes->item(i);

			if (p_node)
			{
				if (p_node->getNodeType() ==
					xercesc::DOMNode::NodeType::ELEMENT_NODE)
				{
					is_exist = this->m_p_context->is_tag_exist_for_html_2(
						p_node->getNodeName());

					if (!is_exist)
					{
						std::u16string_view view(p_node->getNodeName());
						std::u8string casted(view.begin(), view.end());

						ATHENA_MESSAGE(
							"you enabled HTML 2.0 validation standard. the tag "
							"doesn't exist in HTML 2.0 "
							"standard: '{}'",
							reinterpret_cast<const char*>(casted.c_str()));
					}
				}
			}
		}
	}

	ATHENA_MESSAGE("Validation HTML 2.0 is completed!");
#endif
}

void athena_document_t::update(void) ATHENA_CPP_KEYWORD_NOEXCEPT
{
	if (this->m_p_css_engine)
	{
		this->m_p_css_engine->calculate();
	}
}