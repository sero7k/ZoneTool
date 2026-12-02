#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class sight_config_template : public walked_asset<sight_config_template, SightConfigTemplate, ASSET_TYPE_SIGHTCONFIGTEMPLATE>
	{
	public:
		static constexpr auto folder = "sightconfigtemplate";
		static constexpr auto extension = ".sightconfigtemplateb";

		template <typename Walk>
		static void walk(Walk walk, SightConfigTemplate& asset);
	};

	extern template class walked_asset<sight_config_template, SightConfigTemplate, ASSET_TYPE_SIGHTCONFIGTEMPLATE>;
}
