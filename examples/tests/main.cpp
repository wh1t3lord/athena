#include "../../athena/athena.h"
#include "../../athena/core/include/athena_context.h"

#include <iostream>
#include <string>

void test_ecs()
{
}

void test_css1_parser(const std::string& test_css_text) {}

void test_css2_parser(const std::string& test_css_text) {}

void test_css3_parser(const std::string& test_css_text) {}

int main()
{
	test_ecs();

	test_css1_parser("h1 { color: black; }");

	test_css2_parser("h1 { color: grey; }");

	test_css3_parser("h1 { color: white; }");
}