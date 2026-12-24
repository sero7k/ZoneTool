#include <std_include.hpp>
#include "gfxworld.hpp"

namespace zonetool::t10
{
	namespace
	{
		template <typename Walk, typename T>
		T* walk_block(Walk& walk, const XFileBlock block, T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			walk.push_stream(block);
			const auto data = walk.array(field, count, alignment);
			walk.pop_stream();
			return data;
		}

		template <typename Walk, typename T>
		T* walk_block_keyed(Walk& walk, const XFileBlock block, T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			walk.push_stream(block);
			const auto data = walk.keyed(field, count, alignment);
			walk.pop_stream();
			return data;
		}

		template <typename Walk, typename T>
		void walk_block_assets(Walk& walk, const XFileBlock block, const XAssetType type, T**& field, const std::size_t count)
		{
			walk.push_stream(block);
			walk_asset_array(walk, type, field, count);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_load_defs(Walk& walk, GfxShaderLoadDef*& field, const std::size_t count) // sub_28ABE70
		{
			if (const auto defs = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk_resident_load_def(walk, defs[i]);
				}
			}
		}

		template <typename Walk>
		void walk_dpvs_planes(Walk& walk, GfxWorldDpvsPlanes& planes) // sub_2878400
		{
			walk.array(planes.nodes, planes.nodeCount * 0x38, 3);
			walk.array(planes.surfaceIndices, planes.surfaceIndexCount, 3);
			walk.array(planes.smodelIndices, planes.smodelIndexCount, 1);
			walk.array(planes.unknown28, planes.nodeCount * 0x10, 1);

			for (auto& list : planes.lists)
			{
				walk.array(list.data, list.count, 1);
			}
		}

