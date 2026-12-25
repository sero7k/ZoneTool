#include <std_include.hpp>
#include "comworld.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_primary_lights(Walk& walk, ComPrimaryLight*& field, const unsigned int count)
		{
			if (const auto lights = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(lights[i].unknown0, 0x48, 3);
					walk.asset(ASSET_TYPE_LIGHT_DEF, lights[i].def);
					walk.asset(ASSET_TYPE_GOBO, lights[i].gobo);
					walk.array(lights[i].unknown18, 0x40, 3);
					walk.asset(ASSET_TYPE_MOVIE, lights[i].movie);
					if (const auto curves = walk.array(lights[i].unknown108, 1, 7))
					{
						walk.asset(ASSET_TYPE_CURVE, curves->unknown0);
						walk.asset(ASSET_TYPE_CURVE, curves->unknown10);
						walk.asset(ASSET_TYPE_CURVE, curves->unknown20);
					}
				}
			}
		}

		template <typename Walk>
		void walk_light_meshes(Walk& walk, ComLightMeshes& meshes)
		{
			walk.array(meshes.frustumIndexOffsets, meshes.lightCount, 3);
			walk.array(meshes.frustumVertexOffsets, meshes.lightCount, 3);
			walk.array(meshes.frustumIndexCounts, meshes.lightCount, 1);
			walk.array(meshes.frustumVertexCounts, meshes.lightCount, 1);
			walk.array(meshes.frustumBounds, meshes.lightCount, 3);
			walk.array(meshes.volumeIndexOffsets, meshes.lightCount, 3);
			walk.array(meshes.volumeVertexOffsets, meshes.lightCount, 3);
			walk.array(meshes.volumeIndexCounts, meshes.lightCount, 1);
			walk.array(meshes.volumeVertexCounts, meshes.lightCount, 1);
			walk.array(meshes.volumeBounds, meshes.lightCount, 3);
			walk.array(meshes.indices, meshes.indexCount, 1);
			walk.array(meshes.vertices, meshes.vertexCount, 7);
		}

		template <typename Walk>
		void walk_com_world_data(Walk& walk, ComWorldData& data)
		{
			walk_resident_load_def(walk, data.unknown20);

			walk_load_def_set(walk, data.unknown30);
			walk_primary_lights(walk, data.primaryLights, data.primaryLightCount);
			if (const auto frustums = walk.array(data.lightViewFrustums, data.primaryLightCount, 7))
			{
				for (auto i = 0u; i < data.primaryLightCount; i++)
				{
					walk.array(frustums[i].planes, frustums[i].planeCount, 3);
					walk.array(frustums[i].indices, frustums[i].indexCount, 0);
					walk.array(frustums[i].vertices, frustums[i].vertexCount, 3);
				}
			}

			walk_light_meshes(walk, data.lightMeshes);
			walk_primary_lights(walk, data.unknownE0, data.primaryLightCount);
			walk.array(data.primaryLightIndices, data.primaryLightCount, 1);
			walk.array(data.lightTreeBits, 2 * ((data.totalPrimaryLightCount + 31) >> 5), 3);
			walk.array(data.transientTable, data.transientTableSize, 1);
			walk.string(data.unknown130);
			walk.array(data.unknown138.unknown8, data.unknown138.unknown8Count * 0x14, 3);
			walk.array(data.unknown138.unknown18, data.unknown138.unknown18Count, 1);
			walk.array(data.unknown158.unknown8, data.unknown158.count, 3);
			walk.array(data.unknown158.unknown10, data.unknown158.count, 1);
			walk.array(data.unknown170.unknown8, data.unknown170.count, 3);
			walk.array(data.unknown170.unknown10, data.unknown170.count, 1);
			walk.array(data.unknown190, data.unknown190Count, 1);
			if (const auto names = walk.array(data.umbraGateNames, data.numUmbraGates, 7))
			{
				for (auto i = 0u; i < data.numUmbraGates; i++)
				{
					walk.string(names[i]);
				}
			}

			walk.array(data.glassPieceBits, data.glassPieceWordCount, 3);
		}

		template <typename Walk>
		void walk_com_world(Walk walk, ComWorld& asset)
		{
			if (const auto data = walk.array(asset.data, 1, 7))
			{
				walk_com_world_data(walk, *data);
			}
		}

		template <typename Walk>
		void walk_vhm_data(Walk walk, VHMData& asset)
		{
			if (const auto tiles = walk.array(asset.tiles, asset.tileCount, 7))
			{
				for (auto i = 0u; i < asset.tileCount; i++)
				{
					auto& tile = tiles[i];
					if (const auto blobs = walk.array(tile.blobs, tile.blobCount, 7))
					{
						for (auto j = 0u; j < tile.blobCount; j++)
						{
							if (const auto blob = walk.shared_array(blobs[j], 1, 7))
							{
								walk_data_blob(walk, *blob);
							}
						}
					}

					if (const auto blob = walk.shared_array(tile.unknown20, 1, 7))
					{
						walk_data_blob(walk, *blob);
					}

					walk.array(tile.unknown28, tile.blobCount, 1);
					walk.array(tile.unknown30, tile.blobCount, 1);
				}
			}
		}
	}

	template <typename Walk>
	void com_world::walk(Walk walk, ComWorld& asset)
	{
		walk_com_world(walk, asset);
	}

	template <typename Walk>
	void vhm_data::walk(Walk walk, VHMData& asset)
	{
		walk_vhm_data(walk, asset);
	}

	template class walked_asset<com_world, ComWorld, ASSET_TYPE_COMWORLD>;
	template class walked_asset<vhm_data, VHMData, ASSET_TYPE_VHMDATA>;
}
