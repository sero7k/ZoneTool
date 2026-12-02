#include <std_include.hpp>
#include "hwconfig.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_value(Walk& walk, HwConfigValue& value)
		{
			if (value.type == HW_CONFIG_VALUE_STRING)
			{
				if (const auto string = walk.array(value.string, 1, 7))
				{
					if (string->hasUnknown10)
					{
						walk.string(string->unknown10);
					}
					if (string->hasUnknown18)
					{
						walk.string(string->unknown18);
					}
					if (string->hasUnknown20)
					{
						walk.string(string->unknown20);
					}
				}
			}
			else if (value.type == HW_CONFIG_VALUE_INT64)
			{
				walk.array(value.int64, 1, 7);
			}
		}

		template <typename Walk>
		void walk_var_data(Walk& walk, HwConfigVarData*& field, const unsigned int count)
		{
			const auto data = walk.array(field, count, 7);
			if (!data)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				if (const auto values = walk.array(data[i].values, data[i].valueCount, 7))
				{
					for (auto j = 0u; j < data[i].valueCount; j++)
					{
						walk_value(walk, values[j]);
					}
				}

				if (const auto names = walk.array(data[i].valueNames, data[i].valueNameCount, 7))
				{
					for (auto j = 0u; j < data[i].valueNameCount; j++)
					{
						walk.string(names[j].name);
					}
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
				walk_var_data(walk, node.data, node.dataCount);
				if (const auto strings = walk.array(node.strings, node.stringCount, 7))
				{
					for (auto j = 0u; j < node.stringCount; j++)
					{
						walk.string(strings[j].unknown8);
						walk.string(strings[j].unknown18);
					}
				}

				walk_nodes(walk, node.children, node.childCount);
			}
		}
	}

	template <typename Walk>
	void hw_config::walk(Walk walk, HwConfig& asset)
	{
		if (const auto groups = walk.array(asset.groups, asset.groupCount, 7))
		{
			for (auto i = 0u; i < asset.groupCount; i++)
			{
				auto& group = groups[i];
				walk.string(group.name);
				if (const auto vars = walk.array(group.vars, group.varCount, 7))
				{
					for (auto j = 0u; j < group.varCount; j++)
					{
						walk_var_data(walk, vars[j].data, vars[j].dataCount);
					}
				}
			}
		}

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
	void hw_config_var_group::walk(Walk walk, HwConfigVarGroup& asset)
	{
		if (const auto values = walk.array(asset.values, asset.valueCount, 7))
		{
			for (auto i = 0u; i < asset.valueCount; i++)
			{
				walk_value(walk, values[i]);
			}
		}
	}

	template <typename Walk>
	void hw_config_tiered_group::walk(Walk walk, HwConfigTieredGroup& asset)
	{
		walk.array(asset.values, asset.valueCount, 7);
	}

	template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
	template class walked_asset<hw_config_var_group, HwConfigVarGroup, ASSET_TYPE_HWCONFIGVARGROUP>;
	template class walked_asset<hw_config_tiered_group, HwConfigTieredGroup, ASSET_TYPE_HWCONFIGTIEREDGROUP>;
}
