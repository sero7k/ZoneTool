#include <std_include.hpp>
#include "socullingocclusion.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_meshes(Walk& walk, SOcullingOcclusionMesh*& field, const std::uint64_t count)
		{
			if (const auto meshes = walk.array(field, count, 7))
			{
				for (auto i = 0ull; i < count; i++)
				{
					walk.array(meshes[i].unknown0, meshes[i].unknown0Count * 0xC, 3);
					walk.array(meshes[i].unknown8, meshes[i].unknown8Count * 3, 1);
					walk.array(meshes[i].unknown10, meshes[i].unknown10Count, 3);
				}
			}
		}
	}

	template <typename Walk>
	void so_culling_occlusion::walk(Walk walk, SOcullingOcclusion& asset)
	{
		walk_meshes(walk, asset.unknown28, asset.unknown28Count);
		walk.shared_array(asset.tree.tree, asset.tree.treeSize, 63);
		walk.array(asset.tree.alwaysList, asset.tree.alwaysListLength, 3);
		walk_meshes(walk, asset.unknown50, asset.unknown50Count);
		walk.array(asset.unknown60, asset.unknown60Count, 3);
	}

	template class walked_asset<so_culling_occlusion, SOcullingOcclusion, ASSET_TYPE_SOCULLINGOCCLUSION>;
}
