#pragma once
#include "include.hpp"

namespace zonetool::h1::converter::t7::output
{
	void set_t7_folder(const std::filesystem::path& folder);
	void finish(const std::string& zone_name, bool is_map);
}
