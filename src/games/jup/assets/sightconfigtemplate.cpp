#include <std_include.hpp>
#include "sightconfigtemplate.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void sight_config_template::walk(Walk walk, SightConfigTemplate& asset)
	{
		for (auto& group : asset.configs)
		{
			for (auto& config : group)
			{
				walk.asset(ASSET_TYPE_SIGHTCONFIG, config);
			}
		}
	}

	template class walked_asset<sight_config_template, SightConfigTemplate, ASSET_TYPE_SIGHTCONFIGTEMPLATE>;
}
