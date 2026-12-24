#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	bool is_native_dynent(const DynEntityDef& def); // the others stay script models
	std::vector<const DynEntityDef*> native_dynents(const map_source& source);
	void write_dynents(const map_source& source, target::clipMap_t* asset, utils::memory::allocator& allocator);
}
