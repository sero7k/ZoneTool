#include <std_include.hpp>
#include "../converter.hpp"

namespace zonetool::jup::converter::t10::pathdata
{
	namespace
	{
		namespace target = zonetool::t10;

		target::pathlink_s* convert_links(const pathnode_constant_t& node, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::pathlink_s>(node.totalLinkCount);
			for (auto i = 0u; i < node.totalLinkCount; i++)
			{
				result[i].fDist = node.Links[i].fDist;
				result[i].nodeNum = node.Links[i].nodeNum;
			}

			return result;
		}

		target::pathnode_t* convert_nodes(const pathnode_t* nodes, const unsigned int count, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::pathnode_t>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& node = nodes[i].constant;
				auto& converted = result[i].constant;
				converted.spawnflags = node.spawnflags;
				converted.targetname = node.targetname;
				converted.script_linkName = node.script_linkName;
				converted.script_noteworthy = node.script_noteworthy;
				converted.target = node.target;
				converted.animscript = node.animscript;
				converted.interactable = node.interactable;
				std::memcpy(&converted.vLocalOrigin, &node.vLocalOrigin, sizeof(converted.vLocalOrigin));
				std::memcpy(&converted.angles, &node.angles, sizeof(converted.angles));
				converted.parent.name = node.parent.name;
				converted.minUseDistSq = node.minUseDistSq;
				converted.overlapNode[0] = node.overlapNode[0];
				converted.overlapNode[1] = node.overlapNode[1];
				converted.Links = convert_links(node, allocator);
				converted.totalLinkCount = node.totalLinkCount;
				converted.type = node.type;
			}

			return result;
		}

		target::pathnode_tree_t* convert_tree(const pathnode_tree_t* tree, utils::memory::allocator& allocator)
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::pathnode_tree_t>();
			result->axis = tree->axis;
			result->dist = tree->dist;
			if (tree->axis < 0)
			{
				result->u.s.nodeCount = tree->u.s.nodeCount;
				result->u.s.nodes = tree->u.s.nodes;
				return result;
			}

			for (auto i = 0; i < 2; i++)
			{
				result->u.child[i] = convert_tree(tree->u.child[i], allocator);
			}

			return result;
		}

		target::PathData* convert(const PathData* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::PathData>();
			result->name.value = asset->name.value;
			result->nodeCount = asset->nodeCount;
			result->nodes = convert_nodes(asset->nodes, asset->nodeCount, allocator);
			result->unknown18Count = asset->unknown18Count;
			result->unknown20 = convert_nodes(asset->unknown20, asset->unknown18Count, allocator);
			result->unknown28 = {asset->unknown28.first, asset->unknown28.count};
			result->unknown30 = {asset->unknown30.first, asset->unknown30.count};
			result->zoneNodes.first = asset->unknown18Count;
			result->parentIndexResolved = asset->parentIndexResolved;
			result->version = asset->version;
			result->nodeTree = convert_tree(asset->nodeTree, allocator);
			result->unknown68 = convert_tree(asset->unknown50, allocator);
			result->fixedNodeCount = asset->fixedNodeCount;
			result->maxDynamicSpawnedNodeCount = asset->maxDynamicSpawnedNodeCount;

			if (asset->dynamicNodeGroupCount)
			{
				result->dynamicNodeGroupCount = asset->dynamicNodeGroupCount;
				result->dynamicNodeGroups = allocator.allocate_array<target::PathDynamicNodeGroup>(asset->dynamicNodeGroupCount);
				for (auto i = 0; i < asset->dynamicNodeGroupCount; i++)
				{
					result->dynamicNodeGroups[i].nodeTree = convert_tree(asset->dynamicNodeGroups[i].nodeTree, allocator);
				}
			}

			return result;
		}
	}

	void dump(PathData* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::path_data::dump(converted);
		add_server_asset(target::type_to_string(target::ASSET_TYPE_PATHDATA), target::get_asset_name(target::ASSET_TYPE_PATHDATA, converted));
	}
}
