#include <std_include.hpp>
#include "stterrain.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_blob_array(Walk& walk, DataBlob*& field, const unsigned int count)
		{
			if (const auto blobs = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_terrain_blob(walk, blobs[i]);
				}
			}
		}

		template <typename Walk>
		void walk_keyed_blob(Walk& walk, DataBlob*& field)
		{
			if (const auto blob = walk.shared_array(field, 1, 7))
			{
				walk_terrain_blob(walk, *blob);
			}
		}

		template <typename Walk>
		void walk_surface(Walk& walk, StTerrainSurface& surface)
		{
			walk_blob_array(walk, surface.blobs0, surface.blob0Count);
			walk_blob_array(walk, surface.blobs1, surface.blob1Count);
			walk.array(surface.unknown18, surface.unknown18Count, 3);
			walk.array(surface.unknown20, surface.unknown20Count, 7);
			walk.array(surface.unknown30, surface.unknown30Count, 3);
			walk.array(surface.unknown38, surface.unknown38Count, 3);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(surface.highLODIndices, surface.highLODIndexCount, 3);
			walk.pop_stream();

			if (const auto layers = walk.array(surface.layerMaterials, surface.layerMaterialCount, 7))
			{
				for (auto i = 0u; i < surface.layerMaterialCount; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, layers[i].material);
					walk.shared_array(layers[i].unknown8, 10, 1);
				}
			}

			if (const auto materials = walk.array(surface.clutterMaterials, surface.clutterMaterialCount, 7))
			{
				for (auto i = 0u; i < surface.clutterMaterialCount; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, materials[i].material);
				}
			}

			walk.array(surface.unknown148, surface.unknown148Count, 1);
			walk.array(surface.unknown158, surface.unknown158Count, 1);
			walk.array(surface.unknown160, surface.unknown158Count, 1);
			walk.array(surface.unknown170, (surface.unknown170BitCount * 2 + 31) >> 5, 3);

			if (const auto entries = walk.array(surface.unknown178.entries, surface.unknown178.entryCount, 7))
			{
				for (auto i = 0u; i < surface.unknown178.entryCount; i++)
				{
					walk.array(entries[i].data, entries[i].count, 1);
				}
			}

			walk.array(surface.unknown188, surface.unknown188Count, 3);

			if (const auto layers = walk.shared_array(surface.clutterLayers, surface.clutterLayerCount, 7))
			{
				for (auto i = 0u; i < surface.clutterLayerCount; i++)
				{
					walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
					walk.shared_array(layers[i].entries, layers[i].entryCount, 3);
					walk.pop_stream();
					walk_terrain_blob(walk, layers[i].blob);
					walk.shared_array(layers[i].unknown60, layers[i].unknown60Count, 1);
				}
			}
		}

		template <typename Walk>
		void walk_material_entries(Walk& walk, StTerrainMaterialEntry*& field, const std::size_t count)
		{
			if (const auto entries = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk_resident_load_def(walk, entries[i].loadDef);
				}
			}
		}

		template <typename Walk>
		void walk_materials(Walk& walk, StTerrainMaterials& materials)
		{
			walk_material_entries(walk, materials.entries, materials.entryCount);

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, materials.materials, materials.materialCount);
			walk.array(materials.unknown10, materials.materialCount, 1);
		}
	}

	template <typename Walk>
	void st_terrain::walk(Walk walk, StTerrain& asset)
	{
		walk_surface(walk, asset.surface);
		walk_materials(walk, asset.materials);

		if (const auto groups = walk.array(asset.imageGroups, asset.imageGroupCount, 7))
		{
			for (auto i = 0u; i < asset.imageGroupCount; i++)
			{
				auto& group = groups[i];
				if (const auto sets = walk.array(group.sets, group.setCount, 7))
				{
					for (auto j = 0u; j < group.setCount; j++)
					{
						for (auto& blob : sets[j].blobs)
						{
							walk_keyed_blob(walk, blob);
						}
					}
				}

				for (auto& image : group.images)
				{
					walk.asset(ASSET_TYPE_IMAGE, image);
				}

				walk.asset(ASSET_TYPE_IMAGE, group.image);
			}
		}

		walk.array(asset.unknown1E8, asset.unknown1E8Count, 1);
		walk.array(asset.unknown1F8, asset.unknown1F8Count, 7);
		walk_material_entries(walk, asset.unknown208.entries, asset.unknown208.count);
		walk_shared_asset_array(walk, ASSET_TYPE_MATERIAL, asset.decalMaterials, asset.decalMaterialCount);

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(asset.unknown228, asset.decalMaterialCount, 15);
		walk.array(asset.unknown230, asset.decalMaterialCount, 3);
		walk.pop_stream();

		walk_shared_asset_array(walk, ASSET_TYPE_DECAL_VOLUME_MASK, asset.decalMasks, asset.decalMaskCount);

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(asset.unknown248, asset.decalMaskCount, 7);
		walk.array(asset.unknown250, asset.decalMaskCount, 3);
		walk.pop_stream();

		walk_shared_asset_array(walk, ASSET_TYPE_IMAGE, asset.flattenedImages, asset.flattenedImagesCount);

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.shared_array(asset.clutterSamplePoints.samplePoints, asset.clutterSamplePoints.sampleCount, 3);
		walk.pop_stream();

		if (const auto records = walk.array(asset.unknown2C8, asset.unknown2C8Count, 7))
		{
			for (std::uint64_t i = 0; i < asset.unknown2C8Count; i++)
			{
				walk.array(records[i].unknown20, records[i].unknown20Count, 3);
			}
		}

		walk.array(asset.unknown2D8, asset.unknown2D8Count, 3);
		walk.array(asset.unknown350, asset.unknown350Count, 3);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown358);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown378);
	}

	template class walked_asset<st_terrain, StTerrain, ASSET_TYPE_ST_TERRAIN>;
}
