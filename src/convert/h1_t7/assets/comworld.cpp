#include <std_include.hpp>
#include "baked_light.hpp"
#include "comworld.hpp"
#include "geometry.hpp"
#include "comworld/light_pictures.hpp"
#include "comworld/light_shape.hpp"

namespace zonetool::h1::converter::t7::comworld
{
	namespace
	{
		namespace target = zonetool::t7;

		using vec3 = std::array<float, 3>;

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		vec3 normalize(const vec3& v)
		{
			const auto length = std::max(std::sqrt(dot(v, v)), 1e-6f);
			return {v[0] / length, v[1] / length, v[2] / length};
		}

		float get_spot_rotation(const vec3& forward, const vec3& right) // from the level right axis, 543 of 543 stock spots
		{
			const auto yaw = forward[0] != 0.0f || forward[1] != 0.0f ? std::atan2(forward[1], forward[0]) : 0.0f;
			const vec3 level_right{std::sin(yaw), -std::cos(yaw), 0.0f};
			return std::atan2(dot(right, cross(level_right, forward)), dot(right, level_right));
		}

		target::GfxConfig_Light make_light(const ComPrimaryLight& source, const light_shape::shape& shape)
		{
			constexpr auto stock_softness = 3.0f; // Biodome, Nuk3town
			target::GfxConfig_Light light{};
			light.dAttenuation = light_shape::get_full_distance(source);
			constexpr auto diffuse_share = 0.7f; // of N.L on rough paint, BO3 0.62 x (1 - (1 - N.L x (1 - N.V / 2))^2)
			const auto scale = shape.strength / (diffuse_share * light_shape::bo3_light_scale * light.dAttenuation * light.dAttenuation);
			for (auto axis = 0; axis < 3; axis++)
			{
				light.origin[axis] = source.origin[axis];
				light._color[axis] = source.color[axis] * scale;
				light.wldCullMin[axis] = source.origin[axis] - source.radius;
				light.wldCullMax[axis] = source.origin[axis] + source.radius;
			}

			const auto range = shape.far_distance - shape.near_distance;
			light.specScale = diffuse_share;
			light.cut_on = shape.near_distance;
			light.cut_off = shape.far_distance;
			light.near_edge = std::clamp(shape.near_ramp / range, 0.0f, 1.0f);
			light.far_edge = std::clamp(1.0f - shape.far_ramp / range, 0.0f, 0.999f);
			light.shadowQuality = target::SHADOW_QUALITY_HARD;
			light.mShadowPenumbraRadius = stock_softness;
			light.shadowUpdate = target::SHADOW_UPDATE_NEVER;
			light.mShadowResolutionScale = target::SHADOW_DS_1_0X;
			light.bulbRadius = std::max(source.bulbRadius, 0.01f);
			light.cullRadius = source.radius;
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
			light.umbraId = -1; // culled by its box (sub_141C9A750)
			return light;
		}

		target::GfxConfig_Light convert_omni(const ComPrimaryLight& source)
		{
			const auto shape = light_shape::fit(source);
			auto light = make_light(source, shape);
			const auto near_plane = 1.0f; // equal to the casters (sub_141C4C390)
			const auto far_plane = near_plane + shape.far_distance;
			light.type = target::LIGHT_TYPE_OMNI;
			light.nonSunShadowTransform[0][0] = 1.0f;
			light.nonSunShadowTransform[1][1] = 1.0f;
			light.nonSunShadowTransform[2][2] = -near_plane / (far_plane - near_plane);
			light.nonSunShadowTransform[2][3] = 1.0f;
			light.nonSunShadowTransform[3][2] = near_plane * far_plane / (far_plane - near_plane);
			light.cosHalfFov = std::numbers::sqrt2_v<float> / 2.0f;
			light.roundness = 0.5f;
			light.superellipse[0] = 0.75f;
			light.superellipse[1] = 1.0f;
			light.superellipse[2] = 0.75f;
			light.superellipse[3] = 1.0f;
			const vec3 tube{source.bulbLength[0], source.bulbLength[1], source.bulbLength[2]}; // half of the tube
			const auto half_length = std::sqrt(dot(tube, tube));
			light.bulbDirAndLength[0] = 1.0f;
			if (half_length > 0.0f)
			{
				std::ranges::copy(normalize(tube), light.bulbDirAndLength);
				light.bulbDirAndLength[3] = half_length * 2.0f;
			}

			return light;
		}

		target::GfxConfig_Light convert_spot(const ComPrimaryLight& source)
		{
			const auto shape = light_shape::fit(source);
			auto light = make_light(source, shape);
			const auto back = normalize({source.dir[0], source.dir[1], source.dir[2]});
			const vec3 forward{-back[0], -back[1], -back[2]};
			vec3 wanted_up{source.up[0], source.up[1], source.up[2]};
			if (std::abs(dot(forward, normalize(wanted_up))) > 0.99f)
			{
				wanted_up = std::abs(forward[2]) < 0.9f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f};
			}

			const auto right = normalize(cross(forward, wanted_up));
			const auto up = cross(right, forward);
			const vec3 origin{source.origin[0], source.origin[1], source.origin[2]};
			const auto near_plane = std::max(shape.near_distance, 1.0f); // equal to the casters (sub_141C4C5F0)
			const auto far_plane = near_plane + shape.far_distance - shape.near_distance;
			const auto depth_scale = -near_plane / (far_plane - near_plane);
			for (auto axis = 0; axis < 3; axis++)
			{
				light.nonSunShadowTransform[axis][0] = right[axis] / shape.tangent;
				light.nonSunShadowTransform[axis][1] = up[axis] / shape.tangent;
				light.nonSunShadowTransform[axis][2] = depth_scale * forward[axis];
				light.nonSunShadowTransform[axis][3] = forward[axis];
				light.wldDir[axis] = back[axis];
				light.bulbDirAndLength[axis] = up[axis];
			}

