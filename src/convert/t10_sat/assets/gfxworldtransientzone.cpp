#include <std_include.hpp>
#include "gfxworldtransientzone.hpp"
#include "gfximage.hpp"
#include "scene_tree.hpp"
#include "static_model_order.hpp"
#include "streamed_data.hpp"
#include "streaminginfo.hpp"
#include "records.hpp"

namespace zonetool::t10::converter::sat::gfxworldtransientzone
{
	namespace
	{
		void dump_blob(const DataBlob& blob, const std::string& name)
		{
			if (blob.size && !streamed_data::dump_blob(blob))
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": a data blob of %u bytes is not in the xpak files", name.data(), blob.size);
			}
		}

		void convert_raw_image(const GfxImageRaw& source, target::GfxImageRaw& result, const std::string& name)
		{
			copy_field(result, source);
			const auto format = gfximage::convert_format(static_cast<unsigned char>(source.desc.format));
			if (!format)
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": pixel format %u has no SAT format", name.data(), source.desc.format);
				return;
			}
			result.desc.format = *format;
		}

		unsigned short pack_unorm(const float value)
		{
			return static_cast<unsigned short>(std::lround(std::clamp(value, 0.0f, 1.0f) * 65535.0f));
		}

		char* convert_vertex_data(const GfxWorldTransientZone* asset, const GfxWorldSurfaces& surfaces, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto& source = asset->drawVerts;
			if (!source.posData)
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<char>((source.posDataSize + 3) & ~3u);
			std::memcpy(result, source.posData, source.posDataSize);
			for (const auto& record : std::span(records<GfxWorldUgbSurfData>(surfaces.ugbSurfData), surfaces.ugbSurfDataCount))
			{
				if (record.transientZone != asset->zoneOffset || !record.lmapCoordOffset)
				{
					continue;
				}

				const auto size = record.vertexCount * sizeof(GfxWorldLightmapCoord);
				if (record.lmapCoordOffset + size > source.posDataSize)
				{
					ZONETOOL_WARNING("gfxworld transient zone \"%s\": lightmap coordinates at 0x%X are outside of the vertex data", name.data(), record.lmapCoordOffset);
					continue;
				}

				std::memset(&result[record.lmapCoordOffset], 0, size);
				std::ranges::transform(std::span(records<GfxWorldLightmapCoord>(&source.posData[record.lmapCoordOffset]), record.vertexCount),
					raw<target::GfxWorldLightmapCoord>(&result[record.lmapCoordOffset]), [](const GfxWorldLightmapCoord& coord)
				{
					return target::GfxWorldLightmapCoord{pack_unorm(coord.u), pack_unorm(coord.v)};
				});
			}

			return result;
		}

		target::GfxTransientCollections* convert_collections(const GfxTransientCollections* source, const static_model_order::order& order,
			utils::memory::allocator& allocator)
		{
			return convert_array<target::GfxTransientCollections>(source, 1, allocator,
				[&](const GfxTransientCollections& from, target::GfxTransientCollections& to)
			{
				to.collectionCount = from.collectionCount;
				to.collections = convert_array<unsigned int>(from.collections, from.collectionCount, allocator,
					[&](const unsigned short collection, unsigned int& converted)
				{
					converted = static_model_order::target_collection(order, collection);
				});
			});
		}

		target::GfxLightmapAtlasDataTemp* convert_lightmaps(const GfxLightmapAtlasDataTemp* source, const std::string& name, utils::memory::allocator& allocator)
		{
			return convert_array<target::GfxLightmapAtlasDataTemp>(source, 1, allocator,
				[&](const GfxLightmapAtlasDataTemp& from, target::GfxLightmapAtlasDataTemp& to)
			{
				copy_field(to, from);
				to.unknownC = 1;
				for (auto i = 0u; i < from.numLightmaps; i++)
				{
					for (auto j = 0u; j < std::size(from.lightmaps[i].textures); j++)
					{
						convert_raw_image(from.lightmaps[i].textures[j], to.lightmaps[i].textures[j], name);
					}
				}
			});
		}

		target::GfxTransientBlobLists* convert_blob_lists(const GfxWorldTransientZone* asset, const std::string& name, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate<target::GfxTransientBlobLists>();
			for (auto i = 0u; asset->blobLists && i < asset->blobListCount; i++)
			{
				dump_blob(asset->blobLists[i].blob, name);
			}
			result->lists[0] = same_layout<target::GfxTransientBlobList>(asset->blobLists);
			return result;
		}

		target::GfxTransientBlobPair* convert_blob_pairs(const GfxWorldTransientZone* asset, const std::string& name)
		{
			for (auto i = 0u; asset->blobPairs && i < asset->blobPairCount; i++)
			{
				for (const auto& blob : asset->blobPairs[i].blobs)
				{
					dump_blob(blob, name);
				}
			}
			return same_layout<target::GfxTransientBlobPair>(asset->blobPairs);
		}

		Bounds get_lighting_bounds(const GfxWorldTransientZone* asset, const std::string& name)
		{
			if (!asset->zoneOffset)
			{
				return {{0.0f, 0.0f, 0.0f}, {131072.0f, 131072.0f, 131072.0f}};
			}

			if (const auto bounds = streaminginfo::find_region_bounds(asset->zoneOffset))
			{
				return *bounds;
			}

			ZONETOOL_WARNING("gfxworld transient zone \"%s\": the zone has no streaming region, the light grid volume uses the model bounds", name.data());
			ExtentBounds extent{};
			copy_field(extent, asset->unknown118);
			Bounds result{};
			for (auto i = 0; i < 3; i++)
			{
				result.midPoint[i] = (extent.mins[i] + extent.maxs[i]) * 0.5f;
				result.halfSize[i] = (extent.maxs[i] - extent.mins[i]) * 0.5f;
			}
			return result;
		}

		target::GfxLightGridVolume* convert_light_grid_volume(const GfxWorldTransientZone* asset, const std::string& name, utils::memory::allocator& allocator)
		{
			if (asset->lightGridVolume)
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": the light grid volume tables are not converted", name.data());
			}

			if (!asset->tempLightmapData && !asset->lightGrid.atlas)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::GfxLightGridVolume>();
			result->flags = target::GFX_LIGHT_GRID_VOLUME_FLAG_LIGHTING;
			copy_field(result->bounds, get_lighting_bounds(asset, name));
			if (asset->tempLightmapData)
			{
				result->flags |= target::GFX_LIGHT_GRID_VOLUME_FLAG_LIGHTMAP;
				result->lightmapBounds = result->bounds;
			}

			if (asset->lightGrid.atlas)
			{
				result->flags |= target::GFX_LIGHT_GRID_VOLUME_FLAG_ATLAS;
				result->atlasBounds = result->bounds;
			}
			return result;
		}

		target::GfxLightGridChunk* convert_light_grid_chunk(const GfxLightGridChunk* source, const std::string& name, utils::memory::allocator& allocator)
		{
			return convert_array<target::GfxLightGridChunk>(source, 1, allocator, [&](const GfxLightGridChunk& from, target::GfxLightGridChunk& to)
			{
				dump_blob(from.blob, name);
				for (auto i = 0u; from.blobs && i < from.blobCount; i++)
				{
					dump_blob(from.blobs[i], name);
				}

				copy_field(to.blob, from.blob);
				to.blobs = same_layout<target::DataBlob>(from.blobs);
				to.blobCount = from.blobCount;
				if (from.blobCount)
				{
					to.unknown30 = allocator.allocate_array<unsigned int>(from.blobCount);
					std::fill_n(to.unknown30, from.blobCount, 1);
				}
				copy_field(to.min, from.min);
				copy_field(to.max, from.max);
				copy_field(to.dim, from.dim);
				to.cellSize = from.cellSize;
				to.topCount = from.topCount;
				to.internalCount = from.internalCount;
				to.leafCount = from.leafCount;
				to.probeCount = from.probeCount;
				to.brickCount = from.brickCount;
				copy_field(to.unknown78, from.unknown70);

				if (from.probeData)
				{
					ZONETOOL_WARNING("gfxworld transient zone \"%s\": the light grid probe data of a chunk is not converted", name.data());
				}
			});
		}

		void convert_light_grid(const GfxTransientLightGrid& source, target::GfxTransientLightGrid& result, const std::string& name, utils::memory::allocator& allocator)
		{
			result.chunks = convert_array<target::GfxLightGridChunkList>(source.chunks, 1, allocator,
				[&](const GfxLightGridChunkList& from, target::GfxLightGridChunkList& to)
			{
				copy_field(to.unknown0, from.unknown0);
				to.chunkCount = from.chunkCount;
				to.chunks = convert_array<target::GfxLightGridChunk*>(from.chunks, from.chunkCount, allocator,
					[&](const GfxLightGridChunk* chunk, target::GfxLightGridChunk*& converted)
				{
					converted = convert_light_grid_chunk(chunk, name, allocator);
				});
			});
			result.unknown10Count = source.unknown10Count;
			result.unknown10 = source.unknown10;
			result.atlas = convert_array<target::GfxLightGridAtlas>(source.atlas, 1, allocator,
				[&](const GfxLightGridAtlas& from, target::GfxLightGridAtlas& to)
			{
				copy_field(to, from);
				copy_field(to.unknown10, std::array{0xFFFFFFFFu, 0u});
				for (auto i = 0u; i < std::size(from.images); i++)
				{
					convert_raw_image(from.images[i], to.images[i], name);
				}
			});

			if (source.probes)
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": the light grid probe set is not converted", name.data());
			}
		}

		void convert_reflection_probe_bucket(const GfxReflectionProbeBucket& source, target::GfxReflectionProbeBucket& result, const std::string& name)
		{
			copy_field(result, source);

			if (const auto format = gfximage::convert_format(static_cast<unsigned char>(source.format)))
			{
				result.format = *format;
			}

			if (source.size && !(source.flags & DATA_BLOB_RESIDENT) && !streamed_data::dump_entry(source.size | static_cast<std::uint64_t>(source.flags) << 32))
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": a reflection probe bucket is not in the xpak files", name.data());
			}
		}

		target::GfxTransientReflectionProbes* convert_reflection_probes(const GfxTransientReflectionProbes* source, const std::string& name,
			utils::memory::allocator& allocator)
		{
			return convert_array<target::GfxTransientReflectionProbes>(source, 1, allocator,
				[&](const GfxTransientReflectionProbes& from, target::GfxTransientReflectionProbes& to)
			{
				to.probeCount = from.probeCount;
				to.unknown2 = from.unknown2;
				to.unknown4 = from.bucketCount;
				to.bucketCount = from.bucketCount;
				to.instances = from.instances;
				to.probes = convert_array<target::GfxTransientReflectionProbe>(from.probes, from.probeCount, allocator,
					[](const GfxTransientReflectionProbe& probe, target::GfxTransientReflectionProbe& converted)
				{
					GfxReflectionProbeRecord record{};
					copy_field(record, probe.unknown0);
					copy_field(converted.unknown0, record.unknown0);
					copy_field(converted.origin, record.origin);
					copy_field(converted.rotation, record.rotation);
					copy_field(converted.halfSize, record.halfSize);
					copy_field(converted.unknown70, record.unknown70);
					std::ranges::fill(converted.unknownF0, 1.0f);
					converted.unknownFC = record.unknownF0;
					converted.unknown100 = probe.unknownF4;
					converted.unknown104 = probe.unknownF8;
					converted.unknown108 = 1.0f;
				});
				to.buckets = convert_array<target::GfxReflectionProbeBucket>(from.buckets, from.bucketCount, allocator,
					[&](const GfxReflectionProbeBucket& bucket, target::GfxReflectionProbeBucket& converted)
				{
					convert_reflection_probe_bucket(bucket, converted, name);
				});
			});
		}

		void convert_decal_volume(const GfxDecalVolume& source, target::GfxDecalVolume& result)
		{
			copy_field(result, source);

			GfxDecalVolumeParams from{};
			copy_field(from, source.unknown30);
			auto& to = result.params = {};
			to.materialIndex = from.materialIndex;
			to.maskIndex = from.maskIndex == 0x3FF ? 0xFFF : from.maskIndex;
			to.unknown0_26 = from.unknown0_22;
			to.unknown0_27 = from.unknown0_23;
			to.unknown0_28 = from.unknown8_16;
			to.unknown4_0 = from.unknown4_16;
			to.unknown4_16 = from.unknown8_24;
			to.unknown4_24 = from.unknown4_0;
			to.unknown8_0 = from.unknown8_0;
			to.order = from.order;
			to.unknown8_21 = from.unknown0_29;
			to.unknown8_25 = from.unknown4_8;
		}

		target::GfxTransientDecalVolumes* convert_decal_volumes(const GfxTransientDecalVolumes* source, utils::memory::allocator& allocator)
		{
			return convert_array<target::GfxTransientDecalVolumes>(source, 1, allocator,
				[&](const GfxTransientDecalVolumes& from, target::GfxTransientDecalVolumes& to)
			{
				copy_field(to, from);
				to.decalVolumes = raw<char>(convert_array<target::GfxDecalVolume>(records<GfxDecalVolume>(from.decalVolumes),
					from.decalVolumeCount, allocator, convert_decal_volume));
			});
		}

		void convert_spatial_bounds(const GfxWorldTransientZone* asset, target::GfxTransientUnknown100& result)
		{
			copy_field(result.unknown0, asset->unknown118);
			result.unknown18 = asset->unknown130;
			result.unknown20 = asset->unknown138;
			result.unknown28 = asset->unknown140;
			result.unknown18Count = asset->unknown130Count;
			result.unknown20Count = asset->unknown138Count;
			copy_field(result.unknown28Count, asset->unknown140Count);
			copy_field(result.unknown40, asset->unknown158);
		}

		void convert_model_ranges(const GfxTransientUnknown168& source, target::GfxTransientUnknown150& result, utils::memory::allocator& allocator)
		{
			result.unknown0 = raw<std::uint64_t>(convert_array<target::GfxTransientModelRange>(records<GfxTransientModelRange>(source.unknown0),
				source.unknown0Count, allocator, [](const GfxTransientModelRange& from, target::GfxTransientModelRange& to)
			{
				to.collectionCount = from.count;
				to.key = from.key;
			}));
			result.unknown8 = raw<std::uint64_t>(convert_array<target::GfxTransientCollectionRange>(records<GfxTransientModelRange>(source.unknown8),
				source.unknown8Count, allocator, [](const GfxTransientModelRange& from, target::GfxTransientCollectionRange& to)
			{
				to.key = from.key;
				to.instanceCount = from.count;
			}));
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown0Count = source.unknown0Count;
			result.unknown8Count = source.unknown8Count;
			result.unknown10Count = source.unknown10Count;
		}
	}

	void dump(GfxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		const auto name = xhash_name(asset->name);
		const auto* world = static_model_order::find_world();

		target::GfxWorldTransientZone converted{};
		converted.name.value = asset->name.value;
		converted.unknown8 = asset->unknown8;
		converted.worldKey = asset->worldKey;
		converted.zoneOffset = asset->zoneOffset;
		copy_field(converted.drawVerts, asset->drawVerts);
		if (world)
		{
			converted.drawVerts.posData = convert_vertex_data(asset, world->surfaces, name, allocator);
		}
		if (asset->collections)
		{
			if (!world)
			{
				ZONETOOL_WARNING("gfxworld transient zone \"%s\": the world is not loaded, the static model collections are not converted", name.data());
			}
			else
			{
				converted.collections = convert_collections(asset->collections, static_model_order::get(world), allocator);
			}
		}
		converted.tempLightmapData = convert_lightmaps(asset->tempLightmapData, name, allocator);
		converted.blobLists = convert_blob_lists(asset, name, allocator);
		converted.blobListCount = asset->blobListCount;
		converted.blobPairs = convert_blob_pairs(asset, name);
		converted.blobPairCount = asset->blobPairCount;
		converted.lightGridVolume = convert_light_grid_volume(asset, name, allocator);
		convert_light_grid(asset->lightGrid, converted.lightGrid, name, allocator);
		converted.reflectionProbes = convert_reflection_probes(asset->reflectionProbes, name, allocator);
		converted.decalVolumes = convert_decal_volumes(asset->decalVolumes, allocator);
		converted.unknownB8 = same_layout<target::GfxTransientUnknownC8>(asset->unknownC8);
		converted.umbraTomeCount = asset->umbraTomeCount;
		copy_field(converted.unknownCC, asset->unknownDC);
		converted.umbraTomes = reference<target::GfxUmbraTome>(asset->umbraTomes);
		converted.image = reference<target::GfxImage>(asset->images[0]);
		convert_spatial_bounds(asset, converted.unknown100);
		convert_model_ranges(asset->unknown168, converted.unknown150, allocator);
		converted.unknown188 = world ? scene_tree::convert_zone(world, asset->zoneOffset, allocator) : nullptr;

		if (asset->unknownC0 || asset->unknownD0 || asset->images[1] || asset->unknown198)
		{
			ZONETOOL_WARNING("gfxworld transient zone \"%s\": the data at%s%s%s%s is not converted", name.data(), asset->unknownC0 ? " C0" : "",
				asset->unknownD0 ? " D0" : "", asset->images[1] ? " 110" : "", asset->unknown198 ? " 198" : "");
		}

		dump_target<target::gfx_world_transient_zone>(target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, &converted);
	}
}
