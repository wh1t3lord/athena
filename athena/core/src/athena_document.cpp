#include "../include/athena_document.h"

athena_document::athena_document(const athena_path& path_to_file_or_name) :
	m_file_path_name{path_to_file_or_name},
	m_document_name{path_to_file_or_name.filename().c_str()}
{
}

athena_document::~athena_document() {}
