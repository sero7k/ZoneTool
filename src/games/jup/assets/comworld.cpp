#include <std_include.hpp>
#include "comworld.hpp"

namespace zonetool::jup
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
					walk.asset(ASSET_TYPE_LIGHT_DEF, lights[i].def);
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
		void walk_com_world(Walk walk, ComWorld& asset)
		{
			walk_snd_asset_data(walk, asset.unknown30);
			walk_snd_stream_assets(walk, asset.unknown40);
			walk_primary_lights(walk, asset.primaryLights, asset.primaryLightCount);
			if (const auto frustums = walk.array(asset.lightViewFrustums, asset.primaryLightCount, 7))
			{
				for (auto i = 0u; i < asset.primaryLightCount; i++)
				{
					walk.array(frustums[i].planes, frustums[i].planeCount, 3);
					walk.array(frustums[i].indices, frustums[i].indexCount, 0);
					walk.array(frustums[i].vertices, frustums[i].vertexCount, 3);
				}
			}

			walk_light_meshes(walk, asset.lightMeshes);
			walk_primary_lights(walk, asset.unknownF0, asset.primaryLightCount);
			walk.array(asset.primaryLightIndices, asset.primaryLightCount, 1);
			walk.array(asset.lightTreeBits, (asset.totalPrimaryLightCount + 31) >> 5, 3);
			walk.array(asset.transientTable, asset.transientTableSize, 1);
			walk.string(asset.changeListInfo.userName);
			walk.string(asset.unknown148);
			walk.array(asset.unknown150.unknown8, asset.unknown150.count, 3);
			walk.array(asset.unknown150.unknown10, asset.unknown150.count, 1);
			walk.array(asset.unknown168.unknown8, asset.unknown168.count, 3);
			walk.array(asset.unknown168.unknown10, asset.unknown168.count, 1);
			walk.array(asset.unknown180.unknown8, asset.unknown180.unknown0Count, 3);
			if (const auto entries = walk.array(asset.unknown180.entries, asset.unknown180.entryCount, 7))
			{
				for (auto i = 0u; i < asset.unknown180.entryCount; i++)
				{
					walk.script_string(entries[i].name);
					walk.array(entries[i].data, entries[i].dataCount * 0xC, 1);
				}
			}
			if (const auto names = walk.array(asset.umbraGateNames, asset.numUmbraGates, 7))
			{
				for (auto i = 0u; i < asset.numUmbraGates; i++)
				{
					walk.string(names[i]);
				}
			}
		}

		template <typename Walk>
		void walk_vhm_data(Walk walk, VHMData& asset)
		{
			auto& layer = asset.layer;
			if (const auto tiles = walk.array(layer.tiles, layer.tileCount, 7))
			{
				for (auto i = 0u; i < layer.tileCount; i++)
				{
					const auto count = tiles[i].size * tiles[i].size;
					if (const auto data = walk.array(tiles[i].data, count, 7))
					{
						for (auto j = 0u; j < count; j++)
						{
							walk_snd_asset_data(walk, data[j]);
						}
					}
				}
			}

			walk.array(layer.unknown28, layer.unknown28Count, 1);
			walk.array(layer.unknown30, layer.unknown28Count, 1);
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
