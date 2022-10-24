#include "../include/athena_document.h"
#include "../include/std/athena_log.h"

#include <fstream>
#include <assert.h>

#ifdef ATHENA_USE_HTML_PARSER

	#include <xercesc/dom/DOMNodeList.hpp>
	#include <xercesc/dom/DOMNamedNodeMap.hpp>

#endif

athena_document_t::athena_document_t(
	const athena_string document_name, athena_entity_t id) :
#ifdef ATHENA_USE_HTML_PARSER
	m_p_dom{},
#endif
	m_id{id}, m_file_path_name{}, m_document_name{document_name}
{
#ifdef ATHENA_USE_HTML_PARSER
	this->m_p_dom = new xercesc::XercesDOMParser();
	this->m_p_dom->setValidationScheme(xercesc::XercesDOMParser::Val_Always);
	this->m_p_dom->setDoNamespaces(true);

	#ifdef ATHENA_DEBUG
	xercesc::ErrorHandler* p_error_handler = new xercesc::HandlerBase();
	this->m_p_dom->setErrorHandler(p_error_handler);
	#endif
#endif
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

	if (p_document)
	{
		auto* p_elements = p_document->getElementsByTagName(
			xercesc::XMLString::transcode("link"));

		if (p_elements)
		{
			size_t size = p_elements->getLength();

			for (size_t i = 0; i < size; ++i)
			{
				auto* p_node = p_elements->item(size);

				if (p_node)
				{
					auto* p_attributes = p_node->getAttributes();

					if (p_attributes)
					{
						if (p_attributes->getLength() >= 2)
						{
							auto* p_rel = p_attributes->getNamedItem(
								xercesc::XMLString::transcode("rel"));
							auto* p_type = p_attributes->getNamedItem(
								xercesc::XMLString::transcode("type"));
							auto* p_href = p_attributes->getNamedItem(
								xercesc::XMLString::transcode("href"));

							if (p_rel)
							{
								const char* p_casted =
									xercesc::XMLString::transcode(
										p_rel->getNodeValue());

								if (!strcmp(p_casted, "stylesheet"))
								{
									athena_string_std type;
									if (p_type)
									{
										type = xercesc::XMLString::transcode(
											p_type->getNodeValue());

										if (type.empty() == false)
										{
											if (type.find('/') ==
												athena_string_std::npos)
											{
												if (type == ATHENA_TEXT(""))
												{
												}
											}
										}
									}
								}
								else
								{
									// ignored
								}
							}
							else
							{
								// ignored
							}
						}
						else
						{
							ATHENA_MESSAGE(
								"! link is ignored for loading css, because the "
								"attribute count is lower than 3. You must "
								"specify rel, type, href");
						}
					}
				}
			}
		}
		else
		{
			// TODO: create a method for initialize without css
		}
	}

#endif

	return status;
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