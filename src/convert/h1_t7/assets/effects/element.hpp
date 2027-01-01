#pragma once
#include "../effects.hpp"

namespace zonetool::h1::converter::t7::effects
{
	struct element_source
	{
		const FxEffectDef* effect;
		const FxElemDef* elem;
		int index;
		bool looping;
	};

	std::optional<zonetool::t7::FxElemDef> convert_element(const element_source& source, utils::memory::allocator& allocator);
	float find_extent(const zonetool::t7::FxElemDef& elem); // farthest point from the effect
}
