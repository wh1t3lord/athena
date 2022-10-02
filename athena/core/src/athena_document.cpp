#include "../include/athena_document.h"

athena_document_t::athena_document_t(athena_string document_name) :
	m_file_path_name{}, m_document_name{document_name}
{
}

athena_document_t::~athena_document_t() {}
