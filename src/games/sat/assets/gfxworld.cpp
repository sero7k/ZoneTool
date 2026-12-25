#include <std_include.hpp>
#include "gfxworld.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_block(Walk& walk, const XFileBlock block, T*& field, const std::size_t count, const std::uint32_t alignment)
		{
			walk.push_stream(block);
			walk.array(field, count, alignment);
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
		void walk_dpvs_planes(Walk& walk, GfxWorldDpvsPlanes& planes)
		{
			walk.array(planes.nodes, planes.nodeCount * 0x40, 3);
			walk.array(planes.surfaceIndices, planes.surfaceIndexCount, 3);
			walk.array(planes.smodelIndices, planes.smodelIndexCount, 3);
			walk.array(planes.unknown28, planes.nodeCount * 0x10, 1);

			for (auto& list : planes.lists)
			{
				walk.array(list.data, list.count, 1);
			}
		}

		template <typename Walk>
		void walk_surfaces(Walk& walk, GfxWorldSurfaces& surfaces)
		{
			const auto count = surfaces.count;
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceGroups, surfaces.surfaceGroupCount * 0x3C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceIndices, count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.surfaces, count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.surfaceBounds, count * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.surfaceTransientZones, count, 1);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, surfaces.materials, surfaces.materialCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownB0, surfaces.unknownB0Size, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.vertexQuantization, surfaces.ugbSurfDataCount * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, surfaces.ugbSurfData, surfaces.ugbSurfDataCount * 0x80, 63);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownF0.unknown20, surfaces.unknownF0.unknown8Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknownF0.unknown28, surfaces.unknownF0.unknownCCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown128, surfaces.unknown124Count * 0x20, 3);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			if (const auto defs = walk.array(surfaces.loadDefs, surfaces.loadDefCount, 7))
			{
				for (auto i = 0u; i < surfaces.loadDefCount; i++)
				{
					walk_resident_load_def(walk, defs[i].loadDef, 63);
				}
			}
			walk.pop_stream();

			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, surfaces.unknown140, surfaces.unknown138Count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown150, surfaces.unknown14CCount * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.unknown158, surfaces.unknown138Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, surfaces.materialFlags, surfaces.materialCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, surfaces.unknown170, surfaces.unknown164Count * 0x10, 63);
		}

		template <typename Walk>
		void walk_static_models(Walk& walk, GfxWorldStaticModels& smodels)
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
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.collections, smodels.collectionCount * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.unknownA8, (smodels.collectionCount + 0x1F) >> 5, 127);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.instanceFlags, smodels.instanceCount, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.collectionBounds, smodels.collectionCount * 0x18, 3);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, smodels.materials, smodels.materialCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknownE8, smodels.instanceCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknownF8, smodels.unknown30Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown108, smodels.unknown34Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelInstanceData, smodels.instanceCount * 0x18, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown138, smodels.unknown24Count * 0xA, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelSurfData, smodels.surfaceCount * 0x20, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown158, smodels.clutterCollectionCount * 8, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown168, smodels.unknown18Count * 8, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown178, smodels.unknown18Count * 0xC, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown188, smodels.unknown1CCount * 0x1C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.smodelExpansionData, smodels.modelCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown5788, smodels.unknown48Count * 0xA4, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown5798, smodels.unknown4CCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.smodelSurfMatIndirection, smodels.surfaceCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown1C8, smodels.unknown2CSize, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.smodelSurfUGBIndirection, smodels.surfaceCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.palettes, 0x5520, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown5720, smodels.runtimeQueue0Count * 0x14, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown5730, smodels.runtimeQueue1Count * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown5740, smodels.runtimeQueue2Count * 0x58, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_5, smodels.unknown5750, smodels.runtimeQueue0Count * 0x18, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.unknown5760, smodels.unknown50Count * 0xC, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, smodels.unknown5768, smodels.unknown58Count * 0xC, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, smodels.unknown5778, smodels.unknown5770Count * 0x60, 3);

			if (const auto lists = walk.array(smodels.blobLists, smodels.blobListCount, 7))
			{
				for (auto i = 0u; i < smodels.blobListCount; i++)
				{
					if (const auto blobs = walk.shared_array(lists[i].blobs, lists[i].blobCount, 7))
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
		void walk_lights(Walk& walk, GfxWorldData& world)
		{
			if (const auto lights = walk.array(world.lights, world.lightCount, 7))
			{
				for (auto i = 0u; i < world.lightCount; i++)
				{
					walk.array(lights[i].unknown0, 0x48, 3);
					walk.asset(ASSET_TYPE_LIGHT_DEF, lights[i].lightDef);
					walk.asset(ASSET_TYPE_GOBO, lights[i].gobo);
					walk.array(lights[i].unknown18, 0x40, 3);
					walk.asset(ASSET_TYPE_MOVIE, lights[i].movie);

					if (const auto curves = walk.array(lights[i].movieCurves, 1, 7))
					{
						walk.asset(ASSET_TYPE_CURVE, curves->unknown0);
						walk.asset(ASSET_TYPE_CURVE, curves->unknown10);
						walk.asset(ASSET_TYPE_CURVE, curves->unknown20);
					}
				}
			}
		}

		template <typename Walk>
		void walk_cells(Walk& walk, GfxWorldCellData& cells)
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
		void walk_images(Walk& walk, GfxWorldImages& images)
		{
			for (auto& image : images.unknown0)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}

			for (auto& image : images.unknown178)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}

			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown198, images.unknown190Count * 0x10, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, images.unknown1A8, images.unknown1A4Count * 0x18, 3);

			if (const auto blobs = walk.array(images.blobs, images.blobCount, 7))
			{
				for (auto i = 0u; i < images.blobCount; i++)
				{
					walk_data_blob(walk, blobs[i].blob);
				}
			}
		}

		template <typename Walk>
		void walk_lightset(Walk& walk, GfxWorldLightset& lightset)
		{
			walk.array(lightset.unknown0, lightset.unknown0Count * 0x20, 3);
			walk.array(lightset.unknown8, lightset.unknown8Count * 0x1C, 3);
			walk.array(lightset.unknown10, lightset.unknown10Count, 3);
			walk.array(lightset.unknown18, lightset.unknown18Count * 0x20, 3);
			walk.array(lightset.unknown20, lightset.unknown20Count * 4, 1);
			walk_images(walk, lightset.images);
			walk.array(lightset.outdoorLookupMatrices, lightset.outdoorLookupMatrixCount * 0x40, 63);

			if (const auto blobs = walk.array(lightset.blobs, lightset.blobCount, 63))
			{
				for (auto i = 0; i < lightset.blobCount; i++)
				{
					walk_data_blob(walk, blobs[i].blob);
				}
			}
		}

		template <typename Walk>
		void walk_reflection_probes(Walk& walk, GfxWorldReflectionProbes& probes)
		{
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_IMAGE, probes.images, probes.imageCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.probes, probes.probeCount * 0x34, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown10, probes.unknown4CCount * 0x1C, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown18, probes.unknown4CCount * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, probes.unknown28, probes.unknown50Count, 1);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_IMAGE, probes.unknown20, probes.unknown58Count);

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
		void walk_unknown_6440(Walk& walk, GfxWorldUnknown6440& data)
		{
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown0, data.unknown20Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown8, data.unknown20Count, 0);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown24Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown18, data.unknown28Count * 0x14, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown30, data.unknown2CCount, 3);
		}

		template <typename Walk>
		void walk_umbra(Walk& walk, GfxWorldUmbra& umbra)
		{
			walk.array(umbra.unknown0, umbra.unknown1CCount * 0x20, 3);
			walk_asset_array(walk, ASSET_TYPE_GFXUMBRATOME, umbra.tomes, umbra.tomeCount);

			if (const auto data = walk.array(umbra.data, 1, 7))
			{
				walk.array(data->unknown0, data->unknown10D0Count, 3);
				walk.array(data->unknown8, data->unknown10D0Count, 1);
				walk.array(data->unknown10, data->unknown10D2Count * 0x18, 3);
				walk.array(data->unknown18, data->unknown20Count, 3);
				walk.array(data->unknown30, data->unknown28Count * 0x18, 3);

				for (auto& list : data->lists)
				{
					walk.array(list.data, list.count, 1);
				}
			}
		}

		template <typename Walk>
		void walk_unknown_6498(Walk& walk, GfxWorldUnknown6498& data)
		{
			if (const auto buffer = walk.array(data.unknown0, 1, 7))
			{
				walk.array(buffer->data, buffer->size, 63);
			}

			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown8, data.unknown8Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown10Count, 3);
		}

		template <typename Walk>
		void walk_unknown_6640(Walk& walk, GfxWorldUnknown6640& data)
		{
			walk.array(data.unknown8, data.unknown10Count, 3);
			walk.array(data.unknown18, data.unknown20Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown28, data.unknown0Count * 0x20, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, data.unknown30, data.unknown0Count * 0x28, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, data.unknown38, data.unknown4Count * 0xFC0, 3);
		}

		template <typename Walk>
		void walk_unknown_6688(Walk& walk, GfxWorldUnknown6688& data)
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
		void walk_unknown_66b8(Walk& walk, GfxWorldUnknown66B8& data)
		{
			walk.array(data.unknown10, data.unknown0Count * 0x14, 3);
			walk.array(data.unknown18, data.unknown4Count * 0x10, 3);
			walk.array(data.unknown20, data.unknown8Count * 0x80, 0);
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, GfxWorldDecalVolumes& volumes)
		{
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_MATERIAL, volumes.materials, volumes.materialCount);
			walk_block_assets(walk, XFILE_BLOCK_UNKNOWN_3, ASSET_TYPE_DECAL_VOLUME_MASK, volumes.masks, volumes.maskCount);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, volumes.unknown20, volumes.unknown8Count, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, volumes.unknown28, volumes.materialCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_4, volumes.unknown30, volumes.maskCount, 3);
		}

		template <typename Walk>
		void walk_weather_images(Walk& walk, GfxWorldWeatherImage*& field, const std::size_t count)
		{
			if (const auto images = walk.shared_array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, images[i].image);
				}
			}
		}

		template <typename Walk>
		void walk_weather_layers(Walk& walk, GfxWorldWeatherLayer*& field, const std::size_t count)
		{
			if (const auto layers = walk.array(field, count, 7))
			{
				for (std::size_t i = 0; i < count; i++)
				{
					walk.asset(ASSET_TYPE_WEATHER, layers[i].weather);
					walk.asset(ASSET_TYPE_IMAGE, layers[i].image);
				}
			}
		}

		template <typename Walk>
		void walk_weather_volume(Walk& walk, GfxWorldWeatherVolume& volume)
		{
			walk.asset(ASSET_TYPE_WEATHERSTATE, volume.state);
			walk.asset(ASSET_TYPE_WEATHER, volume.weather);
			walk_weather_layers(walk, volume.unknown18, 1);
			walk.shared_array(volume.unknown28, volume.count * 0x40, 15);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_13, volume.unknown30, volume.count * 0x3C, 3);
			walk.shared_array(volume.unknown38, volume.count, 0);
			walk.shared_array(volume.unknown40, volume.count * 0x10, 3);
			walk_shared_asset_array(walk, ASSET_TYPE_WEATHER, volume.weathers, volume.count);
			walk.shared_array(volume.unknown50, volume.count, 1);
			walk_weather_images(walk, volume.unknown60, volume.unknown60Count);
			walk_weather_images(walk, volume.unknown70, volume.unknown70Count);
			walk.shared_array(volume.unknown80, volume.count, 1);
			walk_weather_layers(walk, volume.unknown88, volume.unknown88Count);

			if (const auto records = walk.shared_array(volume.unknown90, volume.unknown90Count, 7))
			{
				for (auto i = 0u; i < volume.unknown90Count; i++)
				{
					walk.asset(ASSET_TYPE_WEATHER, records[i].weather);
				}
			}

			if (const auto records = walk.array(volume.unknownA0, volume.unknownA0Count, 7))
			{
				for (auto i = 0u; i < volume.unknownA0Count; i++)
				{
					walk.asset(ASSET_TYPE_WEATHERSETTINGS, records[i].settings);
				}
			}

			walk_spatial_tree(walk, volume.tree);
			walk.array(volume.unknownB8, volume.unknownB8Count * 0x2C, 3);
			walk.asset(ASSET_TYPE_VOLUMETRICHEIGHTMAP, volume.volumetricHeightmap);
			for (auto& cloud : volume.volumetricClouds)
			{
				walk.asset(ASSET_TYPE_VOLUMETRICCLOUD, cloud);
			}
		}

		template <typename Walk>
		void walk_weather(Walk& walk, GfxWorldWeather& weather)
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

			walk_asset_array(walk, ASSET_TYPE_LIGHTSTATE, weather.lightStates, weather.lightStateCount);

			if (const auto lists = walk.array(weather.unknown6A8.lists, weather.unknown6A8.count, 7))
			{
				for (auto i = 0u; i < weather.unknown6A8.count; i++)
				{
					if (const auto entries = walk.array(lists[i].entries, lists[i].count, 7))
					{
						for (auto j = 0u; j < lists[i].count; j++)
						{
							for (auto& image : entries[j].images)
							{
								walk.asset(ASSET_TYPE_IMAGE, image);
							}
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_unknown_b0d8(Walk& walk, GfxWorldUnknownB0D8& data)
		{
			walk_block(walk, XFILE_BLOCK_UNKNOWN_3, data.unknown10, data.unknown10Size, 3);
			walk.array(data.unknown68, data.unknown68Count, 3);
			walk.array(data.unknown70, data.unknown70Count, 3);
			walk.array(data.unknown78, data.unknown78Count * 0xC, 3);

			if (const auto entries = walk.array(data.entries, data.entryCount, 7))
			{
				for (auto i = 0u; i < data.entryCount; i++)
				{
					walk.array(entries[i].unknown8, entries[i].unknown8Count, 3);

					if (const auto blobs = walk.array(entries[i].blobs, entries[i].blobCount, 7))
					{
						for (auto j = 0u; j < entries[i].blobCount; j++)
						{
							walk_data_blob(walk, blobs[j]);
						}
					}
				}
			}

			walk.array(data.unknown90, data.unknown90Count, 7);
		}

		template <typename Walk>
		void walk_volume_lighting(Walk& walk, GfxWorldWeatherVolumeLighting& lighting)
		{
			walk.array(lighting.unknown458, lighting.unknown450Count * 0x10, 3);
			walk.array(lighting.exposures, lighting.exposureCount, 3);
			walk.array(lighting.unknown478, lighting.unknown470Count * 0x20, 7);
			walk.array(lighting.unknown488, lighting.unknown480Count * 0x1525C, 3);
			walk.array(lighting.bloomCpuParams, lighting.bloomCount, 3);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_14, lighting.bloomGpuParams, lighting.bloomCount, 3);
			walk.asset(ASSET_TYPE_IMAGE, lighting.bloomCurveImage);
			walk_block(walk, XFILE_BLOCK_UNKNOWN_14, lighting.unknown4C0, lighting.unknown4B8Count * 0x290, 3);
			walk.array(lighting.unknown4D0, lighting.unknown4B8Count * 0xB4, 3);
			walk.asset(ASSET_TYPE_IMAGE, lighting.gradingLut);
			walk.asset(ASSET_TYPE_IMAGE, lighting.displayLut);
			walk.array(lighting.atmosphericFogs, lighting.atmosphericFogCount * 0xFC, 3);
			walk.array(lighting.volumetricFogs, lighting.volumetricFogCount * 0x8C, 3);
			walk.array(lighting.unknown510, lighting.unknown508Count * 0x84, 3);
			walk.shared_array(lighting.unknown528, lighting.unknown521Count, 7);
			walk.shared_array(lighting.unknown530, lighting.unknown521Count, 0);
			walk.array(lighting.unknown1F988, lighting.unknown1F982Count * 8, 3);
			walk.array(lighting.unknown1F990, lighting.unknown1F984Count, 1);
			walk.array(lighting.unknown1F998, lighting.unknown1F9B0Counts[2] ? lighting.unknown1F982Count : 0, 1);
			walk.array(lighting.unknown1F9A0, lighting.unknown540Count * 0xDC, 3);
			walk.array(lighting.unknown1F9A8, lighting.unknown544Count * 0x54, 3);

			for (auto i = 0; i < 4; i++)
			{
				walk.array(lighting.unknown1F9B0[i], lighting.unknown1F9B0Counts[i] * 0x50, 7);
			}

			walk.array(lighting.unknown1F9D0, lighting.unknown540Count, 3);
			walk.array(lighting.unknown1F9D8, lighting.unknown548Count, 3);
			walk.array(lighting.unknown1F9E0, lighting.unknown54CCount, 3);
			walk.string(lighting.unknown1F9E8);
			walk.string(lighting.unknown1F9F0);

			for (auto& set : lighting.unknown1F9F8)
			{
				walk.array(set.unknown8, set.count * 0x80, 0);
				walk.array(set.unknown10, set.count, 3);
			}

			walk.array(lighting.unknown1FB48, lighting.unknown540Count * 0x60, 3);
		}

		template <typename Walk>
		void walk_gfx_world_data(Walk& walk, GfxWorldData& world)
		{
			walk.string(world.baseName);
			walk_dpvs_planes(walk, world.dpvsPlanes);
			walk_surfaces(walk, world.surfaces);
			walk_static_models(walk, world.smodels);
			walk_lights(walk, world);
			walk_cells(walk, world.cells);

			if (const auto lightset = walk.array(world.lightset, 1, 15))
			{
				walk_lightset(walk, *lightset);
			}

			walk_reflection_probes(walk, world.reflectionProbes);
			walk.array(world.lightingZoneBounds, world.lightingZoneCount, 3);
			walk_heightfields(walk, world.heightfields, world.heightfieldCount);
			walk.array(world.unknown6438, world.unknown6430Count * 0x20, 3);
			walk_unknown_6440(walk, world.unknown6440);
			walk_umbra(walk, world.umbra);
			walk_unknown_6498(walk, world.unknown6498);
			walk.asset(ASSET_TYPE_STREAMTREEASSET, world.streamTree);
			walk.asset(ASSET_TYPE_MATERIAL, world.unknown64C8);
			walk.asset(ASSET_TYPE_IMAGE, world.unknown64D0);
			walk.asset(ASSET_TYPE_WATERSYSTEM, world.waterSystem);
			walk_unknown_6640(walk, world.unknown64E0);
			walk_unknown_6688(walk, world.unknown6528);
			walk.asset(ASSET_TYPE_IMAGE, world.unknown6538);
			walk_unknown_66b8(walk, world.unknown6558);
			walk_decal_volumes(walk, world.decalVolumes);

			for (auto& zone : world.transientZones)
			{
				walk.asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, zone);
			}

			if (const auto lists = walk.array(world.unknownA9D0, world.unknownA9D0Count, 7))
			{
				for (auto i = 0u; i < world.unknownA9D0Count; i++)
				{
					walk.array(lists[i].data, lists[i].count, 1);
				}
			}

			walk_weather(walk, world.weather);
			walk.asset(ASSET_TYPE_GROUNDDEFORMATIONVIS, world.groundDeformationVis);
			for (auto& data : world.unknownB0D8)
			{
				walk_unknown_b0d8(walk, data);
			}

			if (const auto lighting = walk.shared_array(world.volumeLighting, 1, 7))
			{
				walk_volume_lighting(walk, *lighting);
			}
		}
	}

	template <typename Walk>
	void gfx_world::walk(Walk walk, GfxWorld& asset)
	{
		if (const auto world = walk.array(asset.data, 1, 7))
		{
			walk_gfx_world_data(walk, *world);
		}
	}

	void gfx_world::init(const std::string& name, zone_memory* mem)
	{
		walked_asset::init(name, mem);

		auto* asset = static_cast<GfxWorld*>(this->pointer());
		if (!this->referenced() && asset && asset->data && asset->data->baseName)
		{
			asset->data->baseName = mem->duplicate_string(renamed_text_name(asset->data->baseName));
		}
	}

	template class walked_asset<gfx_world, GfxWorld, ASSET_TYPE_GFXWORLD>;

	template <typename Walk>
	void ground_deformation_vis::walk(Walk walk, GroundDeformationVis& asset)
	{
		for (auto& vfx : asset.vfx)
		{
			walk.asset(ASSET_TYPE_VFX, vfx);
		}
	}

	template class walked_asset<ground_deformation_vis, GroundDeformationVis, ASSET_TYPE_GROUNDDEFORMATIONVIS>;
}
