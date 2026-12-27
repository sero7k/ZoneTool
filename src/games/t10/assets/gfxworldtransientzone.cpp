#include <std_include.hpp>
#include "gfxworldtransientzone.hpp"

namespace zonetool::t10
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
		void walk_draw_verts(Walk& walk, GfxTransientDrawVerts& verts) // sub_2878C50
		{
			walk.push_stream(XFILE_BLOCK_UNKNOWN_7);
			walk.array(verts.posData, (verts.posDataSize + 3) & ~3u, 3);
			walk.array(verts.indices, (verts.indexCount + 1) & ~1u, 3);
			walk.array(verts.unknown28, verts.unknown28Count * 0x20, 3);
			walk.array(verts.unknown30, verts.unknown30Size, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_light_grid_volume(Walk& walk, GfxLightGridVolume& volume) // sub_2872C30
		{
			walk.array(volume.unknown8, volume.unknown8Count, 3);
			walk.array(volume.unknown18, volume.unknown18Count * 0x24, 3);
			walk.array(volume.unknown28, volume.unknown28Count, 1);
			walk_temp_array(walk, volume.unknown38, volume.unknown38Count, 3);
			walk_temp_array(walk, volume.unknown48, volume.unknown48Count, 3);
			walk.array(volume.unknown50, volume.unknown18Count, 3);
			walk_temp_array(walk, volume.unknown60, volume.unknown60Count, 3);
			walk.array(volume.unknownA0, volume.unknownA0Count, 1);
			walk.array(volume.unknownA8, volume.unknownA0Count, 3);
			walk_temp_array(walk, volume.unknown70, volume.unknown70Count, 3);
			walk_temp_array(walk, volume.unknown80, volume.unknown80Count, 3);
			walk_temp_array(walk, volume.unknown90, volume.unknown90Count, 3);
		}

		template <typename Walk>
		void walk_probe_data(Walk& walk, GfxTransientProbeData& data) // sub_2872F70
		{
			walk.array(data.unknown0, data.unknown0Count * 0x24, 3);
			walk.array(data.unknown8, data.unknown8Count, 1);
			walk_temp_array(walk, data.unknown10, data.unknown10Count * 0x20, 31);
			walk_temp_array(walk, data.unknown18, data.unknown18Count * 0x20, 31);
			walk_temp_array(walk, data.unknown20, data.unknown20Count * 0x10, 15);
			walk_temp_array(walk, data.unknown28, data.unknown28Count * 0x10, 15);
			walk_temp_array(walk, data.unknown30, data.unknown30Count, 3);
			walk_temp_array(walk, data.unknown38, data.unknown30Count, 3);
			walk_temp_array(walk, data.unknown40, data.unknown10Count, 3);
			walk_temp_array(walk, data.unknown58, data.unknown58Count, 3);
			walk_temp_array(walk, data.unknown68, data.unknown68Count, 3);
			walk_temp_array(walk, data.unknown78, data.unknown78Count, 3);
		}

		template <typename Walk>
		void walk_light_grid_chunks(Walk& walk, GfxLightGridChunkList& list) // sub_2874E10
		{
			if (const auto chunks = walk.array(list.chunks, list.chunkCount, 7))
			{
				for (auto i = 0u; i < list.chunkCount; i++)
				{
					if (const auto chunk = walk.array(chunks[i], 1, 7)) // sub_2874EF0
					{
						walk_data_blob(walk, chunk->blob);
						if (const auto blobs = walk.array(chunk->blobs, chunk->blobCount, 7)) // sub_28AB8A0
						{
							for (auto j = 0u; j < chunk->blobCount; j++)
							{
								walk_data_blob(walk, blobs[j]);
							}
						}

						if (const auto data = walk.array(chunk->probeData, 1, 7))
						{
							walk_probe_data(walk, *data);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_light_grid_atlas(Walk& walk, GfxLightGridAtlas& atlas) // sub_28747A0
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
		void walk_light_grid(Walk& walk, GfxTransientLightGrid& light_grid) // sub_2873880
		{
			if (const auto chunks = walk.array(light_grid.chunks, 1, 7))
			{
				walk_light_grid_chunks(walk, *chunks);
			}

			walk.array(light_grid.unknown10, light_grid.unknown10Count * 0x40, 3);

			if (const auto probes = walk.array(light_grid.probes, 1, 7)) // sub_2872B70
			{
				walk_temp_array(walk, probes->unknown0, probes->unknown0Count, 3);
				walk_probe_data(walk, probes->data);
			}

			if (const auto atlas = walk.array(light_grid.atlas, 1, 7))
			{
				walk_light_grid_atlas(walk, *atlas);
			}
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxTransientReflectionProbes& probes) // sub_2876B50
		{
			walk.array(probes.instances, probes.probeCount, 1);
			walk.array(probes.probes, probes.probeCount, 3);
			if (const auto buckets = walk.array(probes.buckets, probes.bucketCount, 7))
			{
				for (auto i = 0u; i < probes.bucketCount; i++)
				{
					const auto resident = (buckets[i].flags & 0x80000000) != 0;
					const auto size = resident ? buckets[i].size : 0;
					walk.push_stream(XFILE_BLOCK_TEMP); // sub_28ABCF0 with context block 1, alignment 16
					walk.keyed(buckets[i].pixels, size, 15);
					walk.keep_temp(buckets[i].pixels, size);
					walk.pop_stream();
				}
			}
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, GfxTransientDecalVolumes& volumes) // sub_2872800
		{
			walk.array(volumes.unknown28, volumes.unknown28Count, 3);
			walk.array(volumes.unknown30, volumes.unknown30Count, 3);
			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.keyed(volumes.decalVolumes, volumes.decalVolumeCount * 0x40, 3);
			walk.pop_stream();
			walk.array(volumes.unknown40, volumes.decalVolumeCount, 3);
			walk.array(volumes.collectionBounds, volumes.collectionCount, 3);
			walk.array(volumes.unknown58, volumes.decalVolumeCount * 0x10, 3);
		}

		template <typename Walk>
		void walk_unknown_c0(Walk& walk, GfxTransientUnknownC0& data) // sub_2872190
		{
			walk.array(data.unknown0, data.unknown0Count, 1);
			walk.array(data.unknown8, data.unknown0Count, 3);

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(data.unknown10, data.unknown10Size, 3);
			walk.pop_stream();

			if (const auto blobs = walk.array(data.blobs, data.blobCount, 7))
			{
				for (auto i = 0u; i < data.blobCount; i++)
				{
					walk_data_blob(walk, blobs[i].blob);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_d0(Walk& walk, GfxTransientUnknownD0& data) // sub_2876670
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
		void walk_unknown_168(Walk& walk, GfxTransientUnknown168& data) // sub_28CB2D0
		{
			walk.array(data.unknown0, data.unknown0Count, 1);
			walk.array(data.unknown8, data.unknown8Count, 1);
			walk.array(data.unknown10, data.unknown10Count * 0x18, 3);
			walk.array(data.unknown18, data.unknown10Count, 0);
		}

		template <typename Walk>
		void walk_unknown_198_entries(Walk& walk, GfxTransientUnknown198Entry*& field, const std::size_t count) // sub_2876D00
		{
			if (const auto entries = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk.array(entries[i].unknown0, entries[i].unknown0Count * 0xC, 3);
					walk.array(entries[i].unknown8, entries[i].unknown8Count * 3, 1);
					walk.array(entries[i].unknown10, entries[i].unknown10Count, 3);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_198(Walk& walk, GfxTransientUnknown198& data) // sub_2876DF0
		{
			walk_unknown_198_entries(walk, data.unknown20, data.unknown20Count);
			walk.keyed(data.tree.tree, data.tree.treeSize, 63); // sub_28A9010
			walk.keyed(data.tree.alwaysList, data.tree.alwaysListLength, 3);
			walk_unknown_198_entries(walk, data.unknown48, data.unknown48Count);
			walk.array(data.unknown58, data.unknown58Count, 3);
		}

		template <typename Walk>
		void walk_gfx_world_transient_zone(Walk walk, GfxWorldTransientZone& asset)
		{
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(asset.unknown8, 0x10, 7);
			walk.pop_stream();

			walk_draw_verts(walk, asset.drawVerts);

			if (const auto collections = walk.array(asset.collections, 1, 7))
			{
				walk.array(collections->collections, collections->collectionCount, 1);
			}

			if (const auto lightmaps = walk.array(asset.tempLightmapData, 1, 7)) // sub_2874CB0
			{
				for (auto& lightmap : lightmaps->lightmaps)
				{
					walk_raw_images(walk, lightmap.textures, std::size(lightmap.textures));
				}
			}

			if (const auto lists = walk.array(asset.blobLists, asset.blobListCount, 7))
			{
				for (auto i = 0u; i < asset.blobListCount; i++)
				{
					walk_data_blob(walk, lists[i].blob);
					walk.array(lists[i].unknown28, lists[i].unknown28Count, 1);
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

			if (const auto data = walk.array(asset.unknownC0, 1, 7))
			{
				walk_unknown_c0(walk, *data);
			}

			if (const auto data = walk.array(asset.unknownC8, 1, 7))
			{
				walk.array(data->entries, data->count * 0xA0, 7);
			}

			if (const auto data = walk.array(asset.unknownD0, 1, 7))
			{
				walk_unknown_d0(walk, *data);
			}

			walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, asset.umbraTomes, asset.umbraTomeCount);
			for (auto& image : asset.images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}

			walk.array(asset.unknown130, asset.unknown130Count * 0x34, 3);
			walk.array(asset.unknown138, asset.unknown138Count, 3);
			walk.array(asset.unknown140, (asset.unknown140Count[0] + asset.unknown140Count[1]) * 0x18, 3);
			walk_unknown_168(walk, asset.unknown168);

			if (const auto data = walk.array(asset.unknown198, 1, 7))
			{
				walk_unknown_198(walk, *data);
			}
		}
	}

	void gfx_world_transient_zone::read(zone_reader& reader, GfxWorldTransientZone* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_gfx_world_transient_zone(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void gfx_world_transient_zone::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_gfx_world_transient_zone(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void gfx_world_transient_zone::dump(GfxWorldTransientZone* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("gfxworldtransientzone\\"s + asset_file_name(xhash_name(asset->name)) + ".gfxworldtransientzoneb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_gfx_world_transient_zone(dump_walk{dump}, *asset);
		dump.close();
	}

	GfxWorldTransientZone* gfx_world_transient_zone::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("gfxworldtransientzone\\"s + asset_file_name(name) + ".gfxworldtransientzoneb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing gfxworldtransientzone \"%s\"...", name.data());

		auto* asset = read.read_single<GfxWorldTransientZone>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_gfx_world_transient_zone(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void gfx_world_transient_zone::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<GfxWorldTransientZone>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void gfx_world_transient_zone::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_gfx_world_transient_zone(depend_walk{zone}, *this->asset_);
		}
	}

	std::string gfx_world_transient_zone::name()
	{
		return this->name_;
	}

	std::int32_t gfx_world_transient_zone::type()
	{
		return ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE;
	}
}
