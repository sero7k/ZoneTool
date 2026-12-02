#include <std_include.hpp>
#include "stterrain.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk>
		void walk_cell_mesh(Walk& walk, StTerrainCellMesh& mesh)
		{
			const auto vertex_size = mesh.flags & ST_MESH_GPU_GENERATE ? 4 : 8;
			const auto layer_mask_size = mesh.flags & ST_MESH_LAYER_MASK ? 4 * (mesh.triCount - mesh.cutoutTriCount) : 0;

			walk.push_stream(XFILE_BLOCK_TEMP_PRELOAD);
			walk.array(mesh.vertexData, vertex_size * mesh.vertexCount, 0);
			walk.keep_temp(mesh.vertexData, vertex_size * mesh.vertexCount);
			walk.array(mesh.layerMaskData, layer_mask_size, 0);
			walk.keep_temp(mesh.layerMaskData, layer_mask_size);
			walk.array(mesh.indices, 3 * mesh.triCount, 3);
			walk.keep_temp(mesh.indices, 3 * mesh.triCount);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_cell_grid(Walk& walk, StTerrainCellGrid& grid)
		{
			if (const auto cells = walk.array(grid.cells, grid.cellCount, 7))
			{
				for (auto i = 0u; i < grid.cellCount; i++)
				{
					const auto count = cells[i].xCount * cells[i].yCount;
					if (const auto entries = walk.array(cells[i].entries, count, 7))
					{
						for (auto j = 0u; j < count; j++)
						{
							walk_cell_mesh(walk, entries[j].mesh);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_surface(Walk& walk, StTerrainSurface& surface)
		{
			walk.push_stream(XFILE_BLOCK_TEMP_PRELOAD);
			walk.array(surface.highLODIndices, surface.highLODIndexCount, 3);
			walk.keep_temp(surface.highLODIndices, surface.highLODIndexCount);
			walk.pop_stream();

			walk_cell_grid(walk, surface.cellGrid);

			if (const auto layers = walk.array(surface.layerMaterials, surface.layerMaterialsCount, 7))
			{
				for (auto i = 0u; i < surface.layerMaterialsCount; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, layers[i].material);
					walk.asset(ASSET_TYPE_MATERIAL, layers[i].unknown8);
					walk.array(layers[i].unknown10, 6, 1);
					walk.array(layers[i].unknown18, 4, 1);
				}
			}

			walk.array(surface.clutterLayers, surface.clutterLayerCount, 3);

			walk_compressed_buffer(walk, surface.unknownD0.buffer);
			walk.array(surface.unknownD0.unknown40, surface.unknownD0.unknown40Count, 1);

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

		walk_asset_array(walk, ASSET_TYPE_IMAGE, asset.flattenedImages, asset.flattenedImagesCount);
		walk.push_stream(XFILE_BLOCK_TEMP_PRELOAD);
		walk.aliased_array(asset.clutterSamplePoints.samplePoints, asset.clutterSamplePoints.sampleCount, 3);
		walk.keep_temp(asset.clutterSamplePoints.samplePoints, asset.clutterSamplePoints.sampleCount);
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

		walk.array(asset.unknownB0, asset.unknownB0Count, 3);
		walk.array(asset.unknown108, asset.unknown108Count, 1);
	}

	template class walked_asset<st_terrain, StTerrain, ASSET_TYPE_ST_TERRAIN>;
}
