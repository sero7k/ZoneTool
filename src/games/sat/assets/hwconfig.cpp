#include <std_include.hpp>
#include "hwconfig.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_values(Walk& walk, HwConfigValue*& field, const unsigned int count)
		{
			if (const auto values = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(values[i].unknown8);
					walk.string(values[i].unknown10);
					walk.string(values[i].unknown18);
				}
			}
		}

		template <typename Walk>
		void walk_nodes(Walk& walk, HwConfigNode*& field, const unsigned int count)
		{
			const auto nodes = walk.array(field, count, 7);
			if (!nodes)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& node = nodes[i];
				if (const auto data = walk.array(node.data, node.dataCount, 7))
				{
					for (auto j = 0u; j < node.dataCount; j++)
					{
						walk_values(walk, data[j].values, data[j].valueCount);
						walk.array(data[j].valueNames, data[j].valueNameCount, 7);
					}
				}

				walk.array(node.entries, node.entryCount, 7);
				if (const auto strings = walk.array(node.strings, node.stringCount, 7))
				{
					for (auto j = 0u; j < node.stringCount; j++)
					{
						walk.string(strings[j].unknown8);
					}
				}

				walk_nodes(walk, node.children, node.childCount);
			}
		}

		template <typename Walk>
		void walk_tier_nodes(Walk& walk, HwConfigTierNode*& field, const unsigned int count)
		{
			if (const auto nodes = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(nodes[i].unknown18);
					walk_values(walk, nodes[i].values, nodes[i].valueCount);
					walk_tier_nodes(walk, nodes[i].children, nodes[i].childCount);
				}
			}
		}
	}

	template <typename Walk>
	void hw_config::walk(Walk walk, HwConfig& asset)
	{
		walk.array(asset.groups, asset.groupCount, 7);
		walk_nodes(walk, asset.nodes, asset.nodeCount);
	}

	template <typename Walk>
	void hw_configurator_info::walk(Walk walk, HwConfiguratorInfo& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				if (const auto strings = walk.array(entries[i].strings, entries[i].stringCount, 7))
				{
					for (auto j = 0u; j < entries[i].stringCount; j++)
					{
						walk.string(strings[j]);
					}
				}
			}
		}
	}

	template <typename Walk>
	void hw_config_tiered_group::walk(Walk walk, HwConfigTieredGroup& asset)
	{
		if (const auto tiers = walk.array(asset.tiers, asset.tierCount, 7))
		{
			for (auto i = 0u; i < asset.tierCount; i++)
			{
				if (const auto groups = walk.array(tiers[i].groups, tiers[i].groupCount, 7))
				{
					for (auto j = 0u; j < tiers[i].groupCount; j++)
					{
						walk_tier_nodes(walk, groups[j].nodes, groups[j].nodeCount);
					}
				}
			}
		}
	}

	template <typename Walk>
	void hw_config_group::walk(Walk walk, HwConfigGroup& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				for (auto& string : entries[i].strings)
				{
					walk.string(string.unknown8);
				}
			}
		}
	}

	template <typename Walk>
	void hw_config_registry::walk(Walk walk, HwConfigRegistry& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.string(entries[i].unknown8);
			}
		}
	}

	template <typename Walk>
	void import_setting_config::walk(Walk walk, ImportSettingConfig& asset)
	{
		walk.array(asset.entries, asset.entryCount, 7);
	}

	template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
	template class walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>;
	template class walked_asset<hw_config_group, HwConfigGroup, ASSET_TYPE_HWCONFIGGROUP>;
	template class walked_asset<hw_config_registry, HwConfigRegistry, ASSET_TYPE_HWCONFIGREGISTRY>;
	template class walked_asset<import_setting_config, ImportSettingConfig, ASSET_TYPE_IMPORTSETTINGCONFIG>;
}
