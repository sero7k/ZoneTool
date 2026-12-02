#include <std_include.hpp>
#include "stterrain.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_surface_unknown(Walk& walk, StTerrainSurfaceUnknownD0& data)
		{
			walk_compressed_buffer(walk, data.buffer);
			walk.array(data.unknown30, data.unknown30Count, 1);
		}

		template <typename Walk>
		void walk_surface(Walk& walk, StTerrainSurface& surface)
		{
			if (const auto buffers = walk.array(surface.buffers, surface.bufferCount, 7))
			{
				for (auto i = 0u; i < surface.bufferCount; i++)
				{
					walk_compressed_buffer(walk, buffers[i]);
				}
			}

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(surface.highLODIndices, surface.highLODIndexCount, 3);
			walk.pop_stream();

			if (const auto cells = walk.array(surface.cellGrid.cells, surface.cellGrid.cellCount, 7))
			{
				for (auto i = 0u; i < surface.cellGrid.cellCount; i++)
				{
					walk.array(cells[i].entries, cells[i].xCount * cells[i].yCount, 3);
				}
			}

			if (const auto data = walk.array(surface.streamedData, surface.streamedDataCount, 7))
			{
				for (auto i = 0u; i < surface.streamedDataCount; i++)
				{
					walk_snd_asset_data(walk, data[i]);
				}
			}

			if (const auto layers = walk.array(surface.layerMaterials, surface.layerMaterialsCount, 7))
			{
				for (auto i = 0u; i < surface.layerMaterialsCount; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, layers[i].material);
					walk.asset(ASSET_TYPE_MATERIAL, layers[i].unknown8);
					walk.array(layers[i].unknown10, 8, 1);
					walk.array(layers[i].unknown18, 4, 1);
				}
			}

			if (const auto layers = walk.array(surface.clutterLayers, surface.clutterLayerCount, 7))
			{
				for (auto i = 0u; i < surface.clutterLayerCount; i++)
				{
					walk.push_stream(XFILE_BLOCK_VIRTUAL); // block 13 (0x3BBCC80)
					walk.array(layers[i].entries, layers[i].entryCount, 3);
					walk.pop_stream();
					walk_surface_unknown(walk, layers[i].unknown30);
				}
			}

			walk.array(surface.layerMaskMapIdxs, surface.layerMaskMapIdxsCount, 1);
			walk.asset(ASSET_TYPE_IMAGE, surface.heightMap);
			walk.asset(ASSET_TYPE_IMAGE, surface.cutoutMap);
		}

		template <typename Walk>
		void walk_materials(Walk& walk, StTerrainMaterials& materials)
		{
			if (const auto entries = walk.array(materials.entries, materials.entryCount, 7))
			{
				for (auto i = 0u; i < materials.entryCount; i++)
				{
					walk_snd_asset_data(walk, entries[i].data);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, materials.materials, materials.materialCount);
			walk.array(materials.unknown10, materials.materialCount, 1);
		}
	}

	template <typename Walk>
	void st_terrain::walk(Walk walk, StTerrain& asset)
	{
		if (const auto surfaces = walk.array(asset.surfaces, asset.surfaceCount, 7))
		{
			for (auto i = 0u; i < asset.surfaceCount; i++)
			{
				walk_surface(walk, surfaces[i]);
			}
		}

		walk.array(asset.maps, asset.mapsCount, 3);
		walk_materials(walk, asset.materials);

		if (const auto groups = walk.array(asset.imageGroups, asset.imageGroupCount, 7))
		{
			for (auto i = 0u; i < asset.imageGroupCount; i++)
			{
				if (const auto sets = walk.array(groups[i].sets, groups[i].setCount, 7))
				{
					for (auto j = 0u; j < groups[i].setCount; j++)
					{
						for (auto& image : sets[j].images)
						{
							walk.asset(ASSET_TYPE_IMAGE, image);
						}
					}
				}
				walk.asset(ASSET_TYPE_IMAGE, groups[i].image);
			}
		}

		walk.array(asset.unknown60, asset.unknown60Count, 3);
		walk.array(asset.unknown70, asset.unknown70Count, 3);
		walk.array(asset.unknown78, asset.unknown70Count, 3);
		walk_asset_array(walk, ASSET_TYPE_IMAGE, asset.flattenedImages, asset.flattenedImagesCount);
		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(asset.clutterSamplePoints.samplePoints, asset.clutterSamplePoints.sampleCount, 3);
		walk.pop_stream();

		if (const auto lightmaps = walk.array(asset.lightmaps, asset.lightmapCount, 7))
		{
			for (auto i = 0u; i < asset.lightmapCount; i++)
			{
				for (auto& image : lightmaps[i].images)
				{
					walk.asset(ASSET_TYPE_IMAGE, image);
				}
			}
		}

		walk.array(asset.unknownF0, asset.unknownF0Count, 3);
		walk_surface(walk, asset.unknown138);
		walk.array(asset.unknown2C8, asset.unknown2C8Count, 1);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown2D8);
	}

	template class walked_asset<st_terrain, StTerrain, ASSET_TYPE_ST_TERRAIN>;
}
