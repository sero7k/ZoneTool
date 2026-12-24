#include <std_include.hpp>
#include "gfxworld.hpp"
#include "gfxworldtransientzone.hpp"
#include "../xpak.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_block_stream(Walk& walk, const XFileBlock block, T*& field, const std::uint32_t alignment, const std::size_t element_size, const std::size_t count)
		{
			walk.push_stream(block);
			walk_bytes(walk, field, element_size * count, alignment);
			walk.pop_stream();
		}

		template <typename Walk, typename T>
		void walk_block_assets(Walk& walk, const XFileBlock block, const XAssetType type, T**& field, const std::size_t count)
		{
			walk.push_stream(block);
			walk_asset_array(walk, type, field, count);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_gpu_buffer(Walk& walk, GfxWorldGpuBuffer& buffer)
		{
			walk_bytes(walk, buffer.data, 1 * ((buffer.flags & 0x80000000) ? buffer.size : 0), 127);

			if constexpr (std::is_same_v<std::remove_cvref_t<Walk>, depend_walk>)
			{
				if (!(buffer.flags & 0x80000000))
				{
					xpak::add_build_entry(buffer.size | (static_cast<std::uint64_t>(buffer.flags) << 32));
				}
			}
		}

		template <typename Walk>
		void walk_gpu_buffers(Walk& walk, GfxWorldGpuBuffer*& field, const std::size_t count)
		{
			if (const auto buffers = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk_gpu_buffer(walk, buffers[i]);
				}
			}
		}

		template <typename Walk>
		void walk_dpvs_planes(Walk& walk, GfxWorldDpvsPlanes& planes)
		{
			walk_bytes(walk, planes.nodes, 0x44 * planes.nodeCount, 3);
			walk.array(planes.surfaceIndices, planes.surfaceIndexCount, 3);
			walk.array(planes.smodelIndices, planes.smodelIndexCount, 1);

			for (auto& list : planes.lists)
			{
				walk.array(list.data, list.count, 1);
			}
		}

		template <typename Walk>
		void walk_surfaces(Walk& walk, GfxWorldSurfaces& surfaces)
		{
			const auto block = XFILE_BLOCK_UNKNOWN_3;
			walk_block_stream(walk, block, surfaces.surfaceGroups, 3, 0x38, surfaces.surfaceGroupCount);
			walk_block_stream(walk, block, surfaces.surfaceIndices, 3, 4, surfaces.count);
			walk_block_stream(walk, block, surfaces.surfaces, 3, 0x28, surfaces.count);
			walk_block_stream(walk, block, surfaces.surfaceBounds, 3, 0x18, surfaces.count);
			walk_block_stream(walk, block, surfaces.surfaceTransientZones, 1, 2, surfaces.count);
			walk_block_assets(walk, block, ASSET_TYPE_MATERIAL, surfaces.materials, surfaces.materialCount);
			walk_block_stream(walk, block, surfaces.vertexQuantization, 3, 0x10, surfaces.ugbSurfDataCount);
			walk_block_stream(walk, block, surfaces.ugbSurfData, 63, 0x80, surfaces.ugbSurfDataCount);
			walk_block_stream(walk, block, surfaces.unknownD8.unknown20, 3, 4, surfaces.unknownD8.unknown8);
			walk_block_stream(walk, block, surfaces.unknownD8.unknown28, 3, 4, surfaces.unknownD8.unknownC);
			walk_block_stream(walk, block, surfaces.unknown110, 3, 0x20, surfaces.unknown10C);
			walk_block_stream(walk, block, surfaces.unknown118, 7, 0x30, surfaces.unknown108);
			walk_block_stream(walk, block, surfaces.unknown120, 3, 4, (surfaces.unknown108 + 0x1F) >> 5);
			walk_block_stream(walk, block, surfaces.unknown130, 3, 0x28, surfaces.unknown128);
			walk_block_stream(walk, block, surfaces.unknown140, 3, 0x10, surfaces.unknown13C);
			walk_block_stream(walk, block, surfaces.unknown148, 3, 4, surfaces.unknown128);
			walk_block_stream(walk, block, surfaces.materialFlags, 3, 4, surfaces.materialCount);
			walk_block_stream(walk, block, surfaces.unknown160, 63, 0x10, surfaces.unknown150);
		}

		template <typename Walk>
		void walk_static_models(Walk& walk, GfxWorldStaticModels& smodels)
		{
			const auto block = XFILE_BLOCK_UNKNOWN_3;
			walk_block_stream(walk, block, smodels.surfaces, 1, 4, smodels.surfaceCount);

			walk.push_stream(block);
			if (const auto models = walk.array(smodels.models, smodels.modelCount, 7))
			{
				for (auto i = 0u; i < smodels.modelCount; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, models[i].unknown0);
				}
			}
			walk.pop_stream();

			walk_block_stream(walk, block, smodels.clutterCollections, 3, 0xC, smodels.clutterCollectionCount);
			walk_block_stream(walk, block, smodels.collections, 3, 0x10, smodels.collectionCount);
			walk_block_stream(walk, block, smodels.instanceFlags, 0, 1, smodels.instanceCount);
			walk_block_stream(walk, block, smodels.collectionBounds, 3, 0x18, smodels.collectionCount);
			walk_block_assets(walk, block, ASSET_TYPE_MATERIAL, smodels.materials, smodels.materialCount);
			walk_block_stream(walk, block, smodels.modelStaticIndirection, 3, 8, smodels.instanceCount);
			walk_block_stream(walk, block, smodels.smodelInstanceData, 15, 0x18, smodels.instanceCount);
			walk_block_stream(walk, block, smodels.lmapTransforms, 3, 8, smodels.lmapTransformsCount);
			walk_block_stream(walk, block, smodels.smodelSurfData, 15, 0x20, smodels.surfaceCount);
			walk_block_stream(walk, block, smodels.clutterCollectionGPUData, 3, 8, smodels.clutterCollectionCount);
			walk_block_stream(walk, block, smodels.smodelExpansionData, 3, 0x48, smodels.modelCount);
			walk_block_stream(walk, block, smodels.smodelSurfMatIndirection, 1, 4, smodels.surfaceCount);
			walk_block_stream(walk, block, smodels.smodelSurfUGBIndirection, 3, 4, smodels.surfaceCount);
			walk_block_stream(walk, block, smodels.palettes, 3, 0x2D00, 1);
			walk_block_stream(walk, block, smodels.runtimeQueue0, 3, 0x14, smodels.runtimeQueue0Count);
			walk_block_stream(walk, block, smodels.runtimeQueue1, 3, 0x14, smodels.runtimeQueue1Count);
			walk_block_stream(walk, block, smodels.runtimeQueue2, 3, 0x54, smodels.runtimeQueue2Count);
			walk_block_stream(walk, block, smodels.unknown170, 3, 0x18, smodels.runtimeQueue0Count);
		}

		template <typename Walk>
		void walk_cells(Walk& walk, GfxWorldCellData& cells)
		{
			walk_bytes(walk, cells.unknown10, 4 * cells.unknown0, 3);
			walk_bytes(walk, cells.unknown18, 4 * cells.unknown0, 3);
			walk_bytes(walk, cells.unknown20, 2 * cells.unknown0, 1);
			walk_bytes(walk, cells.unknown28, 2 * cells.unknown0, 1);
			walk_bytes(walk, cells.unknown30, 2 * cells.unknown4, 3);
			walk_bytes(walk, cells.unknown38, 8 * cells.unknown8, 3);
			walk_bytes(walk, cells.unknown48, 0x18 * cells.unknown0, 3);
		}

		template <typename Walk>
		void walk_lightmap_data(Walk& walk, GfxWorldLightmapData& data)
		{
			walk_bytes(walk, data.unknown8, 0x18 * data.unknown0, 3);
			walk_bytes(walk, data.unknown18, 2 * data.unknown10, 1);
			walk_bytes(walk, data.unknown28, 2 * data.unknown20, 1);
			walk_bytes(walk, data.unknown30, 4 * (data.unknown20 + (data.unknown20 != 0)), 3);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown40, 3, 8, data.unknown38);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown50, 3, 4, data.unknown38);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown60, 3, 8, data.unknown5C);
			walk_bytes(walk, data.unknown70, 2 * data.unknown6C, 1);
			walk_bytes(walk, data.unknown80, 4 * data.unknown6C, 3);
			walk_bytes(walk, data.unknown90, 8 * data.unknown0, 3);
		}

		template <typename Walk>
		void walk_lightset(Walk& walk, GfxWorldLightset& lightset)
		{
			walk_bytes(walk, lightset.unknown8, 0x20 * lightset.unknown0, 3);
			walk_bytes(walk, lightset.unknown18, 0x1C * lightset.unknown10, 3);
			walk_bytes(walk, lightset.unknown28, 4 * lightset.unknown20, 3);
			walk_bytes(walk, lightset.unknown38, 0x20 * lightset.unknown30, 3);
			walk_bytes(walk, lightset.unknown48, 4 * lightset.unknown40, 1);
			walk_lightmap_data(walk, lightset.unknown50);
			walk_light_grid_probe_data(walk, lightset.unknownF8);
			walk_light_grid_probe_data(walk, lightset.unknown170);
		}

		template <typename Walk>
		void walk_images_17d0(Walk& walk, GfxWorldImages17D0& images)
		{
			walk.asset(ASSET_TYPE_IMAGE, images.unknown0);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown8);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown10);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown18);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown180);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown188);
			walk.asset(ASSET_TYPE_IMAGE, images.unknown190);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown1A0, 0, 0x10, images.unknown198);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown1B0, 0, 0x18, images.unknown1AC);
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxWorldReflectionProbes& probes)
		{
			const auto block = XFILE_BLOCK_UNKNOWN_3;
			walk_block_assets(walk, block, ASSET_TYPE_IMAGE, probes.unknown10, probes.unknown8);
			walk_block_stream(walk, block, probes.unknown18, 3, 0x34, probes.unknown4);
			walk_block_stream(walk, block, probes.unknown28, 3, 0x1C, probes.unknown20);
			walk_block_stream(walk, block, probes.unknown30, 3, 0x28, probes.unknown20);
			walk_block_stream(walk, block, probes.unknown40, 1, 2, probes.unknown38);
			walk_block_assets(walk, block, ASSET_TYPE_IMAGE, probes.unknown50, probes.unknown48);
			walk_block_stream(walk, block, probes.unknown60, 3, 0xF4, probes.unknown58);

			if (const auto volumes = walk.array(probes.unknown70, probes.unknown68, 7))
			{
				for (auto i = 0u; i < probes.unknown68; i++)
				{
					walk_bytes(walk, volumes[i].unknown8, 4 * volumes[i].unknown0, 1);
				}
			}

			walk_block_stream(walk, block, probes.unknown78, 3, 0x90, probes.unknown4);
		}

		template <typename Walk>
		void walk_voxel_trees(Walk& walk, GfxWorld& asset)
		{
			if (const auto entries = walk.array(asset.unknown8A0, asset.unknown898, 7))
			{
				for (auto i = 0u; i < asset.unknown898; i++)
				{
					walk_bytes(walk, entries[i].treeHeader, 0x40 * 1, 15);
					walk_bytes(walk, entries[i].topDownViewNodes, 0xC * entries[i].topDownViewNodeCount, 3);
					walk_bytes(walk, entries[i].internalNodes, 0x10 * entries[i].internalNodeCount, 3);
				}
			}

			if (const auto entries = walk.array(asset.heightfields, asset.heightfieldCount, 7))
			{
				for (auto i = 0u; i < asset.heightfieldCount; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, entries[i].unknown58);
				}
			}

			if (const auto entries = walk.array(asset.unknown8C0, asset.unknown8B8, 7))
			{
				for (auto i = 0u; i < asset.unknown8B8; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, entries[i].unknown58);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_1358(Walk& walk, GfxWorldUnknown1358& data)
		{
			walk_bytes(walk, data.unknown8, 0x14 * data.unknown0, 3);
			walk_bytes(walk, data.unknown18, 2 * data.unknown10, 1);
			walk_bytes(walk, data.unknown28, 2 * data.unknown20, 1);
			walk_bytes(walk, data.unknown38, 0x20 * data.unknown30, 3);
		}

		template <typename Walk>
		void walk_unknown_13a0(Walk& walk, GfxWorldUnknown13A0& data)
		{
			const auto block = XFILE_BLOCK_UNKNOWN_3;
			walk_block_stream(walk, block, data.unknown10, 1, 2, data.unknown0);
			walk_block_stream(walk, block, data.unknown18, 3, 4, data.unknown4);
			walk_block_stream(walk, block, data.unknown20, 3, 0x14, data.unknown8);
			walk_block_stream(walk, block, data.unknown30, 3, 4, data.unknown28);
		}

		template <typename Walk>
		void walk_light_tree(Walk& walk, GfxWorldLightTree& tree)
		{
			walk_bytes(walk, tree.nodes, 8 * tree.nodeCount, 3);
			walk_bytes(walk, tree.leaves, 4 * tree.leafCount, 63);
			walk_bytes(walk, tree.lightIndices, 2 * tree.lightIndexCount, 1);
		}

		template <typename Walk>
		void walk_umbra(Walk& walk, GfxWorldUmbra& umbra)
		{
			walk_bytes(walk, umbra.gates, 0x20 * umbra.gateCount, 3);
			walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, umbra.tomes, umbra.tomeCount);

			const auto data = walk.array(umbra.unknown20, 1, 7);
			if (!data)
			{
				return;
			}

			walk_bytes(walk, data->unknown8, 4 * data->unknown0, 3);
			walk_bytes(walk, data->unknown10, 2 * data->unknown0, 1);
			walk_bytes(walk, data->unknown20, 0x18 * data->unknown18, 3);

			for (auto& entry : data->unknown28)
			{
				walk_bytes(walk, entry.unknown8, 2 * entry.unknown0, 1);
			}

			if (const auto runtime = walk.array(data->unknown10B0, 1, 7))
			{
				walk.push_stream(XFILE_BLOCK_RUNTIME);
				walk_bytes(walk, runtime->unknown8, 4 * runtime->unknown0, 3);
				walk_bytes(walk, runtime->unknown18, 2 * runtime->unknown10, 1);
				walk_bytes(walk, runtime->unknown28, 2 * runtime->unknown20, 1);
				walk_bytes(walk, runtime->unknown38, 4 * runtime->unknown30, 1);
				walk_bytes(walk, runtime->unknown48, 4 * runtime->unknown40, 1);
				walk_bytes(walk, runtime->unknown58, 4 * runtime->unknown50, 1);
				walk.pop_stream();
			}
		}

		template <typename Walk>
		void walk_unknown_23a0(Walk& walk, GfxWorldUnknown23A0& data)
		{
			if (const auto entries = walk.array(data.unknown0, data.unknown18, 7))
			{
				for (auto i = 0u; i < data.unknown18; i++)
				{
					walk_gpu_buffer(walk, entries[i].unknown0);
					walk_bytes(walk, entries[i].unknown10, 8 * (entries[i].unknown1E + entries[i].unknown1C), 3);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, data.unknown8, data.unknown1C);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, data.unknown10, data.unknown20);

			walk_gpu_buffer(walk, data.unknown28.unknown0);
			walk_bytes(walk, data.unknown28.unknown10, 8 * (data.unknown28.unknown1A + data.unknown28.unknown18), 3);
		}

		template <typename Walk>
		void walk_unknown_2408(Walk& walk, GfxWorldUnknown2408& data)
		{
			walk_gpu_buffers(walk, data.unknown0, data.unknown44);
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, data.unknown8, data.unknown4C);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, data.unknown10, data.unknown50);
			walk_asset_array(walk, ASSET_TYPE_XMODEL, data.unknown18, data.unknown54);
			walk_bytes(walk, data.unknown20, 2 * data.unknown58, 1);
		}

		template <typename Walk>
		void walk_unknown_24e8(Walk& walk, GfxWorldUnknown24E8& data)
		{
			walk_bytes(walk, data.unknown8.unknown0, 4 * data.unknown8.unknown8, 3);
			walk_bytes(walk, data.unknown18.unknown0, 4 * data.unknown18.unknown8, 3);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown28, 3, 0x20, data.unknown0);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown30, 3, 0x28, data.unknown0);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown40, 1, 1, 0xC00);
		}

		template <typename Walk>
		void walk_unknown_2558(Walk& walk, GfxWorldUnknown2558& data)
		{
			walk_bytes(walk, data.unknown10, 0x14 * data.unknown0, 3);
			walk_bytes(walk, data.unknown18, 0x10 * data.unknown4, 3);
			walk_bytes(walk, data.unknown20, 0x80 * data.unknown8, 0);
		}

		template <typename Walk>
		void walk_unknown_2580(Walk& walk, GfxWorldUnknown2580& data)
		{
			const auto block = XFILE_BLOCK_UNKNOWN_3;
			walk_block_assets(walk, block, ASSET_TYPE_MATERIAL, data.unknown10, data.unknown0);
			walk_block_assets(walk, block, ASSET_TYPE_DECAL_VOLUME_MASK, data.unknown18, data.unknown4);
			walk_block_stream(walk, block, data.unknown20, 3, 8, data.unknown8);
			walk_block_stream(walk, block, data.unknown28, 3, 4, data.unknown0 + data.unknown4);
		}

		template <typename Walk>
		void walk_unknown_4620(Walk& walk, GfxWorldUnknown4620& data)
		{
			if (const auto entries = walk.array(data.unknown8, data.unknown4, 7))
			{
				for (auto i = 0u; i < data.unknown4; i++)
				{
					walk_bytes(walk, entries[i].unknown8, 4 * entries[i].unknown0, 1);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_55d0(Walk& walk, GfxWorldUnknown55D0& data)
		{
			walk.asset(ASSET_TYPE_IMAGE, data.unknown8.unknown8);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown8.unknown10);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown8.unknown18);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown30.unknown8);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown30.unknown10);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown30.unknown18);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown30.unknown20);
			walk_bytes(walk, data.unknown60, 0x10 * data.unknown58, 3);
			walk_bytes(walk, data.unknown68, 0x3C * data.unknown58, 3);
			walk_light_tree(walk, data.unknown78);
		}

		template <typename Walk>
		void walk_unknown_5690(Walk& walk, GfxWorldUnknown5690& data)
		{
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, 0, 1, data.unknown0);
			walk_bytes(walk, data.unknown58, 4 * data.unknown4, 3);
			walk_bytes(walk, data.unknown60, 4 * data.unknown8, 3);
			walk_bytes(walk, data.unknown68, 0xC * data.unknownC, 3);
		}

		template <typename Walk>
		void walk_unknown_5ce0(Walk& walk, GfxWorldUnknown5CE0& data)
		{
			walk_bytes(walk, data.unknown8, 0x80 * data.unknown0, 0);
			walk_bytes(walk, data.unknown10, 4 * data.unknown0, 3);
		}

		template <typename Walk>
		void walk_unknown_5708(Walk& walk, GfxWorldUnknown5708& data)
		{
			walk_bytes(walk, data.unknown500, 2 * data.unknown4F8, 1);
			walk_bytes(walk, data.unknown510, 0x50 * data.unknown508, 7);
			walk_bytes(walk, data.unknown520, 0xA4 * data.unknown518, 3);
			walk_bytes(walk, data.unknown530, 0x1BA * data.unknown528, 1);
			walk_bytes(walk, data.unknown540, 0x20 * data.unknown538, 7);
			walk_bytes(walk, data.unknown550, 0x6B80 * data.unknown548, 3);
			walk_bytes(walk, data.unknown560, 0x290 * data.unknown558, 3);
			walk_bytes(walk, data.unknown570, 0xB4 * data.unknown558, 3);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown578);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown580);
			walk_bytes(walk, data.unknown590, 0x20 * data.unknown588, 3);
			walk_bytes(walk, data.unknown5A0, 0x60 * data.unknown598, 3);
			walk_bytes(walk, data.unknown5B0, 0x2C * data.unknown5A8, 3);
			walk_bytes(walk, data.unknown5C0, 0x28 * data.unknown5B8, 3);
			walk_unknown_5ce0(walk, data.unknown5C8);

			for (auto& entry : data.unknown5E0)
			{
				walk_unknown_5ce0(walk, entry);
			}
		}

		template <typename Walk>
		void walk_unknown_5e50(Walk& walk, GfxWorldUnknown5E50& data)
		{
			if (const auto entries = walk.array(data.unknown0, data.unknown8, 7))
			{
				for (auto i = 0u; i < data.unknown8; i++)
				{
					walk_bytes(walk, entries[i].unknown0, 0xC * entries[i].unknown30, 3);
					walk_bytes(walk, entries[i].unknown8, 6 * entries[i].unknown34, 1);
					walk_bytes(walk, entries[i].unknown10, 2 * entries[i].unknown32, 1);
				}
			}

			for (auto& entry : data.unknown10)
			{
				walk_bytes(walk, entry.unknown0, 1 * entry.unknown18, 0);
				walk_bytes(walk, entry.unknown8, 4 * entry.unknown1C, 3);
				walk_bytes(walk, entry.unknown10, 4 * entry.unknown20, 3);
			}
		}

		template <typename Walk>
		void walk_gfx_world(Walk walk, GfxWorld& asset)
		{
			walk.string(asset.baseName);
			walk_dpvs_planes(walk, asset.dpvsPlanes);
			walk_surfaces(walk, asset.surfaces);
			walk_static_models(walk, asset.smodels);
			walk_cells(walk, asset.cells.unknown38);
			walk_bytes(walk, asset.unknown438.lightmapTransientIndex, 4 * asset.unknown438.lightmapCount, 3);
			walk_lightset(walk, asset.lightset);
			walk_images_17d0(walk, asset.unknown640);
			walk_bytes(walk, asset.outdoorLookupMatrices, 0x40 * asset.outdoorLookupMatrixCount, 63);
			walk_reflection_probes(walk, asset.reflectionProbes);
			walk_voxel_trees(walk, asset);
			walk_unknown_1358(walk, asset.unknown1358);
			walk_unknown_13a0(walk, asset.unknown13A0);
			walk_umbra(walk, asset.umbra);
			walk_unknown_23a0(walk, asset.unknown1400);
			walk_unknown_2408(walk, asset.unknown1468);
			walk_unknown_2408(walk, asset.unknown14C8);

			walk.asset(ASSET_TYPE_MATERIAL, asset.unknown1528.unknown8);
			walk.asset(ASSET_TYPE_IMAGE, asset.unknown1528.unknown10);
			walk.asset(ASSET_TYPE_WATERSYSTEM, asset.unknown1528.unknown18);

			walk_unknown_24e8(walk, asset.unknown1548);
			walk.asset(ASSET_TYPE_IMAGE, asset.unknown1598);
			walk_unknown_2558(walk, asset.unknown15B8);
			walk_unknown_2580(walk, asset.unknown15E0);

			for (auto& zone : asset.transientZones)
			{
				walk.asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, zone);
			}

			walk_unknown_4620(walk, asset.unknown4620);
			walk.asset(ASSET_TYPE_VOLUMETRICHEIGHTMAP, asset.volumetricHeightmap);
			walk_unknown_55d0(walk, asset.unknown4650);
			walk_unknown_5690(walk, asset.unknown4710);
			walk_unknown_5708(walk, asset.unknown4780);
			walk_unknown_5e50(walk, asset.unknown4E80);
		}
	}

	void gfx_world::read(zone_reader& reader, GfxWorld* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_gfx_world(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void gfx_world::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_gfx_world(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void gfx_world::dump(GfxWorld* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("gfxworld\\"s + asset_file_name(xhash_name(asset->name)) + ".gfxworldb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_gfx_world(dump_walk{dump}, *asset);
		dump.close();
	}

	GfxWorld* gfx_world::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("gfxworld\\"s + asset_file_name(name) + ".gfxworldb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing gfxworld \"%s\"...", name.data());

		auto* asset = read.read_single<GfxWorld>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_gfx_world(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void gfx_world::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<GfxWorld>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
		if (this->asset_ && this->asset_->baseName)
		{
			this->asset_->baseName = mem->duplicate_string(renamed_text_name(this->asset_->baseName));
		}
	}

	void gfx_world::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_gfx_world(depend_walk{zone}, *this->asset_);
		}
	}

	std::string gfx_world::name()
	{
		return this->name_;
	}

	std::int32_t gfx_world::type()
	{
		return ASSET_TYPE_GFXWORLD;
	}
}
