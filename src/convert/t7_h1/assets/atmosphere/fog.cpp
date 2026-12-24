#include <std_include.hpp>
#include "fog.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/world_fog.hpp>

namespace zonetool::t7::converter::h1::atmosphere::fog
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;
		namespace world_fog = zonetool::t7::converter::iw7::world_fog;

		using vec3 = std::array<float, 3>;

		constexpr auto ln2 = std::numbers::ln2_v<float>;
		constexpr auto pi = std::numbers::pi_v<float>;
		constexpr auto no_sky_fog_distance = 1.0f; // 0 gives NaN
		constexpr auto far_away = 1000000.0f;

		struct fog_model // transmission = 1 - extinction * (1 - 2^-(absorption * depth))
		{
			vec3 radiance; // of thick fog
			vec3 absorption;
			float extinction;
			float distance_scale; // depth = (distance * distance_scale - start) / half_distance
			float start;
			float half_distance;
			float base_height;
			float half_height;
			float sun_strength;
			vec3 sun_direction;
			float sky_distance;
		};

		fog_model from_atmosphere(const world_fog::fog& source)
		{
			fog_model result{};
			for (auto i = 0; i < 3; i++)
			{
				result.radiance[i] = source.radiance[i] * map::bo3_light_scale;
				result.absorption[i] = source.absorption[i];
				result.sun_direction[i] = source.sun_direction[i];
			}

			result.extinction = source.extinction;
			result.distance_scale = ln2; // sub_141C4EE10
			result.start = source.start;
			result.half_distance = source.half_distance;
			result.base_height = source.base_height;
			result.half_height = source.half_height;
			result.sun_strength = source.sun_strength;
			result.sky_distance = no_sky_fog_distance;
			return result;
		}

		fog_model from_bank(const GfxConfig_FogBank& source)
		{
			fog_model result{};
			for (auto i = 0; i < 3; i++)
			{
				result.radiance[i] = source._fogcolor[i] * source.fogintensity * map::bo3_light_scale;
				result.absorption[i] = 1.0f;
			}

			result.extinction = std::clamp(source.fogopacity, 0.0f, 1.0f);
			result.distance_scale = 1.0f;
			result.start = std::max(source.basedist, 0.0f);
			result.half_distance = source.halfdist;
			result.sun_direction = {0.0f, 0.0f, 1.0f};
			result.sky_distance = source.worldfogskysize > 1000.0f ? source.worldfogskysize : 65000.0f;
			return result;
		}

		std::optional<fog_model> read(const map_source& source)
		{
			if (const auto atmosphere = world_fog::read(source.gfx_world))
			{
				return from_atmosphere(*atmosphere);
			}

			const auto* bank = map::fog_bank(source.gfx_world);
			return bank && bank->fogopacity > 0.0f && bank->halfdist > 0.0f ? std::optional(from_bank(*bank)) : std::nullopt;
		}

		float to_srgb(const float value)
		{
			return value <= 0.0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
		}

		float to_exposure_value(const float radiance) // 0x140093450
		{
			return 2.84f + std::log2(std::max(radiance, 1e-6f) * 1000.0f);
		}

		std::string make_vector(const vec3& value)
		{
			return std::format("( {:.6f}, {:.6f}, {:.6f} )", value[0], value[1], value[2]);
		}

		std::string make_entry(const std::string& vision, const std::optional<fog_model>& source)
		{
			const auto fog = source.value_or(fog_model
			{
				.radiance = {1.0f, 1.0f, 1.0f},
				.absorption = {1.0f, 1.0f, 1.0f},
				.distance_scale = 1.0f,
				.start = far_away,
				.half_distance = far_away,
				.sun_direction = {0.0f, 0.0f, 1.0f},
				.sky_distance = no_sky_fog_distance,
			});

			const auto peak = std::max(std::ranges::max(fog.radiance), 1e-6f);
			vec3 density{}; // H1 has one radiance for all channels, so thin fog keeps BO3's light
			for (auto i = 0; i < 3; i++)
			{
				density[i] = fog.absorption[i] * fog.radiance[i] / peak;
			}

			const auto peak_density = std::max(std::ranges::max(density), 1e-6f);
			vec3 color{};
			vec3 classic_color{};
			for (auto i = 0; i < 3; i++)
			{
				color[i] = to_srgb(density[i] / peak_density);
				classic_color[i] = to_srgb(fog.radiance[i] / peak);
			}

			const auto flat = 4.0f * pi * (1.0f - fog.sun_strength);
			const auto haze_strength = flat / (fog.sun_strength + flat); // haze phase is 1 / 4pi with spread 0.5
			const auto phase_scale = haze_strength > 0.5f ? haze_strength / flat : (1.0f - haze_strength) / fog.sun_strength;
			const auto half_distance = fog.half_distance / peak_density;
			const auto radiance = to_exposure_value(peak);
			const auto has_height = fog.half_height > 0.0f;

			const std::pair<std::string_view, std::string> fields[]
			{
				{"startDist", std::format("{:.3f}", fog.start / fog.distance_scale)},
				{"halfwayDist", std::format("{:.3f}", half_distance / fog.distance_scale)},
				{"red", std::format("{:.6f}", classic_color[0])},
				{"green", std::format("{:.6f}", classic_color[1])},
				{"blue", std::format("{:.6f}", classic_color[2])},
				{"HDRColorIntensity", std::format("{:.6f}", radiance)},
				{"maxOpacity", std::format("{:.6f}", fog.extinction)},
				{"transitionTime", "0"},
				{"sunFogEnabled", "0"},
				{"sunRed", std::format("{:.6f}", classic_color[0])},
				{"sunGreen", std::format("{:.6f}", classic_color[1])},
				{"sunBlue", std::format("{:.6f}", classic_color[2])},
				{"HDRSunColorIntensity", std::format("{:.6f}", radiance)},
				{"sunDir", make_vector(fog.sun_direction)},
				{"sunBeginFadeAngle", "0"},
				{"sunEndFadeAngle", "90"},
				{"normalFogScale", "1"},
				{"skyFogIntensity", "0"},
				{"skyFogMinAngle", "0"},
				{"skyFogMaxAngle", "90"},
				{"atmosFogEnabled", "1"}, // blended surfaces are black without it (0x140629CE0)
				{"atmosFogSunFogColor", make_vector(color)},
				{"atmosFogHazeColor", make_vector(color)},
				{"atmosFogHazeStrength", std::format("{:.6f}", haze_strength)},
				{"atmosFogHazeSpread", "0.5"},
				{"atmosFogExtinctionStrength", std::format("{:.6f}", fog.extinction)},
				{"atmosFogInScatterStrength", std::format("{:.6f}", to_exposure_value(peak / phase_scale))},
				{"atmosFogHalfPlaneDistance", std::format("{:.3f}", half_distance)},
				{"atmosFogStartDistance", std::format("{:.3f}", fog.start)},
				{"atmosFogDistanceScale", std::format("{:.6f}", fog.distance_scale)},
				{"atmosFogSkyDistance", std::format("{:.3f}", fog.sky_distance)},
				{"atmosFogSkyAngularFalloffEnabled", "0"},
				{"atmosFogSkyFalloffStartAngle", "0"},
				{"atmosFogSkyFalloffAngleRange", "90"},
				{"atmosFogSunDirection", make_vector(fog.sun_direction)},
				{"atmosFogHeightFogEnabled", has_height ? "1" : "0"},
				{"atmosFogHeightFogBaseHeight", std::format("{:.3f}", fog.base_height)},
				{"atmosFogHeightFogHalfPlaneDistance", std::format("{:.3f}", has_height ? fog.half_height : 1000.0f)},
			};

			auto entry = std::format("\tent = maps\\mp\\_art::create_vision_set_fog( \"{}\" );\n", vision);
			for (const auto& [key, value] : fields)
			{
				entry += std::format("\tent.{} = {};\n", key, value);
			}

			return entry;
		}
	}

	std::string make_script(const map_source& source)
	{
		const auto fog = read(source);
		return std::format("main()\n{{\n{}\n{}}}\n\nsetupfog()\n{{\n}}\n", make_entry(source.map, fog), make_entry("", fog));
	}

	bool is_in_sky(const map_source& source)
	{
		return world_fog::read(source.gfx_world).has_value();
	}
}
