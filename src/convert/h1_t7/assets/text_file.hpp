#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::text_file
{
	std::string read_rawfile(const std::string& name); // empty without the file
	std::map<std::string, std::string> read_table(const std::string& name); // first column, second column
}