		template <typename Walk>
		void walk_surfaces(Walk& walk, GfxWorldSurfaces& surfaces) // sub_287A0C0
		{
			const auto count = surfaces.count;
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceGroups, surfaces.surfaceGroupCount * 0x3C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceIndices, count, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.surfaces, count * 0x28, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.surfaceBounds, count * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceTransientZones, count, 1);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, surfaces.materials, surfaces.materialCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownB0, surfaces.unknownB0Size, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.vertexQuantization, surfaces.ugbSurfDataCount * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, surfaces.ugbSurfData, surfaces.ugbSurfDataCount * 0x80, 63);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownF0.unknown20, surfaces.unknownF0.unknown8Count, 3); // sub_287A780
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownF0.unknown28, surfaces.unknownF0.unknownCCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown128, surfaces.unknown124Count * 0x20, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown130, surfaces.unknown120Count * 0x30, 7);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown138, (surfaces.unknown120Count + 0x1F) >> 5, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.unknown148, surfaces.unknown140Count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown158, surfaces.unknown154Count * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown160, surfaces.unknown140Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.materialFlags, surfaces.materialCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, surfaces.unknown178, surfaces.unknown16CCount * 0x10, 63);
		}

		template <typename Walk>
		void walk_static_models(Walk& walk, GfxWorldStaticModels& smodels) // sub_2879260
		{
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.surfaces, smodels.surfaceCount, 1);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			if (const auto models = walk.array(smodels.models, smodels.modelCount, 7))
			{
				for (auto i = 0u; i < smodels.modelCount; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, models[i].model);
				}
			}
			walk.pop_stream();

			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.clutterCollections, smodels.clutterCollectionCount * 0xC, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.collections, smodels.collectionCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.instanceFlags, smodels.instanceCount, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.collectionBounds, smodels.collectionCount * 0x18, 3);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, smodels.materials, smodels.materialCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.modelStaticIndirection, smodels.instanceCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelInstanceData, smodels.instanceCount * 0x18, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknownE8, smodels.unknown18Count * 0xA, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelSurfData, smodels.surfaceCount * 0x20, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown108, smodels.clutterCollectionCount * 8, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.smodelExpansionData, smodels.modelCount, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown54F0, smodels.unknown34Count * 0xA8, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown5500, smodels.unknown38Count, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.smodelSurfMatIndirection, smodels.surfaceCount, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown148, smodels.unknown20Size, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelSurfUGBIndirection, smodels.surfaceCount, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.palettes, 0x5310, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown5490, smodels.runtimeQueue0Count * 0x14, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown54A0, smodels.runtimeQueue1Count * 0x14, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown54B0, smodels.runtimeQueue2Count * 0x58, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown54C0, smodels.runtimeQueue0Count * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.unknown54D0, smodels.unknown3CCount * 0xC, 3);
			walk_block_keyed(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown54E0, smodels.unknown54D8Count * 0x60, 3);

			if (const auto lists = walk.array(smodels.blobLists, smodels.blobListCount, 7))
			{
				for (auto i = 0u; i < smodels.blobListCount; i++)
				{
					if (const auto blobs = walk.keyed(lists[i].blobs, lists[i].blobCount, 7))
					{
						for (auto j = 0u; j < lists[i].blobCount; j++)
						{
							walk_data_blob(walk, blobs[j].blob);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_lights(Walk& walk, GfxWorldData& world) // sub_2874480
		{
			if (const auto lights = walk.array(world.lights, world.lightCount, 7))
			{
				for (auto i = 0u; i < world.lightCount; i++)
				{
					walk.array(lights[i].unknown0, 0x48, 3);
					walk.asset(ASSET_TYPE_LIGHT_DEF, lights[i].lightDef);
					walk.asset(ASSET_TYPE_GOBO, lights[i].gobo);
					walk.array(lights[i].unknown18, 0x40, 3);
				}
			}
		}

		template <typename Walk>
		void walk_cells(Walk& walk, GfxWorldCellData& cells) // sub_28734D0
		{
			walk.array(cells.unknown10, cells.count, 3);
			walk.array(cells.unknown18, cells.count, 3);
			walk.array(cells.unknown20, cells.count, 1);
			walk.array(cells.unknown28, cells.count, 1);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, cells.unknown30, cells.unknown4Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, cells.unknown38, cells.unknown8Count * 8, 3);
			walk.array(cells.unknown48, cells.count * 0x18, 3);
		}

		template <typename Walk>
		void walk_lightmap_data(Walk& walk, GfxWorldLightmapData& data) // sub_2872F70
		{
			walk.array(data.unknown0, data.unknown0Count * 0x24, 3);
			walk.array(data.unknown8, data.unknown8Count, 1);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown10Count * 0x20, 31);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown18, data.unknown18Count * 0x20, 31);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown20, data.unknown20Count * 0x10, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown28, data.unknown28Count * 0x10, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown30, data.unknown30Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown38, data.unknown30Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown40, data.unknown10Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown58, data.unknown58Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown68, data.unknown68Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown78, data.unknown78Count, 3);
		}

		template <typename Walk>
		void walk_lightset(Walk& walk, GfxWorldLightset& lightset) // sub_2872A10
		{
			walk.array(lightset.unknown0, lightset.unknown0Count * 0x20, 3);
			walk.array(lightset.unknown8, lightset.unknown8Count * 0x1C, 3);
			walk.array(lightset.unknown10, lightset.unknown10Count, 3);
			walk.array(lightset.unknown18, lightset.unknown18Count * 0x20, 3);
			walk.array(lightset.unknown20, lightset.unknown20Count * 4, 1);
			walk_lightmap_data(walk, lightset.lightmapData);
		}

		template <typename Walk>
		void walk_images(Walk& walk, GfxWorldImages& images) // sub_2876950
		{
			for (auto& image : images.unknown0)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}

			for (auto& image : images.unknown158)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}

			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown178, images.unknown170Count * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown188, images.unknown184Count * 0x18, 3);

			if (const auto blobs = walk.array(images.blobs, images.blobCount, 7))
			{
				for (auto i = 0u; i < images.blobCount; i++)
				{
					walk_data_blob(walk, blobs[i].blob);
				}
			}
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxWorldReflectionProbes& probes) // sub_2878EC0
		{
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_IMAGE, probes.images, probes.imageCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.probes, probes.probeCount * 0x34, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown10, probes.unknown48Count * 0x1C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown18, probes.unknown48Count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown28, probes.unknown4CCount, 1);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_IMAGE, probes.unknown20, probes.unknown50Count);

			if (const auto volumes = walk.array(probes.volumes, probes.volumeCount, 7))
			{
				for (auto i = 0u; i < probes.volumeCount; i++)
				{
					walk.array(volumes[i].probes, volumes[i].count, 1);
				}
			}

			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, probes.unknown38, probes.probeCount * 0x90, 3);
		}

		template <typename Walk>
		void walk_heightfields(Walk& walk, GfxWorldHeightfield*& field, const int count)
		{
			if (const auto heightfields = walk.array(field, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, heightfields[i].image);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_6480(Walk& walk, GfxWorldUnknown6480& data) // sub_2876F00
		{
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown0, data.unknown20Count, 1);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown8, data.unknown20Count, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown24Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown18, data.unknown28Count * 0x14, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown30, data.unknown2CCount, 3);
		}

		template <typename Walk>
		void walk_umbra(Walk& walk, GfxWorldUmbra& umbra) // sub_287AF40
		{
			walk.array(umbra.unknown0, umbra.unknown1CCount * 0x20, 3);
			walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, umbra.tomes, umbra.tomeCount);

			if (const auto data = walk.array(umbra.data, 1, 7)) // sub_28772D0
			{
				walk.array(data->unknown0, data->unknown10D8Count, 3);
				walk.array(data->unknown8, data->unknown10D8Count, 1);
				walk.array(data->unknown10, data->unknown10DACount * 0x18, 3);
				walk.array(data->unknown20, data->unknown28Count, 3);
				walk.array(data->unknown38, data->unknown30Count * 0x18, 3);
				walk.array(data->unknown48, data->unknown40Count, 1);

				if (const auto gates = walk.array(data->gates, 1, 7)) // sub_28770C0
				{
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown0, gates->unknown30Count, 3);
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown8, gates->unknown34Count, 1);
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown10, gates->unknown38Count, 1);
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown18, gates->unknown3CCount, 1);
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown20, gates->unknown40Count, 1);
					walk_block(walk, XFILE_BLOCK_RUNTIME, gates->unknown28, gates->unknown44Count, 1);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_64d8(Walk& walk, GfxWorldUnknown64D8& data) // sub_2879190
		{
			walk.array(data.unknown10, data.unknown18Size, 63);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown0, data.unknownCCount, 3);
		}

		template <typename Walk>
		void walk_shaders(Walk& walk, GfxWorldShaders& shaders) // sub_28AC0D0
		{
			if (const auto defs = walk.array(shaders.loadDefs, shaders.loadDefCount, 7))
			{
				for (auto i = 0u; i < shaders.loadDefCount; i++)
				{
					walk_resident_load_def(walk, defs[i].loadDef);
					walk.array(defs[i].unknown10, (defs[i].unknown1CCount + defs[i].unknown1ECount) * 8, 3);
				}
			}

			walk_asset_array(walk, ASSET_TYPE_MATERIAL, shaders.materials, shaders.materialCount);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, shaders.images, shaders.imageCount);
			walk_resident_load_def(walk, shaders.loadDef);
			walk.array(shaders.unknown38, (shaders.unknown40Count + shaders.unknown42Count) * 8, 3);
		}

		template <typename Walk>
		void walk_model_resources(Walk& walk, GfxWorldModelResources& resources) // sub_2886920
		{
			walk_load_defs(walk, resources.loadDefs, resources.loadDefCount);
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, resources.materials, resources.materialCount);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, resources.images, resources.imageCount);
			walk_asset_array(walk, ASSET_TYPE_XMODEL, resources.models, resources.modelCount);
			walk.array(resources.unknown20, resources.unknown58Count, 1);
		}

		template <typename Walk>
		void walk_unknown_6640(Walk& walk, GfxWorldUnknown6640& data) // sub_28767C0
		{
			walk.array(data.unknown8, data.unknown10Count, 3);
			walk.array(data.unknown18, data.unknown20Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown28, data.unknown0Count * 0x20, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, data.unknown30, data.unknown0Count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, data.unknown38, data.unknown4Count * 0xFC0, 3);
		}

		template <typename Walk>
		void walk_unknown_6688(Walk& walk, GfxWorldUnknown6688& data) // sub_2876560
		{
			if (const auto entries = walk.array(data.entries, data.count, 7))
			{
				for (auto i = 0u; i < data.count; i++)
				{
					for (auto& image : entries[i].images)
					{
						walk.asset(ASSET_TYPE_IMAGE, image);
					}
				}
			}
		}

		template <typename Walk>
		void walk_unknown_66b8(Walk& walk, GfxWorldUnknown66B8& data) // sub_2878DD0
		{
			walk.array(data.unknown10, data.unknown0Count * 0x14, 3);
			walk.array(data.unknown18, data.unknown4Count * 0x10, 3);
			walk.array(data.unknown20, data.unknown8Count * 0x80, 0);
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, GfxWorldDecalVolumes& volumes) // sub_2878A20
		{
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, volumes.materials, volumes.materialCount);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_DECAL_VOLUME_MASK, volumes.masks, volumes.maskCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, volumes.unknown20, volumes.unknown8Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, volumes.unknown28, volumes.materialCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, volumes.unknown30, volumes.maskCount, 3);
		}

		template <typename Walk>
		void walk_weather_volume(Walk& walk, GfxWorldWeatherVolume& volume) // sub_2877BC0
		{
			walk.asset(ASSET_TYPE_WEATHERSTATE, volume.state);
			walk_asset_array(walk, ASSET_TYPE_WEATHER, volume.weathers, volume.weatherCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, volume.unknown28, volume.count * 0x2C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, volume.unknown30, volume.count * 0x3C, 3);
			walk.array(volume.unknown38, volume.count, 0);
			walk.array(volume.unknown40, volume.count, 1);
			walk.array(volume.unknown48, volume.count, 1);
			walk_asset_array(walk, ASSET_TYPE_IMAGE, volume.images, volume.imageCount);

			auto& data = volume.unknown68; // sub_2872050
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, data.unknown20, data.unknown0Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, data.unknown28, data.unknown2Count, 63);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, data.unknown30, data.unknown4Count, 3);

			walk.asset(ASSET_TYPE_VOLUMETRICHEIGHTMAP, volume.volumetricHeightmap);
			walk.asset(ASSET_TYPE_VOLUMETRICCLOUD, volume.volumetricCloud);
		}

		template <typename Walk>
		void walk_weather(Walk& walk, GfxWorldWeather& weather) // sub_287B020
		{
			for (auto& set : weather.imageSets)
			{
				for (auto& image : set.images)
				{
					walk.asset(ASSET_TYPE_IMAGE, image);
				}
			}

			walk.asset(ASSET_TYPE_WEATHERMAP, weather.weatherMap);

			if (const auto volumes = walk.array(weather.volumes, weather.volumeCount, 7))
			{
				for (auto i = 0u; i < weather.volumeCount; i++)
				{
					walk_weather_volume(walk, volumes[i]);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_ad90(Walk& walk, GfxWorldUnknownAD90& data) // sub_28788F0
		{
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown10Size, 3);
			walk.array(data.unknown68, data.unknown4Count, 3);
			walk.array(data.unknown70, data.unknown8Count, 3);
			walk.array(data.unknown78, data.unknownCCount * 0xC, 3);
		}

		template <typename Walk>
		void walk_volume_lighting(Walk& walk, GfxWorldWeatherVolumeLighting& lighting) // sub_2875ED0
		{
			walk.array(lighting.unknown458, lighting.unknown450Count, 1);
			walk.array(lighting.unknown468, lighting.unknown460Count * 0x50, 7);
			walk.array(lighting.unknown478, lighting.unknown470Count * 0xD8, 3);
			walk.array(lighting.unknown488, lighting.unknown480Count * 0x54, 3);
			walk.array(lighting.unknown498, lighting.unknown490Count * 0xC, 3);
			walk.array(lighting.unknown4A0, (lighting.unknown470Count + 0x1F) >> 5, 3);
			walk.array(lighting.exposures, lighting.exposureCount, 3);
			walk.array(lighting.unknown4C0, lighting.unknown4B8Count * 0x20, 7);
			walk.array(lighting.unknown4D0, lighting.unknown4C8Count * 0x1525C, 3);
			walk.array(lighting.bloomCpuParams, lighting.bloomCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_14, lighting.bloomGpuParams, lighting.bloomCount, 3);
			walk.asset(ASSET_TYPE_IMAGE, lighting.bloomCurveImage);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_14, lighting.unknown508, lighting.unknown500Count * 0x290, 3);
			walk.array(lighting.unknown518, lighting.unknown500Count * 0xB4, 3);
			walk.asset(ASSET_TYPE_IMAGE, lighting.gradingLut);
			walk.asset(ASSET_TYPE_IMAGE, lighting.displayLut);
			walk.array(lighting.atmosphericFogs, lighting.atmosphericFogCount, 3);
			walk.array(lighting.volumetricFogs, lighting.volumetricFogCount, 3);
			walk.array(lighting.unknown558, lighting.unknown550Count * 0x78, 3);
			walk.keyed_string(lighting.unknown560);
			walk.keyed_string(lighting.unknown568);
			walk.array(lighting.unknown578, lighting.unknown570Count * 0x80, 0);
			walk.array(lighting.unknown580, lighting.unknown570Count, 3);
			walk.array(lighting.unknown590, lighting.unknown588Count * 0x80, 0);
			walk.array(lighting.unknown598, lighting.unknown588Count, 3);
			walk.keyed(lighting.unknown690, lighting.unknown68ECount, 7);
			walk.keyed(lighting.unknown698, lighting.unknown68ECount, 0);
		}

		template <typename Walk>
		void walk_unknown_ae18(Walk& walk, GfxWorldUnknownAE18& data) // sub_28787D0
		{
			if (const auto strings = walk.array(data.unknown0, data.unknown0Count, 7))
			{
				for (auto i = 0u; i < data.unknown0Count; i++)
				{
					walk.keyed_string(strings[i]);
				}
			}

			walk_spatial_tree(walk, data.tree);
			walk.array(data.unknown10, data.unknown1CCount * 0x18, 3);
		}

		template <typename Walk>
		void walk_gfx_world_data(Walk& walk, GfxWorldData& world) // sub_2877E10
		{
			walk.keyed_string(world.baseName);
			walk_dpvs_planes(walk, world.dpvsPlanes);
			walk_surfaces(walk, world.surfaces);
			walk_static_models(walk, world.smodels);
			walk_lights(walk, world);
			walk_cells(walk, world.cells);
			walk.array(world.lightmapTransientIndex, world.lightmapCount, 3);
			walk_lightset(walk, world.lightset);
			walk_images(walk, world.images);
			walk.array(world.outdoorLookupMatrices, world.outdoorLookupMatrixCount * 0x40, 63);
			walk.array(world.outdoorLookupMatrices2, world.outdoorLookupMatrixCount2 * 0x40, 63);
			walk_reflection_probes(walk, world.reflectionProbes);
			walk.array(world.lightingZoneBounds, world.lightingZoneCount, 3);
			walk_heightfields(walk, world.heightfields, world.heightfieldCount);
			walk_heightfields(walk, world.unknown5BB8, world.unknown5BACCount);
			walk.array(world.unknown6478, world.unknown6470Count * 0x20, 3);
			walk_unknown_6480(walk, world.unknown6480);
			walk_umbra(walk, world.umbra);
			walk_unknown_64d8(walk, world.unknown64D8);
			walk_shaders(walk, world.shaders);
			walk_model_resources(walk, world.unknown6560);
			walk_model_resources(walk, world.unknown65C0);
			walk.asset(ASSET_TYPE_MATERIAL, world.unknown6628);
			walk.asset(ASSET_TYPE_IMAGE, world.unknown6630);
			walk.asset(ASSET_TYPE_WATERSYSTEM, world.waterSystem);
			walk_unknown_6640(walk, world.unknown6640);
			walk_unknown_6688(walk, world.unknown6688);
			walk.asset(ASSET_TYPE_IMAGE, world.unknown6698);
			walk_unknown_66b8(walk, world.unknown66B8);
			walk_decal_volumes(walk, world.decalVolumes);

			for (auto& zone : world.transientZones)
			{
				walk.asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, zone);
			}

			if (const auto entries = walk.array(world.unknownAB30, world.unknownAB30Count, 7))
			{
				for (auto i = 0u; i < world.unknownAB30Count; i++)
				{
					walk.array(entries[i].data, entries[i].count, 1);
				}
			}

			walk_weather(walk, world.weather);
			walk.asset(ASSET_TYPE_GROUNDDEFORMATIONVIS, world.groundDeformationVis);
			walk_unknown_ad90(walk, world.unknownAD90);

			if (const auto lighting = walk.array(world.volumeLighting, world.weather.volumeCount, 7))
			{
				for (auto i = 0u; i < world.weather.volumeCount; i++)
				{
					if (const auto entry = walk.keyed(lighting[i], 1, 7))
					{
						walk_volume_lighting(walk, *entry);
					}
				}
			}

			walk_unknown_ae18(walk, world.unknownAE18);
		}

		template <typename Walk>
		void walk_gfx_world(Walk walk, GfxWorld& asset) // sub_28785D0
		{
			walk.push_stream(XFILE_BLOCK_VIRTUAL);
			if (const auto world = walk.array(asset.data, 1, 15))
			{
				walk_gfx_world_data(walk, *world);
			}
			walk.pop_stream();
		}
	}

	void gfx_world::read(zone_reader& reader, GfxWorld* asset)
	{
		walk_gfx_world(read_walk{reader}, *asset);
	}

	void gfx_world::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		walk_gfx_world(write_walk{zone, buf}, *dest);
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
		if (this->asset_ && this->asset_->data && this->asset_->data->baseName)
		{
			this->asset_->data->baseName = mem->duplicate_string(renamed_text_name(this->asset_->data->baseName));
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

	template <typename Walk>
	void ground_deformation_vis::walk(Walk walk, GroundDeformationVis& asset) // sub_287BC20
	{
		for (auto& vfx : asset.vfx)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
	}

	template class walked_asset<ground_deformation_vis, GroundDeformationVis, ASSET_TYPE_GROUNDDEFORMATIONVIS>;
}
