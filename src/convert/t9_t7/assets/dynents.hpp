#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::dynents
{
	std::string dump_model(const XModel* model, float scale);
	std::uint32_t count(const ClipMap* clip_map); // with the free slots of the running game
	void convert(zonetool::t7::clipMap_t& converted, const ClipMap* clip_map, utils::memory::allocator& allocator);
}
