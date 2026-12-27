#pragma once
#include "../include.hpp"

namespace zonetool::t8::converter::t7::clipmap
{
	void add_model_collision(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator);
	zonetool::t9::converter::t7::native_collision convert(const ClipMap* asset, const EntityList* entities, const zonetool::t9::ClipMap* props,
		t9::converted_assets& assets);
}
