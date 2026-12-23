#pragma once

namespace zonetool::t9::converter::t7::comworld
{
	const auto light_unit_scale = 1.0f; // TODO: BO3 sun over T9 sun, survey stock suns

	const Lighting* find_lighting(const Districts* asset);
	bool is_convertible(const ComPrimaryLight& light);
	zonetool::t7::ComPrimaryLight convert(const ComPrimaryLight& light);
	unsigned int dump(const Districts* asset, const StaticLevelFxList* effects, const std::string& map_name);
}
