#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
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

	extern template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	extern template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
}
