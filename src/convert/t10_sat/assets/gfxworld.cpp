#include <std_include.hpp>
#include "gfxworld.hpp"
#include "records.hpp"
#include "static_model_order.hpp"
#include "scene_tree.hpp"
#include "static_models.hpp"
#include "streamed_data.hpp"
#include "streamtree.hpp"

namespace zonetool::t10::converter::sat::gfxworld
{
	namespace
	{
		void convert_dpvs_planes(const GfxWorldDpvsPlanes& source, target::GfxWorldDpvsPlanes& result, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			result.nodeCount = source.nodeCount;
			result.surfaceIndexCount = source.surfaceIndexCount;
			result.smodelIndexCount = source.smodelIndexCount;
			result.nodes = raw(convert_array<target::GfxWorldAabbNode>(records<GfxWorldAabbNode>(source.nodes), source.nodeCount, allocator,
				[](const GfxWorldAabbNode& from, target::GfxWorldAabbNode& to)
			{
				copy_field(to.bounds, from.bounds);
				to.startSurfIndex = from.startSurfIndex;
				to.endSurfIndex = from.endSurfIndex;
				to.surfaceCount = from.surfaceCount;
				to.extraSurfaceCount = from.extraSurfaceCount;
				to.extraSurfaceStart = from.extraSurfaceStart;
				to.childrenOffset = from.childrenOffset / static_cast<int>(sizeof(GfxWorldAabbNode)) * static_cast<int>(sizeof(target::GfxWorldAabbNode));
				to.childCount = from.childCount;
				to.startSmodelIndex = from.startSmodelIndex;
				to.endSmodelIndex = from.endSmodelIndex;
				to.smodelCount = from.smodelCount;
			}));
			result.surfaceIndices = source.surfaceIndices;
			result.smodelIndices = convert_array<unsigned int>(source.smodelIndices, source.smodelIndexCount, allocator,
				[&](const unsigned short from, unsigned int& to)
			{
				to = static_model_order::target_collection(order, from);
			});
			result.unknown28 = source.unknown28;
			copy_field(result.lists, source.lists);
		}

		unsigned char* convert_surface_records(const GfxWorldSurfaces& source, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxWorldSurface>(records<GfxWorldSurface>(source.surfaces), source.count, allocator,
				[&](const GfxWorldSurface& from, target::GfxWorldSurface& to)
			{
				copy_field(to, from);
				const auto* material = from.materialIndex < source.materialCount ? source.materials[from.materialIndex] : nullptr;
				if (from.unknown1C & SURFACE_MATERIAL_FLAG_UNKNOWN_100 && !static_models::is_alpha_test(material))
				{
					to.unknown1C |= target::SURFACE_MATERIAL_FLAG_OPAQUE;
				}
			}));
		}

		void convert_surfaces(const GfxWorldSurfaces& source, target::GfxWorldSurfaces& result, const std::string& name, utils::memory::allocator& allocator)
		{
			result.count = source.count;
			copy_field(result.unknown4, source.unknown4);
			result.ugbSurfDataCount = source.ugbSurfDataCount;
			result.materialCount = source.materialCount;
			result.unknownB0Size = source.unknownB0Size;
			result.surfaceGroupCount = source.surfaceGroupCount;
			copy_field(result.unknown18, source.unknown18);
			result.surfaceGroups = source.surfaceGroups;
			result.surfaceIndices = source.surfaceIndices;
			result.surfaces = convert_surface_records(source, allocator);
			result.surfaceBounds = source.surfaceBounds;
			result.surfaceTransientZones = source.surfaceTransientZones;
			result.materials = reference<target::Material>(source.materials);
			result.unknownB0 = source.unknownB0;
			result.ugbSurfData = source.ugbSurfData;
			result.vertexQuantization = source.vertexQuantization;
			copy_field(result.unknownF0, source.unknownF0);
			result.unknown124Count = source.unknown124Count;
			result.unknown128 = source.unknown128;
			result.unknown138Count = source.unknown140Count;
			result.unknown140 = source.unknown148;
			result.unknown14CCount = source.unknown154Count;
			result.unknown150 = source.unknown158;
			result.unknown158 = source.unknown160;
			result.unknown164Count = source.unknown16CCount;
			result.materialFlags = source.materialFlags;
			result.unknown170 = source.unknown178;

			if (source.unknown120Count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u surface records at 130 have no SAT field", name.data(), source.unknown120Count);
			}
		}

