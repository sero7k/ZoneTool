#pragma once

#include <t8/t8.hpp>
#include <t7/t7.hpp>

namespace zonetool::t8::converter::t7
{
	void write_asset(zonetool::t7::XAssetType type, void* header, const std::string& name);
	void write_csv(const std::string& zone_name);
	void clear_csv();
}
