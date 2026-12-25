#include <std_include.hpp>
#include "gfxworldtransientzone.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_raw_images(Walk& walk, GfxImageRaw* images, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				walk.push_stream(XFILE_BLOCK_PHYSICAL);
				walk.array(images[i].pixels, images[i].desc.totalSize, 255);
				walk.pop_stream();
			}
		}

		template <typename Walk>
		void walk_draw_verts(Walk& walk, GfxTransientDrawVerts& verts)
		{
			walk.push_stream(XFILE_BLOCK_UNKNOWN_7);
			walk.array(verts.posData, (verts.posDataSize + 3) & ~3u, 3);
			walk.array(verts.indices, (verts.indexCount + 1) & ~1u, 3);
			walk.array(verts.unknown28, verts.unknown28Count * 0x20, 3);
			walk.array(verts.unknown30, verts.unknown30Size, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_probe_tile(Walk& walk, GfxLightGridProbeTile& tile)
		{
			walk.array(tile.unknown8, tile.unknown8Count * 0x24, 3);
			walk.array(tile.unknown18, tile.unknown18Count, 1);
			walk_data_blob(walk, tile.blob);
		}

		template <typename Walk>
		void walk_probe_layer(Walk& walk, GfxLightGridProbeLayer& layer)
		{
			walk.array(layer.unknown8, layer.unknown8Count * 0x24, 3);
			walk.array(layer.unknown18, layer.unknown18Count, 1);
			walk_data_blob(walk, layer.blob);
		}

		template <typename Walk>
		void walk_probe_layer_set(Walk& walk, GfxLightGridProbeLayerSet& set)
		{
			if (const auto layers = walk.array(set.layers, set.layerCount, 7))
			{
				for (auto i = 0u; i < set.layerCount; i++)
				{
					walk_probe_layer(walk, layers[i]);
				}
			}

			walk_probe_layer(walk, set.layer);
		}

		template <typename Walk>
		void walk_probe_tile_sets(Walk& walk, GfxLightGridProbeTileSetList& list)
		{
			if (const auto sets = walk.array(list.sets, list.setCount, 7))
			{
				for (auto i = 0u; i < list.setCount; i++)
				{
					if (const auto tiles = walk.array(sets[i].tiles, sets[i].tileCount, 7))
					{
						for (auto j = 0u; j < sets[i].tileCount; j++)
						{
							walk_probe_tile(walk, tiles[j]);
						}
					}

					walk_probe_tile(walk, sets[i].tile);
				}
			}
		}

		template <typename Walk>
		void walk_light_grid_volume(Walk& walk, GfxLightGridVolume& volume)
		{
			if (const auto lists = walk.array(volume.tileSets, 2, 7))
			{
				walk_probe_tile_sets(walk, lists[0]);
				walk_probe_tile_sets(walk, lists[1]);
			}

			if (const auto sets = walk.array(volume.layerSets, 2, 7))
			{
				walk_probe_layer_set(walk, sets[0]);
				walk_probe_layer_set(walk, sets[1]);
			}
		}

		template <typename Walk>
		void walk_light_grid_chunks(Walk& walk, GfxLightGridChunkList& list)
		{
			if (const auto chunks = walk.array(list.chunks, list.chunkCount, 7))
			{
				for (auto i = 0u; i < list.chunkCount; i++)
				{
					if (const auto chunk = walk.array(chunks[i], 1, 7))
					{
						walk_data_blob(walk, chunk->blob);
						if (const auto blobs = walk.array(chunk->blobs, chunk->blobCount, 7))
						{
							for (auto j = 0u; j < chunk->blobCount; j++)
							{
								walk_data_blob(walk, blobs[j]);
							}
						}

						walk.array(chunk->unknown30, chunk->blobCount, 3);
						if (const auto layers = walk.array(chunk->layers, 1, 7))
						{
							walk_probe_layer_set(walk, *layers);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_light_grid_atlas(Walk& walk, GfxLightGridAtlas& atlas)
		{
			walk_raw_images(walk, atlas.images, std::size(atlas.images));

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(atlas.unknown68, atlas.entryCount, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(atlas.unknown70, atlas.entryCount * 0x20, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_light_grid(Walk& walk, GfxTransientLightGrid& light_grid)
		{
			if (const auto chunks = walk.array(light_grid.chunks, 1, 7))
			{
				walk_light_grid_chunks(walk, *chunks);
			}

			walk.array(light_grid.unknown10, light_grid.unknown10Count * 0x40, 3);

			if (const auto atlas = walk.array(light_grid.atlas, 1, 7))
			{
				walk_light_grid_atlas(walk, *atlas);
			}
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxTransientReflectionProbes& probes)
		{
			walk.array(probes.instances, probes.probeCount, 1);
			walk.array(probes.probes, probes.probeCount, 3);
			if (const auto buckets = walk.array(probes.buckets, probes.bucketCount, 7))
			{
				for (auto i = 0u; i < probes.bucketCount; i++)
				{
					add_stream_entry(walk, buckets[i].size, buckets[i].flags);
					const auto resident = (buckets[i].flags & 0x80000000) != 0;
					const auto size = resident ? buckets[i].size : 0;
					walk.push_stream(XFILE_BLOCK_TEMP);
					walk.shared_array(buckets[i].pixels, size, 15);
					walk.keep_temp(buckets[i].pixels, size);
					walk.pop_stream();
				}
			}
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, GfxTransientDecalVolumes& volumes)
		{
			walk.array(volumes.unknown28, volumes.unknown28Count, 3);
			walk.array(volumes.unknown30, volumes.unknown30Count, 3);
			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.shared_array(volumes.decalVolumes, volumes.decalVolumeCount * 0x40, 3);
			walk.pop_stream();
			walk.array(volumes.unknown40, volumes.decalVolumeCount, 3);
			walk.array(volumes.collectionBounds, volumes.collectionCount, 3);
			walk.array(volumes.unknown58, volumes.decalVolumeCount * 0x10, 3);
		}

		template <typename Walk>
		void walk_unknown_c0(Walk& walk, GfxTransientUnknownD0& data)
		{
			if (const auto entries = walk.array(data.entries, data.entryCount, 7))
			{
				for (auto i = 0u; i < data.entryCount; i++)
				{
					auto& entry = entries[i];
					const auto& size20 = entry.unknown20Size;
					const auto& size28 = entry.unknown28Size;
					walk.array(entry.unknown20, size20[0] * size20[1] * size20[2], 3);
					walk.array(entry.unknown28, 3 * size28[0] * size28[1] * size28[2], 3);
					walk.asset(ASSET_TYPE_IMAGE, entry.image);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_100(Walk& walk, GfxTransientUnknown100& data)
		{
			walk.array(data.unknown18, data.unknown18Count * 0x34, 3);
			walk.array(data.unknown20, data.unknown20Count, 3);
			walk.array(data.unknown28, (data.unknown28Count[0] + data.unknown28Count[1]) * 0x18, 3);
		}

		template <typename Walk>
		void walk_unknown_150(Walk& walk, GfxTransientUnknown150& data)
		{
			walk.array(data.unknown0, data.unknown0Count, 3);
			walk.array(data.unknown8, data.unknown8Count, 3);
			walk.array(data.unknown10, data.unknown10Count * 0x18, 3);
			walk.array(data.unknown18, data.unknown10Count, 0);
		}

		template <typename Walk>
		void walk_unknown_188(Walk& walk, GfxTransientUnknown188& data)
		{
			walk.array(data.unknown0, data.entryCount * 0x18, 3);
			if (const auto entries = walk.array(data.entries, data.entryCount, 7))
			{
				for (auto i = 0u; i < data.entryCount; i++)
				{
					walk.array(entries[i].data, entries[i].size, 63);
				}
			}
		}
	}

	template <typename Walk>
	void gfx_world_transient_zone::walk(Walk walk, GfxWorldTransientZone& asset)
	{
		walk.push_stream(XFILE_BLOCK_RUNTIME);
		walk.array(asset.unknown8, 0x10, 7);
		walk.pop_stream();

		walk_draw_verts(walk, asset.drawVerts);

		if (const auto collections = walk.array(asset.collections, 1, 7))
		{
			walk.array(collections->collections, collections->collectionCount, 3);
		}

		if (const auto lightmaps = walk.array(asset.tempLightmapData, 1, 7))
		{
			for (auto& lightmap : lightmaps->lightmaps)
			{
				walk_raw_images(walk, lightmap.textures, std::size(lightmap.textures));
			}
		}

		if (const auto blob_lists = walk.array(asset.blobLists, 1, 7))
		{
			for (auto& field : blob_lists->lists)
			{
				if (const auto lists = walk.array(field, asset.blobListCount, 7))
				{
					for (auto i = 0u; i < asset.blobListCount; i++)
					{
						walk_data_blob(walk, lists[i].blob);
						walk.array(lists[i].unknown28, lists[i].unknown28Count, 1);
					}
				}
			}
		}

		if (const auto pairs = walk.array(asset.blobPairs, asset.blobPairCount, 7))
		{
			for (auto i = 0u; i < asset.blobPairCount; i++)
			{
				walk_data_blob(walk, pairs[i].blobs[0]);
				walk_data_blob(walk, pairs[i].blobs[1]);
			}
		}

		if (const auto volume = walk.array(asset.lightGridVolume, 1, 7))
		{
			walk_light_grid_volume(walk, *volume);
		}

		walk_light_grid(walk, asset.lightGrid);

		if (const auto probes = walk.array(asset.reflectionProbes, 1, 7))
		{
			walk_reflection_probes(walk, *probes);
		}

		if (const auto volumes = walk.array(asset.decalVolumes, 1, 7))
		{
			walk_decal_volumes(walk, *volumes);
		}

		if (const auto data = walk.array(asset.unknownB8, 1, 7))
		{
			walk.array(data->entries, data->count * 0xA0, 7);
		}

		if (const auto data = walk.array(asset.unknownC0, 1, 7))
		{
			walk_unknown_c0(walk, *data);
		}

		walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, asset.umbraTomes, asset.umbraTomeCount);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk_unknown_100(walk, asset.unknown100);
		walk_unknown_150(walk, asset.unknown150);
		walk.asset(ASSET_TYPE_SOCULLINGOCCLUSION, asset.cullingOcclusion);

		if (const auto data = walk.array(asset.unknown188, 1, 7))
		{
			walk_unknown_188(walk, *data);
		}
	}

	template class walked_asset<gfx_world_transient_zone, GfxWorldTransientZone, ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE>;
}
