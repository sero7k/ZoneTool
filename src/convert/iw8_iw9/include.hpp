#pragma once

#include <iw8/iw8.hpp>
#include <iw9/iw9.hpp>

namespace zonetool::iw8::converter::iw9
{
	void add_csv_row(std::string_view type, std::string_view name);
	bool has_csv_row(std::string_view type, std::string_view name);
	std::string map_name(std::string_view bsp_name);
	const std::filesystem::path& iw9_folder();
}
