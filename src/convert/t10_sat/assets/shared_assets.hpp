#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::shared_assets
{
	using asset_name = std::pair<std::string, std::string>;
	using dump_function = std::function<void(std::int32_t type, void* header)>;

	void dump_missing(const std::string& zone_name, const dump_function& dump_asset);
}
