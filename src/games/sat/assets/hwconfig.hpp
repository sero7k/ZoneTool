#pragma once
#include "../sat.hpp"

namespace zonetool::sat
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

	class hw_config_tiered_group : public walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>
	{
	public:
		static constexpr auto folder = "hwconfigtieredgroup";
		static constexpr auto extension = ".hwconfigtieredgroupb";

		template <typename Walk>
		static void walk(Walk walk, HwConfigTieredGroup& asset);
	};

	class hw_config_group : public walked_asset<hw_config_group, HwConfigGroup, ASSET_TYPE_HWCONFIGGROUP>
	{
	public:
		static constexpr auto folder = "hwconfiggroup";
		static constexpr auto extension = ".hwconfiggroupb";

		template <typename Walk>
		static void walk(Walk walk, HwConfigGroup& asset);
	};

	class hw_config_registry : public walked_asset<hw_config_registry, HwConfigRegistry, ASSET_TYPE_HWCONFIGREGISTRY>
	{
	public:
		static constexpr auto folder = "hwconfigregistry";
		static constexpr auto extension = ".hwconfigregistryb";

		template <typename Walk>
		static void walk(Walk walk, HwConfigRegistry& asset);
	};

	class import_setting_config : public walked_asset<import_setting_config, ImportSettingConfig, ASSET_TYPE_IMPORTSETTINGCONFIG>
	{
	public:
		static constexpr auto folder = "importsettingconfig";
		static constexpr auto extension = ".importsettingconfigb";

		template <typename Walk>
		static void walk(Walk walk, ImportSettingConfig& asset);
	};

	extern template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	extern template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
	extern template class walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>;
	extern template class walked_asset<hw_config_group, HwConfigGroup, ASSET_TYPE_HWCONFIGGROUP>;
	extern template class walked_asset<hw_config_registry, HwConfigRegistry, ASSET_TYPE_HWCONFIGREGISTRY>;
	extern template class walked_asset<import_setting_config, ImportSettingConfig, ASSET_TYPE_IMPORTSETTINGCONFIG>;
}
