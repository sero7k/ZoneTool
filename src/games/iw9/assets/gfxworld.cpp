#include <std_include.hpp>
#include "gfxworld.hpp"
#include "gfxworldtransientzone.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_block_stream(Walk& walk, const XFileBlock block, T*& field, const std::uint32_t alignment, const std::size_t element_size, const std::size_t count)
		{
			walk.push_stream(block);
			walk_bytes(walk, field, element_size * count, alignment);
			if (block == XFILE_BLOCK_TEMP || block == XFILE_BLOCK_TEMP_PRELOAD)
			{
				auto& bytes = reinterpret_cast<std::uint8_t*&>(field);
				walk.keep_temp(bytes, element_size * count);
			}
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_gpu_buffer(Walk& walk, GfxWorldGpuBuffer& buffer)
		{
			walk_bytes(walk, buffer.data, 1 * ((buffer.flags & 0x80000000) ? buffer.size : 0), 127);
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
		void walk_probe_volumes(Walk& walk, GfxWorldProbeVolume*& field, const std::size_t count)
		{
			if (const auto volumes = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk_bytes(walk, volumes[i].unknown8, 4 * volumes[i].unknown0, 1);
				}
			}
		}

		template <typename Walk>
		void walk_dpvs_planes(Walk& walk, GfxWorldDpvsPlanes& planes)
		{
			walk_bytes(walk, planes.unknown10, 0x34 * planes.unknown10Count, 3);
			walk.array(planes.unknown18, planes.unknown18Count, 3);
			walk.array(planes.unknown20, planes.unknown20Count, 1);
		}

		template <typename Walk>
		void walk_surfaces(Walk& walk, GfxWorldSurfaces& surfaces)
		{
			walk_bytes(walk, surfaces.unknown58, 0x38 * surfaces.unknown10, 3);
			walk_bytes(walk, surfaces.unknown60, 4 * surfaces.unknown0, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, surfaces.unknown68, 3, 0x20, surfaces.unknown0);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, surfaces.unknown78, 3, 0x18, surfaces.unknown0);
			walk_bytes(walk, surfaces.unknown88, 2 * surfaces.unknown0, 1);
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, surfaces.unknown90, surfaces.unknownC);
			walk_block_stream(walk, XFILE_BLOCK_RUNTIME, surfaces.unknown98, 3, 4, surfaces.unknownC);
			walk_bytes(walk, surfaces.unknownA8, 0x10 * surfaces.unknown8, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, surfaces.unknownA0, 63, 0x80, surfaces.unknown8);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_12, surfaces.unknownB8, 63, 0x80, surfaces.unknown8);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_12, surfaces.unknownC0, 63, 0xC, surfaces.unknown0);

			auto& buffers = surfaces.unknownD0;
			walk_bytes(walk, buffers.unknown20, 4 * buffers.unknown8, 3);
			walk_bytes(walk, buffers.unknown28, 4 * buffers.unknownC, 3);

			walk_bytes(walk, surfaces.unknown108, 0x20 * surfaces.unknown104, 3);
			walk_bytes(walk, surfaces.unknown110, 0x30 * surfaces.unknown100, 7);
			walk_bytes(walk, surfaces.unknown118, 4 * ((surfaces.unknown100 + 0x1F) >> 5), 3);
			walk_bytes(walk, surfaces.unknown128, 0x14 * surfaces.unknown120, 3);
			walk_bytes(walk, surfaces.unknown138, 4 * surfaces.unknownC, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, surfaces.unknown140, 63, 0x10, surfaces.unknown130);
		}

		template <typename Walk>
		void walk_static_models(Walk& walk, GfxWorldStaticModels& smodels)
		{
			walk_bytes(walk, smodels.unknown50, 4 * smodels.unknown0, 1);

			if (const auto models = walk.array(smodels.unknown58, smodels.unknown4, 7))
			{
				for (auto i = 0u; i < smodels.unknown4; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, models[i].unknown0);
				}
			}

			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, smodels.unknown60, 3, 0xC, smodels.unknown10);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, smodels.unknown68, 3, 0x10, smodels.unknown8);
			walk_bytes(walk, smodels.unknown80, 1 * smodels.unknownC, 0);
			walk_bytes(walk, smodels.unknown88, 0x18 * smodels.unknown8, 3);
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, smodels.unknown90, smodels.unknown1C);
			walk_bytes(walk, smodels.unknown98, 8 * smodels.unknownC, 3);
			walk_bytes(walk, smodels.unknownA8, 0x18 * smodels.unknownC, 15);
			walk_bytes(walk, smodels.unknownB8, 8 * smodels.unknown18, 3);
			walk_bytes(walk, smodels.unknownC8, 0x20 * smodels.unknown0, 15);
			walk_block_stream(walk, XFILE_BLOCK_UNKNOWN_12, smodels.unknownE8, 3, 4, smodels.unknown14);
			walk_bytes(walk, smodels.unknownD8, 8 * smodels.unknown10, 3);
			walk_bytes(walk, smodels.unknownF8, 0x48 * smodels.unknown4, 3);
			walk_bytes(walk, smodels.unknown108, 4 * smodels.unknown0, 1);
			walk_bytes(walk, smodels.unknown120, 4 * smodels.unknown0, 3);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, smodels.unknown1330, 3, 0x10, smodels.unknown20);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, smodels.unknown1340, 3, 0x10, smodels.unknown24);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, smodels.unknown1350, 3, 0x50, smodels.unknown28);
			walk_bytes(walk, smodels.unknown1360, 0x18 * smodels.unknown20, 3);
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
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, data.unknown40, 3, 8, data.unknown38);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, data.unknown50, 3, 4, data.unknown38);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, data.unknown60, 3, 8, data.unknown5C);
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
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, images.unknown1A0, 0, 0x10, images.unknown198);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, images.unknown1B0, 0, 0x18, images.unknown1AC);
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxWorldReflectionProbes& probes)
		{
			walk_asset_array(walk, ASSET_TYPE_IMAGE, probes.unknown10, probes.unknown8);
			walk_bytes(walk, probes.unknown18, 0x34 * probes.unknown4, 3);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, probes.unknown28, probes.unknown20);
			walk_bytes(walk, probes.unknown38, 0x1C * probes.unknown30, 3);
			walk_block_stream(walk, XFILE_BLOCK_RUNTIME, probes.unknown40, 3, 0x28, probes.unknown30);
			walk_bytes(walk, probes.unknown50, 2 * probes.unknown48, 1);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, probes.unknown60, probes.unknown58);
			walk_bytes(walk, probes.unknown70, 0x9C * probes.unknown68, 3);
			walk_probe_volumes(walk, probes.unknown80, probes.unknown78);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, probes.unknown88, 3, 0x90, probes.unknown4);
		}

		template <typename Walk>
		void walk_unknown_1a60(Walk& walk, GfxWorld& asset)
		{
			if (const auto entries = walk.array(asset.unknown1A60, asset.unknown1A58, 7))
			{
				for (auto i = 0u; i < asset.unknown1A58; i++)
				{
					walk.push_stream(XFILE_BLOCK_VIRTUAL);
					walk_bytes(walk, entries[i].treeHeader, 0x40 * 1, 15);
					walk_bytes(walk, entries[i].topDownViewNodes, 0xC * entries[i].topDownViewNodeCount, 3);
					walk_bytes(walk, entries[i].internalNodes, 0x10 * entries[i].internalNodeCount, 3);
					walk.pop_stream();
				}
			}

			if (const auto entries = walk.array(asset.unknown1A70, asset.unknown1A68, 7))
			{
				for (auto i = 0u; i < asset.unknown1A68; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, entries[i].unknown58);
				}
			}
		}

		template <typename Walk>
		void walk_dpvs(Walk& walk, GfxWorldDpvsStatic& dpvs)
		{
			const auto has_slot = [](const std::size_t slot)
			{
				return slot < 4 || slot >= 36;
			};

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk_bytes(walk, dpvs.unknown38, 4 * (dpvs.unknownC > 0 ? dpvs.unknown0 : 0), 127);
			walk_bytes(walk, dpvs.unknown40, 1 * dpvs.unknownC, 0);

			for (std::size_t i = 0; i < std::size(dpvs.unknown48); i++)
			{
				walk_bytes(walk, dpvs.unknown48[i], 4 * (has_slot(i) ? dpvs.unknown0 : 0), 127);
			}

			for (std::size_t i = 0; i < std::size(dpvs.unknown248); i++)
			{
				walk_bytes(walk, dpvs.unknown248[i], 4 * (has_slot(i) ? dpvs.unknown4 : 0), 127);
			}

			walk_bytes(walk, dpvs.unknown448, 4 * dpvs.unknown8, 127);
			walk_bytes(walk, dpvs.unknown450, 4 * dpvs.unknown18, 127);
			walk_bytes(walk, dpvs.unknown458, 4 * dpvs.unknown1C, 127);
			walk_bytes(walk, dpvs.unknown460, 4 * dpvs.unknown2C, 127);
			walk_bytes(walk, dpvs.unknown468, 4 * dpvs.unknown30, 127);
			walk_bytes(walk, dpvs.unknown470, 4 * dpvs.unknown34, 127);
			walk_bytes(walk, dpvs.unknown478, 4 * dpvs.unknown4, 127);
			walk_bytes(walk, dpvs.unknown480, 4 * dpvs.unknown14 * dpvs.unknown10, 127);
			walk_bytes(walk, dpvs.unknown488, 4 * dpvs.unknown20, 3);
			walk_bytes(walk, dpvs.unknown490, 4 * dpvs.unknown24, 3);
			walk_bytes(walk, dpvs.unknown498, 4 * dpvs.unknown28, 3);
			walk_bytes(walk, dpvs.unknown4C0, 4 * dpvs.unknown4A0, 3);
			walk_bytes(walk, dpvs.unknown4C8, 4 * dpvs.unknown4A4, 3);
			walk_bytes(walk, dpvs.unknown4D0, 4 * dpvs.unknown4B0, 3);
			walk_bytes(walk, dpvs.unknown4D8, 4 * dpvs.unknown4B4, 3);
			walk_bytes(walk, dpvs.unknown4E0, 4 * dpvs.unknown4B8, 3);
			walk_bytes(walk, dpvs.unknown4E8, 4 * dpvs.unknown4BC, 3);

			for (std::size_t i = 0; i < std::size(dpvs.unknown618); i++)
			{
				walk_bytes(walk, dpvs.unknown618[i], 2 * (i != 3 ? dpvs.unknown4A8 : 0), 1);
				walk_bytes(walk, dpvs.unknown740[i], 2 * (i != 3 ? dpvs.unknown4AC : 0), 1);
			}

			walk_bytes(walk, dpvs.unknown870, 2 * dpvs.unknown4A8, 1);
			walk_bytes(walk, dpvs.unknown878, 0x10 * dpvs.unknown4A8, 3);
			walk_bytes(walk, dpvs.unknown880, 0xC * dpvs.unknown4AC, 3);
			walk.pop_stream();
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
			walk_bytes(walk, data.unknown28, 0x20 * data.unknown0, 3);
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, data.unknown30, 3, 0x28, data.unknown0);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, data.unknown40, 1, 2, 0x600);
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
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, data.unknown10, data.unknown0);
			walk_asset_array(walk, ASSET_TYPE_DECAL_VOLUME_MASK, data.unknown18, data.unknown4);
			walk_bytes(walk, data.unknown20, 8 * data.unknown8, 3);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, data.unknown28, 3, 4, data.unknown0 + data.unknown4);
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
			walk_block_stream(walk, XFILE_BLOCK_TEMP_PRELOAD, data.unknown10, 0, 1, data.unknown0);
			walk_bytes(walk, data.unknown60, 4 * data.unknown4, 3);
			walk_bytes(walk, data.unknown68, 4 * data.unknown8, 3);
			walk_bytes(walk, data.unknown70, 0xC * data.unknownC, 3);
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
			walk_bytes(walk, data.unknown550, 2 * data.unknown548, 1);
			walk_bytes(walk, data.unknown560, 0x58 * data.unknown558, 7);
			walk_bytes(walk, data.unknown570, 0xA4 * data.unknown568, 3);
			walk_bytes(walk, data.unknown580, 0x1BA * data.unknown578, 1);
			walk_block_stream(walk, XFILE_BLOCK_VIRTUAL, data.unknown590, 3, 0x290, data.unknown588);
			walk_bytes(walk, data.unknown5A0, 0xB4 * data.unknown588, 3);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown5A8);
			walk.asset(ASSET_TYPE_IMAGE, data.unknown5B0);
			walk_bytes(walk, data.unknown5C0, 0x20 * data.unknown5B8, 3);
			walk_bytes(walk, data.unknown5D0, 0x2C * data.unknown5C8, 3);
			walk_unknown_5ce0(walk, data.unknown5D8);

			for (auto& entry : data.unknown5F0)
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
			walk_cells(walk, asset.unknown1540.unknown38);
			walk_bytes(walk, asset.unknown15C8.lightmapTransientIndex, 4 * asset.unknown15C8.lightmapCount, 3);
			walk_lightset(walk, asset.lightset);
			walk_images_17d0(walk, asset.unknown17D0);
			walk_bytes(walk, asset.unknown1998, 0x40 * asset.unknown1990, 63);
			walk_reflection_probes(walk, asset.reflectionProbes);

			walk.asset(ASSET_TYPE_IMAGE, asset.iesProfiles.lookupImage);
			walk_bytes(walk, asset.iesProfiles.profiles, 0x10 * asset.iesProfiles.profileCount, 3);

			walk_unknown_1a60(walk, asset);
			walk_dpvs(walk, asset.dpvs);

			walk_bytes(walk, asset.unknown2308, 0x20 * asset.unknown2300, 3);
			walk_bytes(walk, asset.unknown2318, 2 * asset.unknown2310, 1);

			if (const auto entries = walk.array(asset.unknown2328, asset.unknown1540.primaryLightCount, 7))
			{
				for (auto i = 0u; i < asset.unknown1540.primaryLightCount; i++)
				{
					walk_bytes(walk, entries[i].unknown8, 2 * entries[i].unknown0, 1);
					walk_bytes(walk, entries[i].unknown10, 4 * entries[i].unknown2, 3);
				}
			}

			walk_light_tree(walk, asset.lightTree);
			walk_umbra(walk, asset.umbra);
			walk_unknown_23a0(walk, asset.unknown23A0);
			walk_unknown_2408(walk, asset.unknown2408);
			walk_unknown_2408(walk, asset.unknown2468);

			walk.asset(ASSET_TYPE_MATERIAL, asset.unknown24C8.unknown8);
			walk.asset(ASSET_TYPE_IMAGE, asset.unknown24C8.unknown10);
			walk.asset(ASSET_TYPE_WATERSYSTEM, asset.unknown24C8.unknown18);

			walk_unknown_24e8(walk, asset.unknown24E8);
			walk.asset(ASSET_TYPE_IMAGE, asset.unknown2538);
			walk_unknown_2558(walk, asset.unknown2558);
			walk_unknown_2580(walk, asset.unknown2580);

			for (auto& zone : asset.transientZones)
			{
				walk.asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, zone);
			}

			walk_probe_volumes(walk, asset.unknown55C0.unknown8, asset.unknown55C0.unknown4);
			walk_unknown_55d0(walk, asset.unknown55D0);
			walk_unknown_5690(walk, asset.unknown5690);
			walk_unknown_5708(walk, asset.unknown5708);
			walk_unknown_5e50(walk, asset.unknown5E50);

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
