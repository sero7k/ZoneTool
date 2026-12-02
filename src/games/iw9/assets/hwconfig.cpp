#include <std_include.hpp>
#include "hwconfig.hpp"

namespace zonetool::iw9
{
	namespace
	{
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
				if (const auto strings = walk.array(data[i].valueStrings, data[i].valueStringCount, 7))
				{
					for (auto j = 0u; j < data[i].valueStringCount; j++)
					{
						walk.string(strings[j].unknown10);
						walk.string(strings[j].unknown18);
						walk.string(strings[j].unknown20);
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

	template class walked_asset<hw_config, HwConfig, ASSET_TYPE_HWCONFIG>;
	template class walked_asset<hw_configurator_info, HwConfiguratorInfo, ASSET_TYPE_HWCONFIGURATORINFO>;
}
