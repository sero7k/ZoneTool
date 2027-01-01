#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::dynents
{
	std::string dump_model(const XModel* model, float scale);
	std::string dump_thrown_model(const XModel* model, const PhysPreset* preset = nullptr); // empty without a preset, BO3 cannot throw it (sub_14146FE90)
	std::uint32_t count(const ClipMap* clip_map); // with the free slots of the running game
	void use_target_flags(bool enabled); // the flags and contents of a source game are the ones of BO3 (T8)
	void convert(zonetool::t7::clipMap_t& converted, const ClipMap* clip_map, utils::memory::allocator& allocator);
}