			light.nonSunShadowTransform[3][0] = -dot(right, origin) / shape.tangent;
			light.nonSunShadowTransform[3][1] = -dot(up, origin) / shape.tangent;
			light.nonSunShadowTransform[3][2] = -depth_scale * dot(forward, origin) + near_plane * far_plane / (far_plane - near_plane);
			light.nonSunShadowTransform[3][3] = -dot(forward, origin);

			const auto cos_outer = 1.0f / std::sqrt(1.0f + shape.tangent * shape.tangent);
			light.type = target::LIGHT_TYPE_SPOT;
			light.spotRotation = get_spot_rotation(forward, right);
			light.cosHalfFov = cos_outer;
			light.cosHalfCull = cos_outer;
			light.finalCosHalfFov = cos_outer;
			light.roundness = 1.0f;
			for (auto side = 0; side < 2; side++)
			{
				light.superellipse[side * 2] = shape.inner_scale;
				light.superellipse[side * 2 + 1] = 1.0f;
			}

			return light;
		}

		bool set_picture(const ComPrimaryLight& source, target::ComPrimaryLight& converted)
		{
			const auto picture = light_pictures::add(source);
			if (!picture)
			{
				return false;
			}

			auto& light = converted.config;
			converted.cookieIndex = picture->index;
			const auto source_tangent = std::sqrt(1.0f - source.cosHalfFovExpanded * source.cosHalfFovExpanded) / source.cosHalfFovExpanded;
			const auto tangent = 1.0f / geometry::length({light.nonSunShadowTransform[0][0], light.nonSunShadowTransform[1][0], light.nonSunShadowTransform[2][0]});
			light.cookieAngle = source.cucRotationOffsetRad; // one formula in both games (h1_1.4 0x1405C4B60, t7 0x141C4BB20)
			light.cookieRotation = source.cucRotationSpeedRad;
			for (auto axis = 0; axis < 3; axis++)
			{
				light._color[axis] *= picture->peak;
			}

			for (auto axis = 0; axis < 2; axis++)
			{
				light.cookieScale[axis] = source.cucScaleVector[axis] * tangent / source_tangent;
				light.cookieScroll[axis] = source.cucScrollVector[axis];
				light.cookieOffset[axis] = source.cucTransVector[axis];
			}

			return true;
		}
	}

	std::uint32_t dump(const map_source& map)
	{
		if (!map.com_world)
		{
			ZONETOOL_WARNING("comworld \"%s\": the zone has no lights", map.name.data());
		}

		std::vector<target::ComPrimaryLight> lights;
		auto spots = 0u;
		for (auto i = 0u; map.com_world && i < map.com_world->primaryLightCount; i++)
		{
			const auto& source = map.com_world->primaryLights[i];
			if (source.type != GFX_LIGHT_TYPE_SPOT && source.type != GFX_LIGHT_TYPE_OMNI) // the sun is part of the gfxworld in BO3
			{
				continue;
			}

			const auto is_spot = source.type == GFX_LIGHT_TYPE_SPOT;
			auto& light = lights.emplace_back();
			light.config = is_spot ? convert_spot(source) : convert_omni(source);
			spots += is_spot;
			constexpr auto least_dark = 0.15f; // less is no closer to MWR with a shadow (11 lamps of mp_crash)
			if (const auto dark = source.canUseShadowMap || !map.gfx_world ? 1.0f : baked_light::get_dark_share(map.gfx_world, map.com_world, i); dark < least_dark)
			{
				light.config.shadowQuality = target::SHADOW_QUALITY_NONE;
				ZONETOOL_INFO("comworld \"%s\": light %u throws no shadow, %.2f of its light is dark in MWR", map.name.data(), i, dark);
			}

			if (!source.defName || std::string_view(source.defName) == "light_point_linear")
			{
				continue;
			}

			if (!is_spot || !set_picture(source, light))
			{
				ZONETOOL_WARNING("comworld \"%s\": light %u loses its picture \"%s\"", map.name.data(), i, source.defName);
				continue;
			}

			ZONETOOL_INFO("comworld \"%s\": light %u has picture \"%s\", cone %g %g, turn %g %g, scale %g %g, offset %g %g, scroll %g %g", map.name.data(), i, source.defName, source.cosHalfFovOuter,
				source.cosHalfFovExpanded, source.cucRotationOffsetRad, source.cucRotationSpeedRad, source.cucScaleVector[0], source.cucScaleVector[1], source.cucTransVector[0], source.cucTransVector[1],
				source.cucScrollVector[0], source.cucScrollVector[1]);
		}

		const auto name = std::format("maps/mp/{}.d3dbsp", map.name);
		target::ComUmbraVolume everywhere{};
		std::fill_n(everywhere.min, 3, -FLT_MAX);
		std::fill_n(everywhere.max, 3, FLT_MAX);
		target::ComWorldVolumeSet volume_set{};
		volume_set.name = "__default__";
		volume_set.boundsCount = 1;
		volume_set.bounds = &everywhere;

		target::ComWorld world{};
		world.name = name.data();
		world.isInUse = 1;
		world.primaryLightCount = static_cast<std::uint32_t>(lights.size());
		world.primaryLights = lights.empty() ? nullptr : lights.data();
		world.volumeSetCount = 1; // read by the Umbra setup (sub_141C99DF0)
		world.volumeSets = &volume_set;
		ZONETOOL_INFO("comworld \"%s\": %zu lights, %u spot lights", map.name.data(), lights.size(), spots);
		write_asset(target::ASSET_TYPE_COMWORLD, &world, name);
		return world.primaryLightCount;
	}
}
