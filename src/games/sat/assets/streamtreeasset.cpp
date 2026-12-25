#include <std_include.hpp>
#include "streamtreeasset.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_tree(Walk& walk, StreamTree& tree)
		{
			if (const auto nodes = walk.array(tree.nodes, tree.nodeCount, 7))
			{
				for (auto i = 0u; i < tree.nodeCount; i++)
				{
					walk_resident_load_def(walk, nodes[i].volumes);
					walk.array(nodes[i].infos, nodes[i].mtlInfoCount + nodes[i].imgInfoCount, 3);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, tree.materials, tree.materialCount);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, tree.images, tree.imageCount);
			walk_resident_load_def(walk, tree.largeMtlGroup.volumes);
			walk.array(tree.largeMtlGroup.infos, tree.largeMtlGroup.mtlInfoCount + tree.largeMtlGroup.imgInfoCount, 3);
		}

		template <typename Walk>
		void walk_grid(Walk& walk, StreamTreeGrid& grid)
		{
			if (const auto cells = walk.array(grid.cells, grid.cellCount, 7))
			{
				for (auto i = 0u; i < grid.cellCount; i++)
				{
					walk_resident_load_def(walk, cells[i]);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, grid.materials, grid.materialCount);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, grid.images, grid.imageCount);
			walk_asset_array(walk, ASSET_TYPE_XMODEL, grid.xmodels, grid.xmodelCount);
			walk.array(grid.smodelCollectionIndices, grid.smodelCollectionIndexCount, 3);
		}
	}

	template <typename Walk>
	void stream_tree_asset::walk(Walk walk, StreamTreeAsset& asset)
	{
		walk_tree(walk, asset.tree);

		for (auto& grid : asset.grids)
		{
			walk_grid(walk, grid);
		}
	}

	template class walked_asset<stream_tree_asset, StreamTreeAsset, ASSET_TYPE_STREAMTREEASSET>;
}
