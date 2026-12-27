#include <std_include.hpp>
#include "pathdata.hpp"

namespace zonetool::t10::converter::sat::pathdata
{
	namespace
	{
		target::pathnode_t* convert_nodes(const PathData* asset, utils::memory::allocator& allocator)
		{
			if (!asset->nodes || !asset->nodeCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::pathnode_t>(asset->nodeCount);
			std::copy_n(same_layout<target::pathnode_t>(asset->nodes), asset->nodeCount, result);
			for (auto i = 0u; i < std::min(asset->fixedNodeCount, asset->nodeCount); i++)
			{
				result[i].constant.unknown5C[2] = 1;
			}

			return result;
		}
	}

	void dump(PathData* asset)
	{
		utils::memory::allocator allocator;
		target::PathData converted{};
		copy_field(converted.name, asset->name);
		converted.nodeCount = asset->nodeCount;
		converted.unknownC = asset->unknownC;
		converted.nodes = convert_nodes(asset, allocator);
		converted.unknown18Count = asset->unknown18Count;
		converted.unknown1C = asset->unknown1C;
		converted.unknown20 = same_layout<target::pathnode_t>(asset->unknown20);
		copy_field(converted.unknown28, asset->unknown28);
		copy_field(converted.unknown30, asset->unknown30);
		copy_field(converted.zoneNodes, asset->zoneNodes);
		converted.unknown40 = same_layout<target::PathScriptStringPair>(asset->unknown40);
		converted.unknown40Count = asset->unknown40Count;
		converted.unknown4C = asset->unknown4C;
		converted.unknown50 = same_layout<target::PathNodeList>(asset->unknown50);
		converted.unknown50Count = asset->unknown50Count;
		converted.unknown5C = asset->unknown5C;
		converted.parentIndexResolved = asset->parentIndexResolved;
		converted.version = 1;
		converted.nodeTree = same_layout<target::pathnode_tree_t>(asset->nodeTree);
		converted.unknown68 = same_layout<target::pathnode_tree_t>(asset->unknown68);
		converted.dynamicNodeGroupCount = asset->dynamicNodeGroupCount;
		converted.unknown74 = asset->unknown74;
		converted.dynamicNodeGroups = same_layout<target::PathDynamicNodeGroup>(asset->dynamicNodeGroups);
		converted.fixedNodeCount = asset->fixedNodeCount;
		converted.maxDynamicSpawnedNodeCount = asset->maxDynamicSpawnedNodeCount;
		converted.unknown88 = asset->unknown88;
		converted.unknown8C = asset->unknown8C;
		converted.unknown90 = asset->unknown90;
		converted.unknown90Count = asset->unknown90Count;
		converted.unknown9C = asset->unknown9C;
		dump_target<target::path_data>(target::ASSET_TYPE_PATHDATA, &converted);
	}
}
