#include <std_include.hpp>
#include "pathdata.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk>
		void walk_node_tree_array(Walk walk, pathnode_tree_t*& field, std::size_t count);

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
				walk_node_tree_array(walk, child, 1);
			}
		}

		template <typename Walk>
		void walk_node_tree_array(Walk walk, pathnode_tree_t*& field, const std::size_t count)
		{
			if (const auto trees = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk_node_tree_children(walk, trees[i]);
				}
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
			walk.array(asset.pathVis, asset.visBytes, 0);
			walk_node_tree_array(walk, asset.nodeTree, asset.nodeTreeCount);
			walk_node_tree_array(walk, asset.unknown60, asset.unknown58Count);

			if (const auto groups = walk.array(asset.dynamicNodeGroups, asset.dynamicNodeGroupCount, 7))
			{
				for (auto i = 0; i < asset.dynamicNodeGroupCount; i++)
				{
					walk_node_tree_array(walk, groups[i].nodeTree, groups[i].nodeTreeCount);
				}
			}

			walk.array(asset.unknown80, asset.unknown7CSize, 0);
			walk.array(asset.unknown90, asset.unknown88Size, 0);
			walk.array(asset.unknownA0, asset.unknown9CCount, 1);
			walk.array(asset.unknownB8, asset.unknownB0Size, 0);
			walk.array(asset.unknownC8, asset.unknownD0Count, 3);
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
		void walk_markup_tree_node(Walk& walk, AIMarkupTreeNode& node)
		{
			if (const auto children = walk.array(node.children, 4, 7))
			{
				for (auto i = 0; i < 4; i++)
				{
					if (const auto child = walk.array(children[i], 1, 7))
					{
						walk_markup_tree_node(walk, *child);
					}
				}
			}
		}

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
		void walk_markup_nodes(Walk& walk, AIMarkupNode*& field, const int count)
		{
			if (const auto nodes = walk.array(field, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					auto& node = nodes[i];
					walk.script_string(node.name);
					walk.array(node.unknown28, node.unknown28Count, 3);
					walk.script_string(node.unknown34);
					walk.script_string(node.unknown38);
					walk.script_string(node.unknown44);
					walk.script_string(node.unknown48);
				}
			}
		}
	}

	template <typename Walk>
	void ai_markup::walk(Walk walk, AIMarkup& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0; i < asset.entryCount; i++)
			{
				auto& entry = entries[i];
				walk.script_string(entry.name);
				walk.script_strings(entry.unknown20, entry.unknown20Count);
				walk.script_strings(entry.unknown30, entry.unknown30Count);
				walk.script_strings(entry.unknown40, entry.unknown40Count);
				walk.asset(ASSET_TYPE_AI_INTERACTION, entry.interaction);
			}
		}

		walk.array(asset.tree.items, asset.tree.itemCount * 0x10, 3);
		walk_markup_tree_node(walk, asset.tree.root);

		if (const auto volumes = walk.array(asset.volumes, asset.volumeCount, 7))
		{
			for (auto i = 0; i < asset.volumeCount; i++)
			{
				walk_markup_shapes(walk, volumes[i].shapes, volumes[i].shapeCount);
				walk.script_strings(volumes[i].strings, volumes[i].stringCount);
			}
		}

		walk.array(asset.unknown68, asset.unknown68Count, 1);
		walk.array(asset.unknown78, asset.unknown78Count, 1);
		walk.array(asset.unknown88, asset.unknown88Count, 1);

		if (const auto points = walk.array(asset.points, asset.pointCount, 3))
		{
			for (auto i = 0; i < asset.pointCount; i++)
			{
				walk.script_string(points[i].name);
			}
		}

		if (const auto paths = walk.array(asset.paths, asset.pathCount, 7))
		{
			for (auto i = 0; i < asset.pathCount; i++)
			{
				auto& path = paths[i];
				walk_markup_shapes(walk, path.shapes, path.shapeCount);
				walk_markup_nodes(walk, path.nodes, path.nodeCount);
				walk.script_string(path.unknown40);
				walk.script_string(path.unknown44);
				if (const auto path_points = walk.array(path.points, path.pointCount, 7))
				{
					for (auto j = 0; j < path.pointCount; j++)
					{
						walk.array(path_points[j].values, path_points[j].valueCount, 3);
						walk.script_string(path_points[j].name);
					}
				}
				walk.array(path.unknown58, path.unknown58Count, 3);
			}
		}

		walk_markup_nodes(walk, asset.nodes, asset.nodeCount);
	}

	template class walked_asset<path_data, PathData, ASSET_TYPE_PATHDATA>;
	template class walked_asset<ai_markup, AIMarkup, ASSET_TYPE_AIMARKUP>;
}
