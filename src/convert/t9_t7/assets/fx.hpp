#pragma once

namespace zonetool::t9::converter::t7::fx
{
	struct placed_effect
	{
		std::string name;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		std::int32_t start_msec;
		float scale;
	};

	std::string dump(const FxEffectDef* asset);
	std::vector<placed_effect> dump_placed(const StaticLevelFxList* asset, const std::string& map_name);
}
