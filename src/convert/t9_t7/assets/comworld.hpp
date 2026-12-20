#pragma once

namespace zonetool::t9::converter::t7::comworld
{
	const auto light_unit_scale = 1.0f; // TODO: BO3 sun over T9 sun, survey stock suns

	const Lighting* find_lighting(const Districts* asset);
	unsigned int dump(const Districts* asset, const std::string& map_name);
}
