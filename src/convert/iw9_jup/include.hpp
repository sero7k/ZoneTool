#pragma once

#include <iw9/iw9.hpp>
#include <jup/jup.hpp>
#include <jup/zone/loader.hpp>

namespace zonetool::iw9::converter::jup
{
	void add_csv_row(std::string_view type, std::string_view name);
	const std::filesystem::path& jup_folder();
}
