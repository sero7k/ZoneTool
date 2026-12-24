#pragma once

#include <zonetool.hpp>

#include "structs.hpp"

namespace zonetool::t8
{
	const char* type_to_string(XAssetType type);

	XHash xhash(std::string_view text);
	XHash xhash_from_name(std::string_view name);
	std::string xhash_name(XHash hash);
}
