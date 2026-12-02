#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class sight_config : public walked_asset<sight_config, SightConfig, ASSET_TYPE_SIGHTCONFIG>
	{
	public:
		static constexpr auto folder = "sightconfig";
		static constexpr auto extension = ".sightconfigb";

		template <typename Walk>
		static void walk(Walk walk, SightConfig& asset);
	};

	extern template class walked_asset<sight_config, SightConfig, ASSET_TYPE_SIGHTCONFIG>;
}
