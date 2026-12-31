#pragma once
#include "fx.hpp"

namespace zonetool::t9::converter::t7::light_effects
{
	zonetool::t7::LightDescription* dump_description(const ComPrimaryLight& source, const std::string& name, utils::memory::allocator& allocator);
	void set_color(zonetool::t7::FxElemVisStateSample& sample, const float (&color)[3], float base, float amplitude);

	void add_cookies(const StaticLevelFxList* effects); // of the lights in placed effects, before the cookie array is written
	bool is_flickering(const ComPrimaryLight& light, const StaticLevelFxList* effects);
	std::vector<fx::placed_effect> dump_flickering(const Lighting* lighting, const StaticLevelFxList* effects, const std::string& map_name);
}