		target::GfxWorldLight* convert_lights(const GfxWorldData* world, const std::string& name)
		{
			if (world->lights && world->lightCount)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u world lights are not converted", name.data(), world->lightCount);
			}

			return nullptr;
		}

		void convert_images(const GfxWorldImages& source, target::GfxWorldImages& result, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(source.unknown0); i++)
			{
				result.unknown0[i] = reference<target::GfxImage>(source.unknown0[i]);
			}

			copy_field(result.boundsMin, source.boundsMin);
			copy_field(result.boundsMax, source.boundsMax);
			copy_field(result.gridBounds, source.gridBounds);
			copy_field(result.uvScaleBias, source.uvScaleBias);
			copy_field(result.skyBasis, source.skyBasis);
			copy_field(result.skyInvBasis, source.skyInvBasis);
			copy_field(result.gridDims, source.gridDims);
			copy_field(result.unknown100, source.unknownF8);

			for (auto i = 0u; i < std::size(source.unknown158); i++)
			{
				result.unknown178[i] = reference<target::GfxImage>(source.unknown158[i]);
			}

			result.unknown190Count = source.unknown170Count;
			result.unknown198 = source.unknown178;
			result.unknown1A4Count = source.unknown184Count;
			result.unknown1A8 = source.unknown188;
			result.blobCount = source.blobCount;
			result.blobs = convert_array<target::GfxWorldImageBlob>(source.blobs, source.blobCount, allocator,
				[](const GfxWorldImageBlob& from, target::GfxWorldImageBlob& to)
			{
				copy_field(to.skyScale, from.skyScale);
				copy_field(to.skyBias, from.skyBias);
				copy_field(to.skySH, from.skySH);
				copy_field(to.skySH2, from.skySH2);
				copy_field(to.blob, from.blob);
				streamed_data::dump_blob(from.blob);
				copy_field(to.unknown88, std::array{1u, 0u});
			});
		}

		target::GfxWorldLightset* convert_lightset(const GfxWorldData* world, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto& source = world->lightset;
			auto* result = allocator.allocate<target::GfxWorldLightset>();
			result->unknown0 = source.unknown0;
			result->unknown8 = source.unknown8;
			result->unknown10 = source.unknown10;
			result->unknown18 = source.unknown18;
			result->unknown20 = source.unknown20;
			result->unknown0Count = source.unknown0Count;
			result->unknown8Count = source.unknown8Count;
			result->unknown10Count = source.unknown10Count;
			result->unknown18Count = source.unknown18Count;
			result->unknown20Count = source.unknown20Count;
			convert_images(world->images, result->images, allocator);
			result->outdoorLookupMatrixCount = world->outdoorLookupMatrixCount;
			result->outdoorLookupMatrices = world->outdoorLookupMatrices;
			copy_field(result->unknown218, std::array{1u, 1u});

			result->blobCount = 1;
			result->blobs = allocator.allocate<target::GfxWorldLightsetBlob>();
			result->blobs->lightmapEvBias = world->lightmapEvBias;
			copy_field(result->blobs->unknown70, std::array{1u, 0u});
			if (world->outdoorLookupMatrices && world->outdoorLookupMatrixCount)
			{
				copy_field(result->blobs->lookupMatrix, *records<float[4][4]>(world->outdoorLookupMatrices));
			}

			if (source.lightmapData.unknown0 || source.lightmapData.unknown10)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the lightmap data has no SAT field", name.data());
			}

			return result;
		}

		void convert_reflection_probes(const GfxWorldReflectionProbes& source, target::GfxWorldReflectionProbes& result)
		{
			result.images = reference<target::GfxImage>(source.images);
			result.probes = source.probes;
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown20 = reference<target::GfxImage>(source.unknown20);
			result.unknown28 = source.unknown28;
			result.volumes = same_layout<target::GfxWorldProbeVolume>(source.volumes);
			result.unknown38 = source.unknown38;
			result.probeCount = source.probeCount;
			result.unknown4CCount = source.unknown48Count;
			result.unknown50Count = source.unknown4CCount;
			result.imageCount = source.imageCount;
			result.unknown58Count = source.unknown50Count;
			result.volumeCount = source.volumeCount;

			result.worldImageCount = source.imageCount;
			result.worldProbeCount = source.probeCount;
			result.unknown70 = source.unknown58;
			result.unknown74 = source.unknown5C;
			result.unknown78 = source.unknown60;
			result.unknown7C = source.unknown64;
			result.unknown80 = source.unknown68 & 0xFF;
			result.unknown81 = source.unknown68 >> 8 & 0xFF;
			result.unknown82 = 2;
			std::ranges::fill(result.unknown84, 0.1f);
		}

		void convert_static_casters(const GfxWorldUnknown6480& source, target::GfxWorldUnknown6440& result, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			result.unknown0 = convert_array<unsigned int>(source.unknown0, source.unknown20Count, allocator, [&](const unsigned short from, unsigned int& to)
			{
				to = static_model_order::target_collection(order, from);
			});
			result.unknown8 = source.unknown8;
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown20Count = source.unknown20Count;
			result.unknown24Count = source.unknown24Count;
			result.unknown28Count = source.unknown28Count;
			result.unknown2CCount = source.unknown2CCount;
			result.unknown30 = source.unknown30;
		}

		void convert_umbra(const GfxWorldUmbra& source, target::GfxWorldUmbra& result, const std::string& name)
		{
			result.unknown0 = source.unknown0;
			result.tomes = reference<target::GfxUmbraTome>(source.tomes);
			result.tomeCount = source.tomeCount;
			result.unknown1CCount = source.unknown1CCount;

			if (source.data)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the umbra gate data is not converted", name.data());
			}
		}

		std::optional<unsigned int> find_source_image_set(const unsigned int target_set)
		{
			switch (target_set)
			{
			case 0:
			case 1:
			case 2:
			case 18:
			case 19:
			case 20:
				return 1;
			case 3:
			case 4:
			case 5:
				return 2;
			case 6:
			case 7:
			case 8:
			case 21:
			case 22:
			case 23:
			case 24:
			case 25:
				return 3;
			case 9:
			case 10:
			case 11:
				return 4;
			case 12:
			case 13:
			case 14:
				return 5;
			case 15:
			case 16:
			case 17:
				return 6;
			default:
				return {};
			}
		}

		void convert_weather_image_set(const GfxWorldWeatherImageSet& source, target::GfxWorldWeatherImageSet& result)
		{
			if (std::ranges::none_of(source.images, [](const GfxImage* image) { return image != nullptr; }))
			{
				return;
			}

			result.unknown0 = 125;
			copy_field(result.unknown4, source.unknown4);

			for (auto i = 0u; i < std::size(source.images); i++)
			{
				result.images[i] = reference<target::GfxImage>(source.images[i]);
			}
		}

		void convert_weather_volume(const GfxWorldWeatherVolume& source, target::GfxWorldWeatherVolume& result, const std::string& name)
		{
			copy_field(result.unknown0, source.unknown0);
			result.state = reference<target::WeatherStateDef>(source.state);
			result.weather = source.weathers && source.weatherCount ? reference<target::WeatherDef>(source.weathers[0]) : nullptr;
			result.volumetricHeightmap = reference<target::VolumetricHeightmap>(source.volumetricHeightmap);
			result.volumetricClouds[0] = reference<target::VolumetricCloud>(source.volumetricCloud);

			if (source.weatherCount > 1 || source.count || source.imageCount || source.unknown68.unknown0Count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the weather layers are not converted", name.data());
			}
		}

		void convert_weather(const GfxWorldWeather& source, target::GfxWorldWeather& result, const std::string& name, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(result.imageSets); i++)
			{
				if (const auto set = find_source_image_set(i))
				{
					convert_weather_image_set(source.imageSets[*set], result.imageSets[i]);
				}
			}

			result.weatherMap = reference<target::WeatherMapDef>(source.weatherMap);
			result.volumeCount = source.volumeCount;
			result.volumes = convert_array<target::GfxWorldWeatherVolume>(source.volumes, source.volumeCount, allocator,
				[&](const GfxWorldWeatherVolume& from, target::GfxWorldWeatherVolume& to)
			{
				convert_weather_volume(from, to, name);
			});
			copy_field(result.unknown6B8, std::array{source.weatherMap ? 0x100u : 0u, 0u});
		}

		void convert_lighting_volumes(const GfxWorldWeatherVolumeLighting& source, target::GfxWorldWeatherVolumeLighting& result, const std::string& name, utils::memory::allocator& allocator)
		{
			copy_field(result.unknown0, source.unknown0);
			auto profile_count = 0u;
			for (auto& row : result.unknown0.rows)
			{
				row.volumeCount = 0;
				row.volumeOffset = 0;
				profile_count = std::max(profile_count, row.profileCount);
			}

			result.unknown1F9B0Counts[0] = static_cast<unsigned short>(source.unknown460Count);
			result.unknown1F9B0[0] = source.unknown468;
			result.unknown540Count = source.unknown470Count;
			result.unknown1F9A0 = raw(convert_array<target::GfxVolumeLightingGeometry>(records<GfxVolumeLightingGeometry>(source.unknown478), source.unknown470Count, allocator,
				[](const GfxVolumeLightingGeometry& from, target::GfxVolumeLightingGeometry& to)
			{
				copy_field(to.unknown0, from.unknown0);
				to.flags = target::VOLUME_LIGHTING_GEOMETRY_FLAG_GLOBAL;
			}));
			result.unknown544Count = source.unknown480Count;
			result.unknown1F9A8 = source.unknown488;
			result.unknown548Count = 40 + source.unknown460Count;
			result.unknown54CCount = profile_count;
			result.unknown1F9D0 = result.unknown540Count ? allocator.allocate_array<unsigned int>(result.unknown540Count) : nullptr;
			result.unknown1F9D8 = allocator.allocate_array<unsigned int>(result.unknown548Count);
			result.unknown1F9E0 = result.unknown54CCount ? allocator.allocate_array<unsigned int>(result.unknown54CCount) : nullptr;
			result.unknown1F982Count = 1;
			result.unknown1F988 = raw(allocator.allocate<std::uint64_t>());

			std::ranges::fill(result.gridMins, std::numeric_limits<float>::lowest());
			std::ranges::fill(result.gridMaxs, std::numeric_limits<float>::max());

			if (source.unknown490Count || source.unknown4A0 || source.unknown570Count || source.unknown588Count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the volume lighting data at 498, 578 or 590 is not converted", name.data());
			}
		}

		void convert_lighting_fog(const GfxWorldWeatherVolumeLighting& source, target::GfxWorldWeatherVolumeLighting& result, utils::memory::allocator& allocator)
		{
			result.atmosphericFogCount = source.atmosphericFogCount;
			result.atmosphericFogs = raw(convert_array<target::GfxPbgAtmosphericFog>(source.atmosphericFogs, source.atmosphericFogCount, allocator,
				[](const GfxPbgAtmosphericFog& from, target::GfxPbgAtmosphericFog& to)
			{
				to.enabled = from.enabled;
				to.ev = from.ev;
				to.startDistance = from.startDistance;
				to.halfDistance = from.halfDistance;
				to.maxDistance = from.maxDistance;
				to.skyDistance = from.skyDistance;
				to.absorption = from.absorption;
				to.baseHeight = from.baseHeight;
				to.halfHeight = from.halfHeight;
				to.depthBelowBase = from.depthBelowBase;
				to.constantDensity = from.constantDensity;
				copy_field(to.color, from.color);
				copy_field(to.sunColor, from.sunColor);
				to.sunAnisotropy = from.sunAnisotropy;
				to.sunBlend = from.sunBlend;
				to.sunPitch = from.sunPitch;
				to.sunYaw = from.sunYaw;
				to.sunStartAngle = from.sunStartAngle;
				to.sunEndAngle = from.sunEndAngle;
				to.unknown5C = from.unknown2C;
				copy_field(to.unknown60, from.unknown60);
			}));

			result.volumetricFogCount = source.volumetricFogCount;
			result.volumetricFogs = raw(convert_array<target::GfxPbgVolumetricFog>(source.volumetricFogs, source.volumetricFogCount, allocator,
				[](const GfxPbgVolumetricFog& from, target::GfxPbgVolumetricFog& to)
			{
				to.density = from.density;
				to.baseHeight = from.baseHeight;
				to.halfHeight = from.halfHeight;
				copy_field(to.color, from.color);
				to.scale = from.scale;
				to.anisotropy = from.anisotropy;
				to.sunScale = from.sunScale;
				to.lightScale = from.lightScale;
				to.ambientScale = from.ambientScale;
				copy_field(to.unknown2C, from.unknown2C);
				copy_field(to.unknown30, from.unknown30);
				to.unknown48 = 1.f;
				copy_field(to.unknown4C, from.unknown48);
			}));

			result.unknown508Count = source.unknown550Count;
			auto* profiles = convert_array<target::GfxPbgVisibilityProfile>(records<GfxPbgVisibilityProfile>(source.unknown558), source.unknown550Count, allocator,
				[](const GfxPbgVisibilityProfile& from, target::GfxPbgVisibilityProfile& to)
			{
				copy_field(to.unknown0, from.unknown0);
				to.unknown20 = 1.f;
				copy_field(to.unknown28, from.unknown20);
				to.unknown34 = from.unknown2C[1];
				copy_field(to.unknown38, from.unknown2C);
				copy_field(to.unknown40, from.unknown34);
			});
			if (profiles)
			{
				profiles[0].unknown34 = 0.f; // default profile
			}
			result.unknown510 = raw(profiles);
		}

		target::GfxWorldWeatherVolumeLighting* convert_volume_lighting(const GfxWorldData* world, const std::string& name, utils::memory::allocator& allocator)
		{
			if (!world->volumeLighting || !world->weather.volumeCount || !world->volumeLighting[0])
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no volume lighting", name.data());
				return nullptr;
			}

			if (world->weather.volumeCount > 1)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": only the first of %u lighting volumes is converted", name.data(), world->weather.volumeCount);
			}

			const auto& source = *world->volumeLighting[0];
			auto* result = allocator.allocate<target::GfxWorldWeatherVolumeLighting>();
			convert_lighting_volumes(source, *result, name, allocator);
			convert_lighting_fog(source, *result, allocator);

			result->exposureCount = source.exposureCount;
			result->exposures = same_layout<target::GfxPbgExposure>(source.exposures);
			result->unknown470Count = source.unknown4B8Count;
			result->unknown478 = source.unknown4C0;
			result->unknown480Count = source.unknown4C8Count;
			result->unknown488 = source.unknown4D0;
			result->bloomCount = source.bloomCount;
			result->bloomCpuParams = same_layout<target::GfxPbgBloomCpuParams>(source.bloomCpuParams);
			result->bloomGpuParams = same_layout<target::GfxPbgBloomGpuParams>(source.bloomGpuParams);
			result->bloomCurveImage = reference<target::GfxImage>(source.bloomCurveImage);
			result->unknown4B8Count = source.unknown500Count;
			result->unknown4C0 = source.unknown508;
			result->unknown4D0 = source.unknown518;
			result->gradingLut = reference<target::GfxImage>(source.gradingLut);
			result->displayLut = reference<target::GfxImage>(source.displayLut);

			const auto has_heightmap = world->weather.volumes && world->weather.volumes[0].volumetricHeightmap;
			result->pbgFlags = source.pbgFlags | (has_heightmap ? 0 : target::PBG_FLAG_NO_HEIGHTMAP);
			result->unknown51A = has_heightmap ? 1 : 2;
			result->unknown51B = 2;
			result->unknown51C = 100;
			result->unknown520 = 2;
			result->unknown521Count = source.unknown68ECount;
			result->unknown528 = source.unknown690;
			result->unknown530 = source.unknown698;
			result->unknown1F9E8 = source.unknown560;
			result->unknown1F9F0 = source.unknown568;
			return result;
		}

		void convert_unknown_ad90(const GfxWorldUnknownAD90& source, target::GfxWorldUnknownB0D8& result)
		{
			result.unknown10Size = source.unknown10Size;
			result.unknown68Count = source.unknown4Count;
			result.unknown70Count = source.unknown8Count;
			result.unknown78Count = source.unknownCCount;
			result.unknown10 = source.unknown10;
			copy_field(result.unknown18, source.unknown18);
			result.unknown68 = source.unknown68;
			result.unknown70 = source.unknown70;
			result.unknown78 = source.unknown78;
		}

		void warn_dropped_data(const GfxWorldData* source, const std::string& name)
		{
			if (source->cells.count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u cells are not converted", name.data(), source->cells.count);
			}

			if (source->unknown64D8.unknown18Size || source->unknown64D8.unknownCCount)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the culling data at 64D8 has no SAT field", name.data());
			}

			if (source->unknownAE18.unknown0Count || source->unknownAE18.unknown1CCount)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the named volumes at AE18 have no SAT field", name.data());
			}
		}

		template <typename Asset, typename T>
		void dump_empty(const target::XAssetType type, const GfxWorldData* world)
		{
			T asset{};
			copy_field(asset.name, world->name);
			dump_target<Asset>(type, &asset);
		}

		target::GfxWorldData* convert(const GfxWorldData* source, utils::memory::allocator& allocator)
		{
			const auto name = xhash_name(source->name);
			const auto& order = static_model_order::get(source);

			auto* result = allocator.allocate<target::GfxWorldData>();
			copy_field(result->name, source->name);
			result->baseName = source->baseName;
			copy_field(result->unknown10, source->unknown10);
			result->unknown18 = source->unknown18;
			result->unknown1C = 663; // world version
			result->lastSunPrimaryLightIndex = source->lastSunPrimaryLightIndex;
			copy_field(result->unknown24, source->unknown24);
			copy_field(result->bounds, source->bounds);
			copy_field(result->unknown50, source->unknown50);
			convert_dpvs_planes(source->dpvsPlanes, result->dpvsPlanes, order, allocator);
			convert_surfaces(source->surfaces, result->surfaces, name, allocator);
			static_models::convert(source, result->smodels, allocator);
			result->lights = convert_lights(source, name);
			copy_field(result->primaryLightCounts, source->primaryLightCounts);
			result->lightmapType = static_cast<target::GfxLightmapType>(source->lightmapType);
			result->lightmapCount = source->lightmapCount;
			result->lightmapEvBias = source->lightmapEvBias;
			result->lightset = convert_lightset(source, name, allocator);
			convert_reflection_probes(source->reflectionProbes, result->reflectionProbes);
			result->lightingZoneCount = source->lightingZoneCount;
			result->lightingZoneBounds = same_layout<target::Bounds>(source->lightingZoneBounds);
			copy_field(result->unknown5B58, 0xFFFFFFFF);
			result->heightfieldCount = source->heightfieldCount;
			result->heightfields = same_layout<target::GfxWorldHeightfield>(source->heightfields);

			result->smodelCollectionWordCount = source->smodelCollectionWordCount;
			result->surfaceWordCount = source->surfaceWordCount;
			result->unknown6208WordCount = source->unknown6240WordCount;
			result->unknown620CWordCount = source->unknown6244WordCount;
			result->unknown6210 = source->unknown6248;
			result->unknown6214 = source->unknown624C;
			result->unknown6218 = source->unknown6250;
			result->primaryLightWordCount = source->primaryLightWordCount;
			result->probeInstanceWordCount = source->probeInstanceWordCount;
			result->spotOmniLightBitCount = source->spotOmniLightBitCount;
			result->clientWordCount = source->clientWordCount;
			result->lightClientWordCount = source->lightClientWordCount;
			result->umbraType3WordCount = source->umbraType3WordCount;
			result->decalVolumeWordCount = source->decalVolumeWordCount;
			result->dynEntWordCount = source->dynEntWordCount;
			result->dynEntCount = source->dynEntCount;
			result->dynEntBitCount = source->dynEntBitCount;
			result->dynEntLightBitCount = source->dynEntLightBitCount;
			copy_field(result->unknown6398, source->unknown63D8);
			result->unknown6430Count = source->unknown6470Count;
			result->unknown6438 = source->unknown6478;
			convert_static_casters(source->unknown6480, result->unknown6440, order, allocator);
			convert_umbra(source->umbra, result->umbra, name);
			scene_tree::convert(source, result->unknown6498, allocator);
			result->streamTree = name_reference<target::StreamTreeAsset>(source->name.value, allocator);

			copy_field(result->unknown64C0, source->unknown6620);
			result->unknown64C8 = reference<target::Material>(source->unknown6628);
			result->unknown64D0 = reference<target::GfxImage>(source->unknown6630);
			result->waterSystem = reference<target::WaterSystem>(source->waterSystem);
			copy_field(result->unknown64E0, source->unknown6640);
			copy_field(result->unknown6528, source->unknown6688);
			result->unknown6538 = reference<target::GfxImage>(source->unknown6698);
			copy_field(result->unknown6540, source->unknown66A0);
			copy_field(result->unknown6558, source->unknown66B8);
			copy_field(result->decalVolumes, source->decalVolumes);
			copy_field(result->lightGridType, source->lightGridType);
			result->neuralLightGridAvailable = source->neuralLightGridAvailable;
			copy_field(result->lightGridZones, source->lightGridZones);
			result->transientZoneCount = source->transientZoneCount;
			copy_field(result->transientZones, source->transientZones);

			copy_field(result->unknownA9C8, source->unknownAB28);
			result->unknownA9D0Count = source->unknownAB30Count;
			result->unknownA9D0 = convert_array<target::GfxWorldUnknownA9D0>(source->unknownAB30, source->unknownAB30Count, allocator,
				[](const GfxWorldUnknownAB30& from, target::GfxWorldUnknownA9D0& to)
			{
				to.count = from.count;
				to.data = from.data;
			});

			copy_field(result->unknownA9D8, source->unknownAB38);
			result->unknownAA08 = 1;
			result->unknownAA09 = 1;

			convert_weather(source->weather, result->weather, name, allocator);
			result->groundDeformationVis = reference<target::GroundDeformationVis>(source->groundDeformationVis);
			convert_unknown_ad90(source->unknownAD90, result->unknownB0D8[0]);
			result->volumeLighting = convert_volume_lighting(source, name, allocator);
			result->unknownB360 = ~std::uint64_t{};
			result->unknownB368[0] = 1;
			result->unknownB368[2] = 1;

			warn_dropped_data(source, name);
			return result;
		}
	}

	void dump(GfxWorld* asset)
	{
		utils::memory::allocator allocator;
		target::GfxWorld converted{};
		copy_field(converted.name, asset->name);
		converted.data = asset->data ? convert(asset->data, allocator) : nullptr;
		dump_target<target::gfx_world>(target::ASSET_TYPE_GFXWORLD, &converted);

		if (asset->data)
		{
			streamtree::dump(asset->data);
			dump_empty<target::spatial_cinematics, target::SpatialCinematics>(target::ASSET_TYPE_SPATIALCINEMATICS, asset->data);
			dump_empty<target::virtual_cutout_map, target::VirtualCutoutMap>(target::ASSET_TYPE_VIRTUALCUTOUTMAP, asset->data);
		}
	}
}
