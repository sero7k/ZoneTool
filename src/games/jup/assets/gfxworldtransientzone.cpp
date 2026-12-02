#include <std_include.hpp>
#include "gfxworldtransientzone.hpp"
#include "sndasset.hpp"
#include "stterrain.hpp"

namespace zonetool::jup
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
			walk.array(verts.posData, (verts.posDataSize + 3) & ~3u, 3);
			walk.array(verts.indices, (verts.indexCount + 1) & ~1u, 3);
			walk.array(verts.unknown20, verts.unknown20Count * 0x28, 3);
			walk.array(verts.unknown28, verts.unknown28Size, 3);
		}

		template <typename Walk>
		void walk_light_grid_volume(Walk& walk, GfxLightGridVolume& volume)
		{
			walk.array(volume.unknown18, volume.volumeCount * 0x1C, 3);
			if (const auto trees = walk.array(volume.voxelTrees, volume.volumeCount, 7))
			{
				for (auto i = 0u; i < volume.volumeCount; i++)
				{
					walk_temp_array(walk, trees[i].unknown20, 0x40, 15);
					walk_temp_array(walk, trees[i].unknown28, trees[i].unknown28Count * 0xC, 3);
					walk_temp_array(walk, trees[i].unknown30, trees[i].unknown30Count * 0x10, 3);
				}
			}

			walk_compressed_buffer(walk, volume.buffer);
			walk_temp_array(walk, volume.unknown60, volume.unknown60Count * 0x20, 31);

			if (const auto data = walk.array(volume.unknown70, 1, 7))
			{
				walk_temp_array(walk, data->unknown10, data->unknown10Count * 0xC, 3);
				walk_temp_array(walk, data->unknown18, data->unknown18Count * 0x10, 31);
				walk_temp_array(walk, data->unknown20, data->unknown18Count * 0x10, 31);
				walk_temp_array(walk, data->unknown28, data->unknown28Count * 0x40, 31);
				walk_temp_array(walk, data->unknown30, data->unknown30Count * 4, 31);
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
						walk_compressed_buffer(walk, chunk->buffer);
						walk_temp_array(walk, chunk->unknown78, chunk->unknown78Count * 0x20, 31);
					}
				}
			}
		}

		template <typename Walk>
		void walk_light_grid_probes(Walk& walk, GfxLightGridProbeSet& probes)
		{
			walk_temp_array(walk, probes.unknown8, probes.unknown8Count * 8, 3);
			walk_light_grid_probe_data(walk, probes.data);
		}

		template <typename Walk>
		void walk_light_grid_atlas(Walk& walk, GfxLightGridAtlas& atlas)
		{
			walk_raw_images(walk, atlas.images, std::size(atlas.images));

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(atlas.unknown60, atlas.entryCount * 0x20, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(atlas.unknown70, atlas.entryCount * 0x40, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_light_grid(Walk& walk, GfxTransientLightGrid& light_grid)
		{
			if (const auto volume = walk.array(light_grid.volume, 1, 7))
			{
				walk_light_grid_volume(walk, *volume);
			}

			if (const auto chunks = walk.array(light_grid.chunks, 1, 7))
			{
				walk_light_grid_chunks(walk, *chunks);
			}

			walk.array(light_grid.unknown18, light_grid.unknown18Count * 0x40, 3);

			if (const auto probes = walk.array(light_grid.probes, 1, 7))
			{
				walk_light_grid_probes(walk, *probes);
			}

			if (const auto atlas = walk.array(light_grid.atlas, 1, 7))
			{
				walk_light_grid_atlas(walk, *atlas);
			}
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxTransientReflectionProbes& probes)
		{
			walk.array(probes.instances, probes.probeCount, 1);
			walk.array(probes.probes, probes.probeCount * 0xF4, 3);
			if (const auto buckets = walk.array(probes.buckets, probes.bucketCount, 7))
			{
				for (auto i = 0u; i < probes.bucketCount; i++)
				{
					const auto resident = (buckets[i].flags & 0x80000000) != 0;
					walk_kept_array(walk, XFILE_BLOCK_TEMP, buckets[i].pixels, resident ? buckets[i].size : 0, 15);
				}
			}
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, GfxTransientDecalVolumes& volumes)
		{
			walk.array(volumes.unknown28, volumes.unknown28Count, 3);
			walk.array(volumes.unknown30, volumes.unknown30Count, 3);
			walk.array(volumes.decalVolumes, volumes.decalVolumeCount * 0x30, 3);
			walk.array(volumes.unknown40, volumes.decalVolumeCount, 3);
			walk.array(volumes.collectionBounds, volumes.collectionCount, 3);
			walk.array(volumes.unknown58, volumes.decalVolumeCount * 0x10, 3);
		}

		template <typename Walk>
		void walk_sun_shadow(Walk& walk, GfxTransientSunShadow& shadow)
		{
			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(shadow.tileIndices, shadow.tileCount, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(shadow.tileOffsets, shadow.tileCount, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_PHYSICAL);
			walk.array(shadow.tileData, shadow.tileDataSize, 0);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_unknown_a0(Walk& walk, GfxTransientUnknownA0& data)
		{
			const auto& size20 = data.unknown20Size;
			const auto& size28 = data.unknown28Size;
			walk.array(data.unknown20, size20[0] * size20[1] * size20[2], 3);
			walk.array(data.unknown28, 3 * size28[0] * size28[1] * size28[2], 3);
			walk.asset(ASSET_TYPE_IMAGE, data.image);
		}

		template <typename Walk>
		void walk_unknown_e8(Walk& walk, GfxTransientUnknownE8& data)
		{
			walk.array(data.unknown18, data.unknown18Count * 0x34, 3);
			walk.array(data.unknown20, data.unknown20Count * 8, 3);
			walk.array(data.unknown28, (data.unknown28Count[0] + data.unknown28Count[1]) * 0x18, 3);
		}

		template <typename Walk>
		void walk_unknown_138(Walk& walk, GfxTransientUnknown138& data)
		{
			walk.array(data.unknown0, data.unknown0Count, 1);
			walk.array(data.unknown8, data.unknown8Count, 1);
			walk.array(data.unknown10, data.unknown10Count * 0xC, 3);
			walk.array(data.unknown18, data.unknown10Count, 0);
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

			if (const auto lightmaps = walk.array(asset.tempLightmapData, 1, 7))
			{
				for (auto& lightmap : lightmaps->lightmaps)
				{
					walk_raw_images(walk, lightmap.textures, std::size(lightmap.textures));
				}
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

			if (const auto shadow = walk.array(asset.sunShadow, 1, 7))
			{
				walk_sun_shadow(walk, *shadow);
			}

			if (const auto data = walk.array(asset.unknown98, 1, 7))
			{
				walk.array(data->entries, data->count * 0x98, 3);
			}

			if (const auto data = walk.array(asset.unknownA0, 1, 7))
			{
				walk_unknown_a0(walk, *data);
			}

			walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, asset.umbraTomes, asset.umbraTomeCount);
			walk.asset(ASSET_TYPE_IMAGE, asset.image);
			walk.asset(ASSET_TYPE_IMAGE, asset.unknownF0);
			walk_unknown_e8(walk, asset.unknownF8);
			walk_unknown_138(walk, asset.unknown148);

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
