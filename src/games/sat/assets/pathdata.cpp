#include <std_include.hpp>
#include "pathdata.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_node_tree(Walk walk, pathnode_tree_t*& field);

		template <typename Walk>
		void walk_node_tree_children(Walk walk, pathnode_tree_t& tree)
		{
			if (tree.axis < 0)
			{
				walk.array(tree.u.s.nodes, tree.u.s.nodeCount, 3);
				return;
			}

			for (auto& child : tree.u.child)
			{
				walk_node_tree(walk, child);
			}
		}

		template <typename Walk>
		void walk_node_tree(Walk walk, pathnode_tree_t*& field)
		{
			if (const auto tree = walk.array(field, 1, 7))
			{
				walk_node_tree_children(walk, *tree);
			}
		}

		template <typename Walk>
		void walk_node(Walk walk, pathnode_constant_t& node)
		{
			walk.script_string(node.targetname);
			walk.script_string(node.script_linkName);
			walk.script_string(node.script_noteworthy);
			walk.script_string(node.target);
			walk.script_string(node.animscript);
			walk.script_string(node.interactable);
			walk.script_string(node.parent.name);
			walk.array(node.Links, node.totalLinkCount, 3);
		}

		template <typename Walk>
		void walk_nodes(Walk walk, pathnode_t*& field, const unsigned int count)
		{
			if (const auto nodes = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_node(walk, nodes[i].constant);
				}
			}
		}

		template <typename Walk>
		void walk_path_data(Walk walk, PathData& asset)
		{
			walk_nodes(walk, asset.nodes, asset.nodeCount);
			walk_nodes(walk, asset.unknown20, asset.unknown18Count);

			if (const auto pairs = walk.array(asset.unknown40, asset.unknown40Count, 3))
			{
				for (auto i = 0u; i < asset.unknown40Count; i++)
				{
					walk.script_string(pairs[i].unknown0);
					walk.script_string(pairs[i].unknown4);
				}
			}

			if (const auto lists = walk.array(asset.unknown50, asset.unknown50Count, 7))
			{
				for (auto i = 0u; i < asset.unknown50Count; i++)
				{
					walk.array(lists[i].nodes, lists[i].nodeCount, 3);
				}
			}

			walk_node_tree(walk, asset.nodeTree);
			walk_node_tree(walk, asset.unknown68);

			if (const auto groups = walk.array(asset.dynamicNodeGroups, asset.dynamicNodeGroupCount, 7))
			{
				for (auto i = 0; i < asset.dynamicNodeGroupCount; i++)
				{
					walk_node_tree(walk, groups[i].nodeTree);
				}
			}

			walk.array(asset.unknown90, asset.unknown90Count, 3);

			if (const auto lists = walk.array(asset.unknownA0, asset.unknownA0Count, 7))
			{
				for (auto i = 0; i < asset.unknownA0Count; i++)
				{
					walk.array(lists[i].nodes, lists[i].nodeCount, 3);
				}
			}
		}
	}

	template <typename Walk>
	void path_data::walk(Walk walk, PathData& asset)
	{
		walk_path_data(walk, asset);
	}

	namespace
	{
		template <typename Walk>
		void walk_markup_shapes(Walk& walk, AIMarkupVolumeShape*& field, const int count)
		{
			if (const auto shapes = walk.array(field, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					walk.array(shapes[i].points, shapes[i].pointCount * 0x10, 3);
				}
			}
		}

		template <typename Walk>
		void walk_markup_nodes(Walk& walk, AIMarkupNode*& field, const unsigned int count)
		{
			if (const auto nodes = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					auto& node = nodes[i];
					walk.array(node.unknown0, node.unknown0Count, 7);
					walk.array(node.unknown8, node.unknown8Count, 3);
					for (auto* name : {&node.unknown34, &node.unknown38, &node.unknown50, &node.unknown54, &node.unknown58,
						&node.unknown8C, &node.unknown90, &node.unknown94, &node.unknown98, &node.unknown9C,
						&node.unknownA0, &node.unknownA4, &node.unknownA8, &node.unknownB0})
					{
						walk.script_string(*name);
					}
				}
			}
		}
	}

	template <typename Walk>
	void ai_markup::walk(Walk walk, AIMarkup& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				auto& entry = entries[i];
				walk.script_string(entry.name);
				walk.script_string(entry.unknown4C);
				walk.script_strings(entry.unknown0, entry.unknown0Count);
				walk.script_strings(entry.unknown8, entry.unknown8Count);
				walk.script_strings(entry.unknown10, entry.unknown10Count);
				walk.script_strings(entry.unknown18, entry.unknown18Count);
				walk.script_strings(entry.unknown20, entry.unknown20Count);
				walk.asset(ASSET_TYPE_AI_INTERACTION, entry.interaction);
			}
		}

		walk_spatial_tree(walk, asset.tree);

		if (const auto volumes = walk.array(asset.volumes, asset.volumeCount, 7))
		{
			for (auto i = 0u; i < asset.volumeCount; i++)
			{
				walk_markup_shapes(walk, volumes[i].shapes, volumes[i].shapeCount);
				walk.script_strings(volumes[i].strings, volumes[i].stringCount);
			}
		}

		walk.array(asset.unknown20, asset.unknown20Count, 1);
		walk.array(asset.unknown28, asset.unknown28Count, 1);
		walk.array(asset.unknown30, asset.unknown30Count, 1);

		if (const auto points = walk.array(asset.points, asset.pointCount, 3))
		{
			for (auto i = 0u; i < asset.pointCount; i++)
			{
				walk.script_string(points[i].name);
				walk.script_string(points[i].unknown54);
			}
		}

		if (const auto groups = walk.array(asset.groups, asset.groupCount, 7))
		{
			for (auto i = 0u; i < asset.groupCount; i++)
			{
				walk.array(groups[i].values, groups[i].valueCount, 7);
			}
		}

		walk_markup_nodes(walk, asset.nodes, asset.nodeCount);
		walk_markup_nodes(walk, asset.unknown50, asset.unknown50Count);

		if (const auto paths = walk.array(asset.paths, asset.pathCount, 7))
		{
			for (auto i = 0u; i < asset.pathCount; i++)
			{
				auto& path = paths[i];
				walk_markup_shapes(walk, path.shapes, path.shapeCount);
				walk.shared_array(path.unknown10, path.unknown10Count, 3);
				walk.script_string(path.unknown48);
				walk.script_string(path.unknown4C);
				walk.script_string(path.unknown50);
				walk.shared_array(path.unknown18, path.unknown18Count, 3);
				walk.shared_array(path.unknown20, path.unknown20Count, 3);
				walk.array(path.unknown68, path.unknown68Count, 7);
			}
		}

		walk.array(asset.unknown60, asset.unknown60Count, 3);
		walk.array(asset.unknown68, asset.unknown68Count, 3);
	}

	template class walked_asset<path_data, PathData, ASSET_TYPE_PATHDATA>;
	template class walked_asset<ai_markup, AIMarkup, ASSET_TYPE_AIMARKUP>;
}
