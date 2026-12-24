#include <std_include.hpp>
#include "lighting.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::t8::converter::t9::lighting
{
	namespace
	{
		namespace target = zonetool::t9;

		void convert_light(const ComPrimaryLight& source, target::ComPrimaryLight& converted)
		{
			std::ranges::copy(source.projection, converted.projection);
			converted.type = target::COM_PRIMARY_LIGHT_TYPE_SPOT; // both T8 types store intensity: color / distance^2 (deferred light shader 0c81e1e40f67f6f1)
			converted.isBoxed = !source.isUnboxed;
			converted.coneEnabled = true;
			std::ranges::copy(source.origin, converted.origin);
			std::ranges::copy(source.dir, converted.dir);
			std::ranges::copy(source.widthAxis, converted.widthAxis);
			std::ranges::copy(source.heightAxis, converted.heightAxis);
			std::memcpy(converted.boxAxes, source.boxAxes, sizeof(converted.boxAxes));
			std::ranges::copy(source.boxCenter, converted.boxCenter);
			std::ranges::copy(source.color, converted.color);
			converted.cosHalfFovOuter = source.cosHalfFovOuter;
			converted.feather = source.feather;
			converted.radius = source.radius;
			converted.fade = 1.0f; // 1 / distance^2 - 1 / radius^2
			converted.apexOffset[0] = source.apexOffset;
			std::ranges::copy(source.emitterSize, converted.emitterSize);
			std::ranges::copy(source.boxMax, converted.boxMax);
			std::ranges::copy(source.boxMin, converted.boxMin);
			std::ranges::copy(source.boxMaxRamp, converted.boxMaxRamp);
			std::ranges::copy(source.boxMinRamp, converted.boxMinRamp);
			converted.shadowNear = 1.0f;
			converted.shadowMapSize = 512;
			converted.shadowMode = source.castsShadow;
			std::memcpy(converted.cookieTransform, source.cookieTransform, sizeof(converted.cookieTransform));
			converted.castsShadow = source.castsShadow;
			std::ranges::copy(source.boundsMin, converted.boundsMin);
			std::ranges::copy(source.boundsMax, converted.boundsMax);
			converted.colorScale = 1.0f;
		}

		void convert_state(const LightingState& source, target::LightingVolumeState& converted)
		{
			converted.sunYaw = source.sunYaw;
			converted.sunPitch = source.sunPitch;
			std::ranges::copy(source.sunColor, converted.sunColor);
			converted.sunIntensity = source.sunIntensity;
			std::ranges::fill(converted.exposureWhite, 1.0f);
			const auto meter_offset = std::log2(1.0f / (2.0f * 0.18f)); // T8 meters as BO3, EV log2(L / 0.18) + 3, T9 log2(2 L) + 3
			converted.exposureEvMin = source.exposureEvMin - meter_offset;
			converted.exposureEvMax = source.exposureEvMax - meter_offset;
			converted.exposureCurveWeight = 1.0f;
			std::ranges::fill(converted.exposureCompensation, DirectX::PackedVector::XMConvertFloatToHalf(0.0f)); // TODO: exposureBias, its sign is not proven
			auto& air = converted.atmosphere;
			air.unitsToMeters = source.air.unitsToMeters;
			air.groundRadius = source.air.groundRadius;
			air.topRadius = source.air.topRadius;
			air.altitudeOffset = source.air.altitudeOffset;
			air.rayleighHeight = source.air.rayleighHeight;
			air.mieHeight = source.air.mieHeight;
			std::ranges::copy(source.air.rayleighExtinction, air.rayleighExtinction);
			air.mieExtinction = source.air.mieExtinction;
			std::memcpy(air.wavelengthToXyz, source.air.wavelengthToXyz, sizeof(air.wavelengthToXyz));
			std::memcpy(air.xyzToRgb, source.air.xyzToRgb, sizeof(air.xyzToRgb));
			std::ranges::copy(source.medium, converted.unknown724);
			std::ranges::copy(source.groundFog, converted.unknown7CC);
		}

		void convert_probe(const LightingReflectionProbe& source, target::LightingReflectionProbe& converted)
		{
			converted.exposure = source.exposure;
			std::ranges::copy(source.avgCubeColor, converted.avgCubeColor);
			std::ranges::copy(source.volumeCoordMul, converted.volumeCoordMul[0]);
			std::ranges::copy(source.volumeCoordAdd, converted.volumeCoordAdd[0]);
			converted.firstBlend = source.firstBlend;
			converted.numBlends = source.numBlends;
			static_assert(sizeof(source.config) == offsetof(target::LightingProbeConfig, unknown108));
			std::memcpy(&converted.config, source.config, sizeof(source.config));
			std::ranges::copy(source.exploderFade, converted.exploderFade);
			std::ranges::copy(source.exploderDisabled, converted.exploderDisabled);
			converted.umbraId = source.umbraId;
		}

		void convert_group(const LightingProbeGroup& source, target::LightingVolumeGroup& converted, converted_assets& assets)
		{
			auto& allocator = assets.allocator;
			converted.imageCount = source.imageCount;
			converted.images = allocator.allocate_array<target::GfxImage*>(source.imageCount);
			for (auto i = 0ull; source.images && i < source.imageCount; i++)
			{
				converted.images[i] = image::convert(source.images[i], assets);
			}

			converted.localProbeCount = source.localProbeCount;
			converted.blendCount = source.blendCount;
			if (source.probes)
			{
				converted.probes = allocator.allocate_array<target::LightingReflectionProbe>(source.localProbeCount + 1);
				for (auto i = 0u; i <= source.localProbeCount; i++)
				{
					convert_probe(source.probes[i], converted.probes[i]);
				}
			}

			static_assert(sizeof(*source.blends) == sizeof(*converted.blends));
			converted.blends = reinterpret_cast<target::LightingProbeBlend*>(source.blends);
		}
	}

	target::Lighting* convert(const Lighting* source, const ComWorld* lights, converted_assets& assets)
	{
		auto& allocator = assets.allocator;
		auto* converted = allocator.allocate<target::Lighting>();
		if (lights)
		{
			converted->primaryLightCount = lights->primaryLightCount;
			converted->primaryLights = allocator.allocate_array<target::ComPrimaryLight>(lights->primaryLightCount);
			for (auto i = 0u; i < lights->primaryLightCount; i++)
			{
				convert_light(lights->primaryLights[i], converted->primaryLights[i]);
			}
		}

		if (!source)
		{
			return converted;
		}

		converted->name = convert_name(source->name);
		converted->volumeCount = std::min(source->volumeCount, 1u); // the others are the empty engine volumes
		converted->volumes = allocator.allocate_array<target::LightingVolume>(converted->volumeCount);
		for (auto v = 0u; v < converted->volumeCount; v++)
		{
			const auto& volume = source->volumes[v];
			for (auto state = 0; state < 4; state++)
			{
				convert_state(volume.states[state], converted->volumes[v].states[state]);
				converted->volumes[v].states[state].sunShadowDistance = volume.sunShadowDistance;
				convert_group(volume.groups[state], converted->volumes[v].groups[state], assets);
				auto& sky = converted->volumes[v].modelRefs[state];
				sky.model = xmodel::convert(volume.skies[state].model, assets);
				sky.image = image::convert(volume.skies[state].image, assets);
			}
		}

		return converted;
	}

	zonetool::t9::FxLightDef* convert_description(const LightDescription* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<target::FxLightDef>(source);
		if (is_new)
		{
			converted->name = convert_name(source->name);
			convert_light(source->light, converted->light);
		}

		return converted;
	}

	const LightingProbeVolume* find_probe_volume(const Lighting* source)
	{
		return source && source->volumeCount ? &source->volumes[0].probeVolumes[0] : nullptr;
	}
}
