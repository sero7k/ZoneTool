#include <std_include.hpp>
#include "glassworld.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void glass_world::walk(Walk walk, GlassWorld& asset)
	{
		if (const auto data = walk.array(asset.g_glassData, 1, 7))
		{
			walk.array(data->glassPieces, data->pieceCount, 3);

			if (const auto names = walk.array(data->glassNames, data->glassNameCount, 7))
			{
				for (auto i = 0u; i < data->glassNameCount; i++)
				{
					walk.string(names[i].nameStr);
					walk.script_string(names[i].name);
					walk.array(names[i].pieceIndices, names[i].pieceCount, 1);
				}
			}

			walk_spatial_tree(walk, data->spatialTree);
		}
	}

	template class walked_asset<glass_world, GlassWorld, ASSET_TYPE_GLASSWORLD>;
}
