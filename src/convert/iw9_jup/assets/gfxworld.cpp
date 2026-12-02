#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "xsurface.hpp"

namespace zonetool::iw9::converter::jup::gfxworld
{
	namespace
	{
		namespace target = zonetool::jup;

		template <typename T, typename S>
		void copy_same(T& result, const S& source)
		{
			static_assert(sizeof(T) == sizeof(S));
			std::memcpy(&result, &source, sizeof(T));
		}

		template <typename T, typename S>
		T* copy_same_array(const S* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(T) == sizeof(S));
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		const GfxWorld* find_world()
		{
			const GfxWorld* world{};
			db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
			{
				world = static_cast<const GfxWorld*>(header);
			});
			return world;
		}

		std::optional<unsigned int> find_zone_index(const GfxWorld* world, const GfxWorldTransientZone* zone)
		{
			for (auto i = 0u; i < world->transientZoneCount && i < std::size(world->transientZones); i++)
			{
				if (world->transientZones[i] && world->transientZones[i]->name.value == zone->name.value)
				{
					return i;
				}
			}
			return {};
		}

		using packed_zones = std::unordered_map<unsigned int, std::optional<packed_draw_verts>>;

		packed_zones pack_world_zones(const GfxWorld* world)
		{
			packed_zones result;
			const auto zones = reinterpret_cast<const unsigned short*>(world->surfaces.unknown88);
			for (auto i = 0u; zones && i < world->surfaces.unknown0; i++)
			{
				const auto zone_index = zones[i];
				if (result.contains(zone_index) || zone_index >= std::size(world->transientZones) || !world->transientZones[zone_index])
				{
					continue;
				}

				const auto zone = static_cast<const GfxWorldTransientZone*>(db_find_asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE,
					xhash_name(world->transientZones[zone_index]->name)));
				result.emplace(zone_index, zone ? pack_draw_verts(world, zone_index, zone) : std::nullopt);
			}
			return result;
		}

		const packed_surface* find_packed_surface(const GfxWorld* world, const packed_zones& packed, const unsigned int surface)
		{
			const auto zones = reinterpret_cast<const unsigned short*>(world->surfaces.unknown88);
			const auto entry = packed.find(zones[surface]);
			if (entry == packed.end() || !entry->second)
			{
				return nullptr;
			}

			const auto found = entry->second->surfaces.find(surface);
			return found != entry->second->surfaces.end() ? &found->second : nullptr;
		}

		target::GfxWorldSurface* convert_surface_records(const GfxWorld* world, const packed_zones& packed, utils::memory::allocator& allocator)
		{
			const auto infos = reinterpret_cast<const GfxWorldSurface*>(world->surfaces.unknown68);
			const auto count = world->surfaces.unknown0;
			if (!infos || !world->surfaces.unknown88 || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldSurface>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& info = infos[i];
				auto& converted = result[i];
				converted.xyzOffset = info.xyzOffset;
				converted.firstCluster = info.firstCluster;
				converted.ugbIndex = info.ugbIndex;
				converted.materialIndex = info.materialIndex;
				converted.triCount = info.triCount;
				converted.clusterCount = info.clusterCount;
				converted.vertexCount = info.vertexCount;
				converted.transientZone = info.transientZone;
				converted.unknown1C = info.unknown1C; // TODO: survey only
				converted.flags = info.flags; // TODO: survey only
				converted.unknown20 = info.unknown1E;

				if (const auto surface = find_packed_surface(world, packed, i))
				{
					converted.vertListOffset = surface->vert_list_offset;
					converted.packedIndexOffset = surface->packed_index_offset;
				}
			}

			return result;
		}

		target::GfxWorldUgbSurfData* convert_ugb_surf_data(const GfxWorld* world, const packed_zones& packed, utils::memory::allocator& allocator)
		{
			const auto source = reinterpret_cast<const GfxWorldUgbSurfData*>(world->surfaces.unknownA0);
			const auto count = world->surfaces.unknown8;
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldUgbSurfData>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& data = source[i];
				auto& converted = result[i];
				converted.xyzOrigin[0] = data.xyzOrigin[0];
				converted.xyzOrigin[1] = data.xyzOrigin[1];
				converted.xyzOrigin[2] = data.xyzOrigin[2];
				converted.xyzScale = data.xyzScale;
				converted.transientZone = data.transientZone;
				converted.unknown14 = data.unknown14;
				converted.unknown18 = data.unknown18; // TODO: survey only
				converted.layerCount = data.layerCount;
				converted.vertexCount = data.vertexCount;
				converted.xyzOffset = data.xyzOffset;
				converted.tangentFrameOffset = data.tangentFrameOffset;
				converted.lmapCoordOffset = data.lmapCoordOffset;
				converted.colorOffset = data.colorOffset;
				converted.texCoordOffset = data.texCoordOffset;
				converted.unknownOffset = data.unknownOffset;
				std::memcpy(converted.normalTransformOffset, data.normalTransformOffset, sizeof(converted.normalTransformOffset));
				std::memcpy(converted.unknownOffsets, data.unknownOffsets, sizeof(converted.unknownOffsets));
			}

			const auto infos = reinterpret_cast<const GfxWorldSurface*>(world->surfaces.unknown68);
			for (auto i = 0u; infos && world->surfaces.unknown88 && i < world->surfaces.unknown0; i++)
			{
				const auto surface = find_packed_surface(world, packed, i);
				if (surface && infos[i].ugbIndex < count)
				{
					result[infos[i].ugbIndex].packedIndexOffset = surface->packed_index_offset;
					result[infos[i].ugbIndex].packedIndexSize = surface->packed_index_size;
				}
			}
			return result;
		}

		void convert_dpvs_planes(const GfxWorldDpvsPlanes& planes, target::GfxWorldDpvsPlanes& result, utils::memory::allocator& allocator)
		{
			result.nodeCount = planes.unknown10Count;
			result.surfaceIndexCount = planes.unknown18Count;
			result.smodelIndexCount = planes.unknown20Count;
			result.surfaceIndices = planes.unknown18;
			result.smodelIndices = planes.unknown20;
			if (!planes.unknown10 || !planes.unknown10Count)
			{
				return;
			}

			const auto nodes = allocator.allocate_array<target::GfxWorldAabbNode>(planes.unknown10Count);
			for (auto i = 0u; i < planes.unknown10Count; i++)
			{
				const auto& node = planes.unknown10[i];
				auto& converted = nodes[i];
				copy_same(converted.bounds, node.bounds);
				converted.startSurfIndex = node.startSurfIndex;
				converted.endSurfIndex = node.endSurfIndex;
				converted.unknown20 = node.unknown20;
				converted.unknown24 = node.unknown24;
				if (node.childrenOffset % static_cast<int>(sizeof(GfxWorldAabbNode)))
				{
					ZONETOOL_ERROR("gfxworld: aabb node %u has children offset 0x%X", i, node.childrenOffset);
				}
				converted.childrenOffset = node.childrenOffset / static_cast<int>(sizeof(GfxWorldAabbNode)) * static_cast<int>(sizeof(target::GfxWorldAabbNode));
				converted.childCount = node.childCount;
				converted.startSmodelIndex = node.startSmodelIndex;
				converted.endSmodelIndex = node.endSmodelIndex;
			}
			result.nodes = reinterpret_cast<unsigned char*>(nodes); // TODO: listRanges and the 4 lists stay empty
		}

		void convert_surfaces(const GfxWorld* world, target::GfxWorldSurfaces& result, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(GfxWorldSurfaces, unknown58) - offsetof(GfxWorldSurfaces, unknown14) == sizeof(target::GfxWorldSurfaces::unknown14));

			const auto& surfaces = world->surfaces;
			result.count = surfaces.unknown0;
			result.worldSurfaceCount = surfaces.unknown4;
			result.ugbSurfDataCount = surfaces.unknown8;
			result.materialCount = surfaces.unknownC;
			result.surfaceGroupCount = surfaces.unknown10;
			std::memcpy(result.unknown14, &surfaces.unknown14, sizeof(result.unknown14));
			result.surfaceGroups = reinterpret_cast<target::GfxWorldSurfaceGroup*>(surfaces.unknown58);
			result.surfaceIndices = surfaces.unknown60;

			const auto packed = pack_world_zones(world);
			result.surfaces = reinterpret_cast<unsigned char*>(convert_surface_records(world, packed, allocator));
			result.surfaceBounds = surfaces.unknown78;
			result.surfaceTransientZones = surfaces.unknown88;
			result.materials = reinterpret_cast<target::Material**>(surfaces.unknown90);
			result.ugbSurfData = reinterpret_cast<unsigned char*>(convert_ugb_surf_data(world, packed, allocator));
			result.vertexQuantization = surfaces.unknownA8;
			copy_same(result.unknownD8, surfaces.unknownD0);
			result.unknown108 = surfaces.unknown100;
			result.unknown10C = surfaces.unknown104;
			result.unknown110 = surfaces.unknown108;
			result.unknown118 = surfaces.unknown110;
			result.unknown120 = surfaces.unknown118;
			if (surfaces.unknown120)
			{
				ZONETOOL_WARNING("gfxworld: %u surface records of 0x14 bytes are dropped", surfaces.unknown120); // TODO: JUP records are 0x28
			}
			result.unknown150 = surfaces.unknown130;
			result.materialFlags = surfaces.unknown138;
			result.unknown160 = surfaces.unknown140;
		}

		target::CompressedBuffer convert_compressed_buffer(const CompressedBuffer& buffer, const std::string& owner)
		{
			if (buffer.size || buffer.blocks || buffer.data)
			{
				ZONETOOL_WARNING("gfxworldtransientzone \"%s\": a light grid compressed buffer of %u bytes is dropped", owner.data(), buffer.size); // TODO: block table 0x1C -> 0x10
			}
			return {};
		}

		target::GfxLightGridVolume* convert_light_grid_volume(const GfxLightGridVolume* volume, const std::string& owner,
			utils::memory::allocator& allocator)
		{
			if (!volume)
			{
				return nullptr;
			}

			static_assert(offsetof(GfxLightGridVolume, buffer) == offsetof(target::GfxLightGridVolume, buffer));
			const auto result = allocator.allocate<target::GfxLightGridVolume>();
			std::memcpy(result, volume, offsetof(GfxLightGridVolume, buffer));
			result->voxelTrees = reinterpret_cast<target::GfxLightGridVoxelTree*>(volume->voxelTrees);
			result->buffer = convert_compressed_buffer(volume->buffer, owner);
			result->unknown60 = volume->unknown70;
			std::memcpy(result->unknown68, volume->unknown78, sizeof(result->unknown68));
			result->unknown70 = copy_same_array<target::GfxLightGridVolumeUnknown70>(volume->unknown80, 1, allocator);
			std::memcpy(result->boundingVolume, volume->boundingVolume, sizeof(result->boundingVolume));
			return result;
		}

		target::GfxLightGridChunkList* convert_light_grid_chunks(const GfxLightGridChunkList* list, const std::string& owner,
			utils::memory::allocator& allocator)
		{
			if (!list)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxLightGridChunkList>();
			std::memcpy(result->unknown0, list->unknown0, sizeof(result->unknown0));
			result->chunkCount = list->chunkCount;
			if (!list->chunks || !list->chunkCount)
			{
				return result;
			}

			static_assert(offsetof(GfxLightGridChunk, buffer) == offsetof(target::GfxLightGridChunk, buffer));
			result->chunks = allocator.allocate_array<target::GfxLightGridChunk*>(list->chunkCount);
			for (auto i = 0u; i < list->chunkCount; i++)
			{
				const auto chunk = list->chunks[i];
				if (!chunk)
				{
					continue;
				}

				const auto converted = allocator.allocate<target::GfxLightGridChunk>();
				std::memcpy(converted, chunk, offsetof(GfxLightGridChunk, buffer));
				converted->buffer = convert_compressed_buffer(chunk->buffer, owner);
				converted->unknown78 = chunk->unknown88;
				std::memcpy(converted->unknown80, chunk->unknown90, sizeof(converted->unknown80));
				result->chunks[i] = converted;
			}
			return result;
		}

		target::GfxTransientReflectionProbes* convert_reflection_probes(const GfxTransientReflectionProbes* probes, const std::string& owner,
			utils::memory::allocator& allocator)
		{
			if (!probes)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxTransientReflectionProbes>();
			result->probeCount = probes->probeCount;
			result->instances = probes->instances;

			if (probes->probes && probes->probeCount)
			{
				result->probes = allocator.allocate_array<char>(probes->probeCount * 0xF4);
				for (auto i = 0u; i < probes->probeCount; i++)
				{
					const auto record = result->probes + i * 0xF4;
					std::memcpy(record, probes->probes + i * 0x9C, 0x80); // TODO: survey only, JUP 0x80..0xF0 not mapped
					std::memset(record + 0xF0, 0xFF, 4);
				}
			}

			std::vector<target::GfxReflectionProbeBucket> buckets;
			for (auto i = 0u; probes->buckets && i < probes->bucketCount; i++)
			{
				const auto& bucket = probes->buckets[i];
				if (!bucket.pixels || !bucket.elementCount)
				{
					ZONETOOL_WARNING("gfxworldtransientzone \"%s\": reflection probe bucket %u has no pixels", owner.data(), i);
					continue;
				}

				const auto element_size = bucket.totalSize / bucket.elementCount;
				for (auto e = 0u; e < bucket.elementCount; e++)
				{
					target::GfxReflectionProbeBucket converted{};
					converted.pixels = reinterpret_cast<unsigned char*>(bucket.pixels + e * element_size);
					converted.size = element_size;
					converted.flags = 0x80000000;
					std::memcpy(converted.unknown10, &element_size, sizeof(element_size)); // TODO: survey only
					buckets.push_back(converted);
				}
			}

			result->bucketCount = static_cast<unsigned int>(buckets.size());
			if (!buckets.empty())
			{
				result->buckets = allocator.allocate_array<target::GfxReflectionProbeBucket>(buckets.size());
				std::memcpy(result->buckets, buckets.data(), buckets.size() * sizeof(target::GfxReflectionProbeBucket));
			}
			return result;
		}

		void convert_draw_verts(const GfxWorldTransientZone* asset, const std::string& owner, target::GfxTransientDrawVerts& result,
			utils::memory::allocator& allocator)
		{
			const auto& verts = asset->drawVerts;
			result.posDataSize = verts.posDataSize;
			result.posData = verts.posData;
			if (!verts.unknown20Count)
			{
				return;
			}

			const auto world = find_world();
			const auto zone_index = world ? find_zone_index(world, asset) : std::nullopt;
			const auto packed = zone_index ? pack_draw_verts(world, *zone_index, asset) : std::nullopt;
			if (!packed)
			{
				ZONETOOL_ERROR("gfxworldtransientzone \"%s\": the draw vertex clusters cannot be converted", owner.data());
				return;
			}

			result.indexCount = static_cast<unsigned int>(packed->vert_list.size());
			result.indices = allocator.allocate_array<unsigned short>(packed->vert_list.size() + 1);
			std::memcpy(result.indices, packed->vert_list.data(), packed->vert_list.size() * sizeof(unsigned short));
			result.unknown20Count = static_cast<unsigned int>(packed->clusters.size());
			result.unknown20 = allocator.allocate_array<char>(packed->clusters.size() * sizeof(target::XSurfaceTriCluster));
			std::memcpy(result.unknown20, packed->clusters.data(), packed->clusters.size() * sizeof(target::XSurfaceTriCluster));
			result.unknown28Size = static_cast<unsigned int>(packed->stream.size());
			result.unknown28 = allocator.allocate_array<char>(packed->stream.size());
			std::memcpy(result.unknown28, packed->stream.data(), packed->stream.size());
		}

		target::GfxWorldTransientZone* convert(GfxWorldTransientZone* asset, utils::memory::allocator& allocator)
		{
			const auto name = xhash_name(asset->name);
			const auto result = allocator.allocate<target::GfxWorldTransientZone>();
			result->name.value = asset->name.value;
			result->unknown8 = allocator.allocate_array<char>(0x10);
			std::memcpy(result->unknown10, asset->unknown10, sizeof(result->unknown10));
			convert_draw_verts(asset, name, result->drawVerts, allocator);
			result->collections = reinterpret_cast<target::GfxTransientCollections*>(asset->collections);
			result->tempLightmapData = reinterpret_cast<target::GfxLightmapAtlasDataTemp*>(asset->tempLightmapData);

			const auto& grid = asset->lightGrid;
			result->lightGrid.volume = convert_light_grid_volume(grid.volume, name, allocator);
			result->lightGrid.chunks = convert_light_grid_chunks(grid.chunks, name, allocator);
			result->lightGrid.unknown18Count = grid.unknown18Count;
			result->lightGrid.unknown18 = grid.unknown18;
			result->lightGrid.probes = reinterpret_cast<target::GfxLightGridProbeSet*>(grid.probes);
			result->lightGrid.atlas = reinterpret_cast<target::GfxLightGridAtlas*>(grid.atlas);

			result->reflectionProbes = convert_reflection_probes(asset->reflectionProbes, name, allocator);
			result->decalVolumes = reinterpret_cast<target::GfxTransientDecalVolumes*>(asset->decalVolumes);
			result->sunShadow = reinterpret_cast<target::GfxTransientSunShadow*>(asset->sunShadow);
			result->unknown98 = reinterpret_cast<target::GfxTransientUnknown98*>(asset->unknown98);
			result->unknownA0 = reinterpret_cast<target::GfxTransientUnknownA0*>(asset->unknownA0);
			result->umbraTomeCount = asset->umbraTomeCount;
			result->umbraTomes = reinterpret_cast<target::GfxUmbraTome**>(asset->umbraTomes);
			std::memcpy(result->unknownC0, asset->unknownB8, sizeof(result->unknownC0));
			result->image = reinterpret_cast<target::GfxImage*>(asset->image);
			copy_same(result->unknownF8, asset->unknownE8);
			copy_same(result->unknown148, asset->unknown138);
			return result;
		}

		void convert_static_models(const GfxWorld* world, target::GfxWorldStaticModels& result, utils::memory::allocator& allocator)
		{
			const auto& smodels = world->smodels;
			std::memcpy(&result, &smodels, offsetof(GfxWorldStaticModels, unknown128));
			std::memset(result.unknownE0, 0, sizeof(result.unknownE0));
			result.paletteCount = 0;
			std::memcpy(result.unknown30, smodels.unknown2C, sizeof(result.unknown30));

			// TODO: GPU static model records (unknown20..28, palette unknown130) are not converted
			result.runtimeQueue0Count = 0;
			result.runtimeQueue1Count = 0;
			result.runtimeQueue2Count = 0;

			if (smodels.unknown58 && smodels.unknown4)
			{
				const auto models = allocator.allocate_array<target::GfxWorldStaticModelInst>(smodels.unknown4);
				for (auto i = 0u; i < smodels.unknown4; i++)
				{
					models[i].unknown0 = reinterpret_cast<target::XModel*>(smodels.unknown58[i].unknown0);
					std::memcpy(models[i].unknown8, smodels.unknown58[i].unknown8, sizeof(models[i].unknown8));
					models[i].unknown8[0] = static_cast<char>(models[i].unknown8[0] & ~target::STATIC_MODEL_FLAG_UNKNOWN_10);
				}
				result.models = models;
			}

			if (smodels.unknown68 && smodels.unknown8)
			{
				const auto collections = copy_same_array<target::GfxStaticModelCollection>(
					reinterpret_cast<const GfxStaticModelCollection*>(smodels.unknown68), smodels.unknown8, allocator);
				auto queued_collections = 0u;
				for (auto i = 0u; i < smodels.unknown8; i++)
				{
					queued_collections += (collections[i].flags & target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40) != 0;
					collections[i].flags &= ~target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40;
				}
				result.collections = reinterpret_cast<unsigned char*>(collections);

				if (queued_collections)
				{
					ZONETOOL_WARNING("gfxworld \"%s\": %u static model collections lose the flag 0x40", xhash_name(world->name).data(), queued_collections);
				}
			}
		}

		void convert_dpvs_static(const GfxWorldDpvsStatic& dpvs, target::GfxWorld& result)
		{
			auto& converted = result.dpvs;
			converted.smodelCollectionWordCount = dpvs.unknown0;
			converted.surfaceWordCount = dpvs.unknown4;
			converted.unknown8 = dpvs.unknown8;
			converted.smodelCollectionCount = dpvs.unknownC;
			converted.unknown14 = dpvs.unknown10;
			converted.unknown18 = dpvs.unknown14;
			converted.primaryLightWordCount = dpvs.unknown18;
			converted.probeInstanceWordCount = dpvs.unknown1C;
			converted.spotOmniLightBitCount = dpvs.unknown20;
			converted.clientWordCount = dpvs.unknown24;
			converted.lightClientWordCount = dpvs.unknown28;
			converted.umbraType3WordCount = (result.unknown4620.unknown4 + 31) / 32;
			converted.decalVolumeWordCount = (result.unknown15E0.unknown8 + 31) / 32;
			converted.dynEntWordCount = dpvs.unknown4A0;
			converted.dynEntCount = dpvs.unknown4A8;
			converted.dynEntBitCount = dpvs.unknown4B0;
			converted.dynEntLightBitCount = dpvs.unknown4B8;
		}

		void convert_unknown_5690(const GfxWorldUnknown5690& data, target::GfxWorldUnknown5690& result)
		{
			result.unknown0 = data.unknown0;
			result.unknown4 = data.unknown4;
			result.unknown8 = data.unknown8;
			result.unknownC = data.unknownC;
			result.unknown10 = data.unknown10;
			std::memcpy(result.unknown18, data.unknown18, 0x3C);
			std::memcpy(result.unknown18 + 0x3C, data.unknown18 + 0x44, 4); // TODO: survey of one map
			result.unknown58 = data.unknown60;
			result.unknown60 = data.unknown68;
			result.unknown68 = data.unknown70;
		}

		void convert_unknown_5e50(const GfxWorldUnknown5E50& data, target::GfxWorldUnknown5E50& result)
		{
			result.unknown0 = reinterpret_cast<target::GfxWorldUnknown5E50Entry*>(data.unknown0);
			result.unknown8 = data.unknown8;
			for (auto i = 0u; i < std::size(data.unknown10); i++)
			{
				copy_same(result.unknown10[i], data.unknown10[i]);
			}
		}

		target::GfxWorld* convert(GfxWorld* asset, utils::memory::allocator& allocator)
		{
			static_assert(offsetof(target::GfxWorld, dpvsPlanes) == offsetof(GfxWorld, dpvsPlanes));

			const auto result = allocator.allocate<target::GfxWorld>();
			std::memcpy(result, asset, offsetof(GfxWorld, dpvsPlanes));

			convert_dpvs_planes(asset->dpvsPlanes, result->dpvsPlanes, allocator);
			convert_surfaces(asset, result->surfaces, allocator);
			convert_static_models(asset, result->smodels, allocator);
			copy_same(result->cells, asset->unknown1540);
			copy_same(result->unknown438, asset->unknown15C8);
			copy_same(result->lightset, asset->lightset);
			copy_same(result->unknown640, asset->unknown17D0);
			result->outdoorLookupMatrixCount = asset->unknown1990;
			result->outdoorLookupMatrices = asset->unknown1998;

			result->unknown898 = asset->unknown1A58;
			result->unknown8A0 = reinterpret_cast<target::GfxWorldUnknown1A60*>(asset->unknown1A60);
			result->heightfieldCount = asset->unknown1A68;
			result->heightfields = reinterpret_cast<target::GfxWorldUnknown1A70*>(asset->unknown1A70);

			copy_same(result->umbra, asset->umbra);
			copy_same(result->unknown1400, asset->unknown23A0);
			copy_same(result->unknown1468, asset->unknown2408);
			copy_same(result->unknown14C8, asset->unknown2468);
			copy_same(result->unknown1528, asset->unknown24C8);
			copy_same(result->unknown1548, asset->unknown24E8);
			result->unknown1598 = reinterpret_cast<target::GfxImage*>(asset->unknown2538);
			copy_same(result->unknown15A0, asset->unknown2540);
			copy_same(result->unknown15B8, asset->unknown2558);
			copy_same(result->unknown15E0, asset->unknown2580);
			copy_same(result->unknown1618, asset->unknown25B8); // TODO: 0x102 in IW9 fort, 0x10002 in JUP fort
			result->transientZoneCount = asset->transientZoneCount;
			std::memcpy(result->transientZones, asset->transientZones, sizeof(result->transientZones));

			copy_same(result->unknown4650, asset->unknown55D0);
			convert_unknown_5690(asset->unknown5690, result->unknown4710);
			convert_unknown_5e50(asset->unknown5E50, result->unknown4E80);
			copy_same(result->unknown4FD0, asset->unknown5F50);
			convert_dpvs_static(asset->dpvs, *result);
			return result;
		}
	}

	std::optional<packed_draw_verts> pack_draw_verts(const GfxWorld* world, const unsigned int zone_index, const GfxWorldTransientZone* zone)
	{
		const auto& verts = zone->drawVerts;
		const auto infos = reinterpret_cast<const GfxWorldSurface*>(world->surfaces.unknown68);
		const auto zones = reinterpret_cast<const unsigned short*>(world->surfaces.unknown88);
		const auto clusters = reinterpret_cast<const XSurfaceTriCluster*>(verts.unknown20);
		if (!infos || !zones || !clusters || !verts.indices)
		{
			return {};
		}

		std::vector<unsigned int> surfaces;
		for (auto i = 0u; i < world->surfaces.unknown0; i++)
		{
			if (zones[i] == zone_index && infos[i].clusterCount)
			{
				surfaces.push_back(i);
			}
		}
		std::ranges::sort(surfaces, {}, [&](const unsigned int i) { return infos[i].firstCluster; });

		const auto name = xhash_name(zone->name);
		packed_draw_verts result;
		result.clusters.resize(verts.unknown20Count);
		auto converted_count = 0u;
		for (const auto surface : surfaces)
		{
			const auto& info = infos[surface];
			const auto vert_base = static_cast<unsigned int>(result.vert_list.size());
			const auto packed_base = static_cast<unsigned int>(result.stream.size());
			for (auto c = info.firstCluster; c < info.firstCluster + info.clusterCount; c++)
			{
				if (c >= verts.unknown20Count)
				{
					ZONETOOL_ERROR("gfxworldtransientzone \"%s\": surface %u has cluster %u of %u", name.data(), surface, c, verts.unknown20Count);
					return {};
				}

				const auto& cluster = clusters[c];
				const auto first = info.baseIndex + 3u * cluster.triOffset;
				const auto last = first + 3u * cluster.triCount;
				if (last > verts.indexCount)
				{
					ZONETOOL_ERROR("gfxworldtransientzone \"%s\": cluster %u has indices %u..%u of %u", name.data(), c, first, last, verts.indexCount);
					return {};
				}

				std::vector<unsigned short> local;
				std::vector<unsigned int> indices;
				for (auto index = first; index < last; index++)
				{
					const auto vertex = verts.indices[index];
					auto found = std::ranges::find(local, vertex);
					if (found == local.end())
					{
						local.push_back(vertex);
						found = local.end() - 1;
					}
					indices.push_back(static_cast<unsigned int>(found - local.begin()));
				}

				if (local.size() > 0xFF || cluster.triCount > 0xFF)
				{
					ZONETOOL_ERROR("gfxworldtransientzone \"%s\": cluster %u has %zu vertices and %u triangles", name.data(), c, local.size(),
						static_cast<unsigned int>(cluster.triCount));
					return {};
				}

				auto& converted = result.clusters[c];
				converted.mins = cluster.mins;
				converted.maxs = cluster.maxs;
				std::memcpy(converted.cone, cluster.cone, sizeof(converted.cone));
				converted.vertListOffset = static_cast<unsigned int>(result.vert_list.size()) - vert_base;
				converted.triOffset = cluster.triOffset;
				converted.vertCount = static_cast<unsigned char>(local.size());
				converted.triCount = static_cast<unsigned char>(cluster.triCount);
				converted.packedIndexOffset = static_cast<unsigned int>(result.stream.size()) - packed_base;
				converted_count++;

				result.vert_list.insert(result.vert_list.end(), local.begin(), local.end());
				result.stream += xsurface::pack_cluster(indices, local.size());
			}

			result.surfaces[surface] = {vert_base, packed_base, static_cast<unsigned int>(result.stream.size()) - packed_base};
		}

		if (converted_count != verts.unknown20Count)
		{
			ZONETOOL_WARNING("gfxworldtransientzone \"%s\": %u of %u clusters belong to no surface", name.data(),
				verts.unknown20Count - converted_count, verts.unknown20Count);
		}
		return result;
	}

	void dump(GfxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::gfx_world_transient_zone::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE),
			target::get_asset_name(target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, converted));
	}

	void dump(GfxWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::gfx_world::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_GFXWORLD), target::get_asset_name(target::ASSET_TYPE_GFXWORLD, converted));
	}
}
