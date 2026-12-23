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
			if (light.type == COM_PRIMARY_LIGHT_TYPE_AREA)
			{
				return false;
			}

			if (!light.coneEnabled)
			{
				return true;
			}

			return light.cosHalfFovOuter <= std::cos(std::numbers::pi_v<float> * 80.0f / 180.0f);
		}

		float get_emitter_area(const ComPrimaryLight& light) // area lights store radiance
		{
			return light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? 4.0f * light.emitterSize[0] * light.emitterSize[1] : 1.0f;
		}

		bool is_convertible(const ComPrimaryLight& light)
		{
			return light.radius > 1.0f && std::isfinite(light.color[0]) && std::isfinite(light.color[1]) && std::isfinite(light.color[2]);
		}

		bool has_shadow(const ComPrimaryLight& light)
		{
			const auto smallest_radius = 64.0f; // TODO: every T9 lamp has a shadow, stock BO3 leaves the small ones out
			return light.shadowMode && light.radius >= smallest_radius;
		}

		void set_projection(target::GfxConfig_Light& light, const float near_plane, const float reach)
		{
			const auto far_plane = std::max(reach, near_plane + 1.0f);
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

		target::ComPrimaryLight convert_omni(const ComPrimaryLight& source)
		{
			const auto reach = std::max(source.radius + std::max(source.apexOffset[0], 0.0f), 1.0f);
			const auto fade = std::clamp(source.fade > 0.0f ? source.fade : 64.0f / std::max(reach, 64.0f), 0.0f, 1.0f);
			const auto color_scale = std::isfinite(source.colorScale) && source.colorScale > 0.0f ? source.colorScale : 1.0f;
			const auto intensity = color_scale * get_emitter_area(source) * light_unit_scale / (omni_reference_radius * omni_reference_radius);

			target::ComPrimaryLight converted{};
			auto& light = converted.config;
			set_projection(light, std::max(source.shadowNear, 1.0f), reach);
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
			light.shadowQuality = has_shadow(source) ? target::SHADOW_QUALITY_HARD : target::SHADOW_QUALITY_NONE;
			light.mShadowPenumbraRadius = 3.0f; // stock Biodome, Nuk3town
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
			light.mShadowResolutionScale = source.shadowMapSize >= 1024 ? target::SHADOW_DS_1_0X : target::SHADOW_DS_0_5X;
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
			light.umbraId = -1; // culled by its box, not by a tome id (sub_141C9A750)
			return converted;
		}

		target::ComPrimaryLight convert_spot(const ComPrimaryLight& source)
		{
			auto converted = convert_omni(source);
			auto& light = converted.config;

			float back[3];
			std::copy_n(source.dir, 3, back);
			const auto length = std::sqrt(back[0] * back[0] + back[1] * back[1] + back[2] * back[2]);
			for (auto& v : back)
			{
				v /= std::max(length, 1e-6f);
			}

			const float forward[3] = {-back[0], -back[1], -back[2]};
			const float helper[3] = {std::abs(forward[2]) < 0.9f ? 0.0f : 1.0f, 0.0f, std::abs(forward[2]) < 0.9f ? 1.0f : 0.0f};
			float right[3] = {forward[1] * helper[2] - forward[2] * helper[1], forward[2] * helper[0] - forward[0] * helper[2], forward[0] * helper[1] - forward[1] * helper[0]};
			const auto right_length = std::sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
			for (auto& v : right)
			{
				v /= right_length;
			}

			const float up[3] = {forward[1] * right[2] - forward[2] * right[1], forward[2] * right[0] - forward[0] * right[2], forward[0] * right[1] - forward[1] * right[0]};

			const auto cos_outer = std::clamp(source.coneEnabled ? source.cosHalfFovOuter : 0.0f, 0.17f, 0.9999f);
			const auto cos_inner = std::min(cos_outer + (1.0f - cos_outer) * std::clamp(source.feather, 0.0f, 1.0f), 0.99999f);
			const auto tan_outer = std::sqrt(1.0f - cos_outer * cos_outer) / cos_outer;
			const auto tan_inner = std::sqrt(1.0f - cos_inner * cos_inner) / cos_inner;
			const auto apex_offset = std::max(source.apexOffset[0], 0.0f);
			light.cut_off = std::max(source.radius, 1.0f);

			float apex[3];
			for (auto i = 0; i < 3; i++)
			{
				apex[i] = source.origin[i] + back[i] * apex_offset;
			}

			const auto dot = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
			const auto near_plane = std::max(apex_offset + source.shadowNear, 1.0f);
			const auto far_plane = std::max(apex_offset + light.cut_off, near_plane + 1.0f);
			const auto depth_scale = -near_plane / (far_plane - near_plane);
			const auto depth_bias = near_plane * far_plane / (far_plane - near_plane);
			const auto scale = 1.0f / tan_outer;
			std::memset(light.nonSunShadowTransform, 0, sizeof(light.nonSunShadowTransform));
			for (auto i = 0; i < 3; i++)
			{
				light.nonSunShadowTransform[i][0] = scale * right[i];
				light.nonSunShadowTransform[i][1] = scale * up[i];
				light.nonSunShadowTransform[i][2] = depth_scale * forward[i];
				light.nonSunShadowTransform[i][3] = forward[i];
			}

			light.nonSunShadowTransform[3][0] = -scale * dot(right, apex);
			light.nonSunShadowTransform[3][1] = -scale * dot(up, apex);
			light.nonSunShadowTransform[3][2] = -depth_scale * dot(forward, apex) + depth_bias;
			light.nonSunShadowTransform[3][3] = -dot(forward, apex);

			light.type = target::LIGHT_TYPE_SPOT;
			std::copy_n(back, 3, light.wldDir);
			light.cosHalfFov = cos_outer;
			light.cosHalfCull = cos_outer;
			light.finalCosHalfFov = cos_outer;
			light.roundness = 1.0f;
			light.superellipse[0] = tan_inner / tan_outer;
			light.superellipse[1] = 1.0f;
			light.superellipse[2] = tan_inner / tan_outer;
			light.superellipse[3] = 1.0f;
			light.orthoDist = apex_offset;
			std::copy_n(up, 3, light.bulbDirAndLength);
			light.bulbDirAndLength[3] = 0.0f;
			return converted;
		}

		std::vector<target::ComPrimaryLight> convert_lights(const Lighting* lighting, const std::string& map_name)
		{
			std::vector<target::ComPrimaryLight> lights;
			auto spots = 0u;
			auto shadows = 0u;
			auto boxes = 0u;
			auto invalid = 0u;
			for (auto i = 0u; lighting && lighting->primaryLights && i < lighting->primaryLightCount; i++)
			{
				const auto& light = lighting->primaryLights[i];
				if (!is_convertible(light))
				{
					invalid++;
					continue;
				}

				shadows += has_shadow(light);
				boxes += light.isBoxed;
				if (!is_omni(light))
				{
					spots++;
					lights.emplace_back(convert_spot(light));
					continue;
				}

				lights.emplace_back(convert_omni(light));
			}

			if (invalid)
			{
				ZONETOOL_WARNING("comworld \"%s\": %u lights have no range or no finite color", map_name.data(), invalid);
			}

			ZONETOOL_INFO("comworld \"%s\": %zu primary lights, %u spot lights, %u with shadows, %u lose the soft edges of their box", map_name.data(), lights.size(), spots, shadows, boxes);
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
