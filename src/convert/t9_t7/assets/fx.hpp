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

	void set_world(const GfxWorld* world);
	std::string dump(const FxEffectDef* asset);
	std::string dump_rattle(const DynModel* source, std::uint32_t index);
	std::map<std::string, std::vector<placed_effect>> dump_exploders(const StaticLevelFxList* asset, std::string_view prefix);
	std::vector<placed_effect> dump_placed(const StaticLevelFxList* asset, const std::string& map_name);
}
