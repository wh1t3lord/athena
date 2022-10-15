#include "../../athena/athena.h"
#include "../../athena/parser.css1/include/athena_css_parser.h"

#include <iostream>
#include <string>

void test_css1_parser(const std::string& test_css_text) 
{

}

void test_css2_parser(const std::string& test_css_text) {}

void test_css3_parser(const std::string& test_css_text) {}

int main() 
{
	test_css1_parser("h1 { color: black; }");

	test_css2_parser("h1 { color: grey; }");
	
	test_css3_parser("h1 { color: white; }");
}