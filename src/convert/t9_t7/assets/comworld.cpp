#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"

namespace zonetool::t9::converter::t7::comworld
{
	namespace
	{
		namespace target = zonetool::t7;

		const auto omni_reference_radius = 12.0f;

		bool is_omni(const ComPrimaryLight& light)
		{
			if (light.type == COM_PRIMARY_LIGHT_TYPE_OMNI || !light.coneEnabled)
			{
				return true;
			}

			return light.cosHalfFovOuter <= std::cos(std::numbers::pi_v<float> / 4.0f);
		}

		bool is_convertible(const ComPrimaryLight& light)
		{
			return light.radius > 1.0f && std::isfinite(light.color[0]) && std::isfinite(light.color[1]) && std::isfinite(light.color[2]);
		}

		void set_projection(target::GfxConfig_Light& light, const float reach)
		{
			const auto near_plane = 1.0f;
			const auto far_plane = std::max(reach, 2.0f);
			light.nonSunShadowTransform[0][0] = 1.0f;
			light.nonSunShadowTransform[1][1] = 1.0f;
			light.nonSunShadowTransform[2][2] = -near_plane / (far_plane - near_plane);
			light.nonSunShadowTransform[2][3] = 1.0f;
			light.nonSunShadowTransform[3][2] = near_plane * far_plane / (far_plane - near_plane);
		}

		void set_cull_bounds(target::GfxConfig_Light& light, const ComPrimaryLight& source, const float reach)
		{
			for (auto i = 0; i < 3; i++)
			{
				const auto low = std::max(source.boundsMin[i], source.origin[i] - reach);
				const auto high = std::min(source.boundsMax[i], source.origin[i] + reach);
				light.wldCullMin[i] = low < high ? low : source.origin[i] - reach;
				light.wldCullMax[i] = low < high ? high : source.origin[i] + reach;
			}
		}

		target::ComPrimaryLight convert_omni(const ComPrimaryLight& source, const unsigned int index)
		{
			const auto reach = std::max(source.radius + std::max(source.apexOffset[0], 0.0f), 1.0f);
			const auto fade = std::clamp(source.fade > 0.0f ? source.fade : 64.0f / std::max(reach, 64.0f), 0.0f, 1.0f);
			const auto color_scale = std::isfinite(source.colorScale) && source.colorScale > 0.0f ? source.colorScale : 1.0f;
			const auto intensity = color_scale * light_unit_scale / (omni_reference_radius * omni_reference_radius);

			target::ComPrimaryLight converted{};
			auto& light = converted.config;
			set_projection(light, reach);
			light.type = target::LIGHT_TYPE_OMNI;
			for (auto i = 0; i < 3; i++)
			{
				light.origin[i] = source.origin[i];
				light._color[i] = std::max(source.color[i] * intensity, 0.0f);
			}

			light.dAttenuation = omni_reference_radius;
			light.specScale = 1.0f;
			light.cut_off = reach;
			light.far_edge = std::clamp(1.0f - fade, 0.0f, 0.999f);
			light.shadowQuality = target::SHADOW_QUALITY_NONE;
			light.mShadowPenumbraRadius = 1.5f;
			light.shadowUpdate = target::SHADOW_UPDATE_NEVER;
			light.cosHalfFov = std::numbers::sqrt2_v<float> / 2.0f;
			light.roundness = 0.5f;
			light.superellipse[0] = 0.75f;
			light.superellipse[1] = 1.0f;
			light.superellipse[2] = 0.75f;
			light.superellipse[3] = 1.0f;
			light.bulbRadius = 0.01f;
			light.bulbDirAndLength[0] = 1.0f;
			light.cullRadius = reach;
			light.mShadowResolutionScale = target::SHADOW_DS_1_0X;
			light.lightStateMask = 0xF;
			light.exploderFade = 1.0f;
			light.volumetricSampleCount = 8;
			light.volumetricIntensityScale = 1.0f;
			light.cookieTransform[0][0] = 0.5f;
			light.cookieTransform[0][3] = 0.5f;
			light.cookieTransform[1][1] = -0.5f;
			light.cookieTransform[1][3] = 0.5f;
			light.cookieScale[0] = 1.0f;
			light.cookieScale[1] = 1.0f;
			set_cull_bounds(light, source, reach);
			light.umbraId = static_cast<int>(0x30000 | (index & 0xFFFF));
			return converted;
		}

		std::vector<target::ComPrimaryLight> convert_lights(const Lighting* lighting, const std::string& map_name)
		{
			std::vector<target::ComPrimaryLight> lights;
			auto narrow_spots = 0u;
			auto invalid = 0u;
			for (auto i = 0u; lighting && lighting->primaryLights && i < lighting->primaryLightCount; i++)
			{
				const auto& light = lighting->primaryLights[i];
				if (!is_convertible(light))
				{
					invalid++;
					continue;
				}

				if (!is_omni(light))
				{
					narrow_spots++;
					continue;
				}

				lights.emplace_back(convert_omni(light, static_cast<unsigned int>(lights.size())));
			}

			if (narrow_spots)
			{
				ZONETOOL_WARNING("comworld \"%s\": %u spot lights narrower than 90 degrees are not converted", map_name.data(), narrow_spots); // TODO: T7 spot fields
			}

			if (invalid)
			{
				ZONETOOL_WARNING("comworld \"%s\": %u lights have no range or no finite color", map_name.data(), invalid);
			}

			ZONETOOL_INFO("comworld \"%s\": %zu primary lights", map_name.data(), lights.size());
			return lights;
		}
	}

	const Lighting* find_lighting(const Districts* asset)
	{
		if (!asset || !asset->world)
		{
			return nullptr;
		}

		const auto* loaded_world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(asset->world->name)));
		const auto* world = loaded_world ? loaded_world : asset->world;
		if (!world->lighting)
		{
			return nullptr;
		}

		const auto* loaded = static_cast<const Lighting*>(db_find_asset(ASSET_TYPE_LIGHTING, xhash_name(world->lighting->name)));
		return loaded ? loaded : world->lighting;
	}

	unsigned int dump(const Districts* asset, const std::string& map_name)
	{
		const auto* lighting = find_lighting(asset);
		if (!lighting)
		{
			ZONETOOL_WARNING("comworld \"%s\": the districts have no lighting, the map has no primary lights", map_name.data());
		}

		auto lights = convert_lights(lighting, map_name);
		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);

		target::ComWorld world{};
		world.name = world_name.data();
		world.isInUse = 1;
		world.primaryLightCount = static_cast<target::uint>(lights.size());
		world.primaryLights = lights.empty() ? nullptr : lights.data();

		target::ComUmbraVolume everywhere{};
		std::fill_n(everywhere.min, 3, -FLT_MAX);
		std::fill_n(everywhere.max, 3, FLT_MAX);
		target::ComWorldVolumeSet volume_set{};
		volume_set.name = "__default__";
		volume_set.boundsCount = 1;
		volume_set.bounds = &everywhere;
		world.volumeSetCount = 1; // read by the Umbra setup (sub_141C99DF0)
		world.volumeSets = &volume_set;

		write_asset(target::ASSET_TYPE_COMWORLD, &world, world_name);
		return world.primaryLightCount;
	}
}
