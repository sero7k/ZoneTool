#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class hw_config : public walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>
	{
	public:
		static constexpr auto folder = "hwconfig";
		static constexpr auto extension = ".hwconfigb";

		template <typename Walk>
		static void walk(Walk walk, HwConfig& asset);
	};

	class hw_configurator_info : public walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>
	{
	public:
		static constexpr auto folder = "hwconfiguratorinfo";
		static constexpr auto extension = ".hwconfiguratorinfob";

		template <typename Walk>
		static void walk(Walk walk, HwConfiguratorInfo& asset);
	};

	class hw_config_var_group : public walked_asset<hw_config_var_group, HwConfigVarGroup, ASSET_TYPE_HWCONFIGVARGROUP>
	{
	public:
		static constexpr auto folder = "hwconfigvargroup";
		static constexpr auto extension = ".hwconfigvargroupb";

		template <typename Walk>
		static void walk(Walk walk, HwConfigVarGroup& asset);
	};

	class hw_config_tiered_group : public walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>
	{
	public:
		static constexpr auto folder = "hwconfigtieredgroup";
		static constexpr auto extension = ".hwconfigtieredgroupb";

		template <typename Walk>
		static void walk(Walk walk, HwConfigTieredGroup& asset);
	};

	extern template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	extern template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
	extern template class walked_asset<hw_config_var_group, HwConfigVarGroup, ASSET_TYPE_HWCONFIGVARGROUP>;
	extern template class walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>;
}
