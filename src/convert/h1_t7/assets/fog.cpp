#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "fog.hpp"
#include "map_script.hpp"
#include "text_file.hpp"

#include <t7/sun_volume.hpp>

namespace zonetool::h1::converter::t7::fog
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::vec3;

		constexpr auto pi = std::numbers::pi_v<float>;
		constexpr auto to_radians = pi / 180.0f;

		class fog_values
		{
		public:
			explicit fog_values(const std::string& source)
			{
				static const std::regex value(R"re(ent\.(\w+) = \(?([^;)]*)\)?;)re");
				for (std::sregex_iterator match(source.begin(), source.end(), value), end; match != end; ++match)
				{
					std::istringstream stream((*match)[2].str());
					auto& numbers = this->values_[(*match)[1].str()];
					for (std::string number; std::getline(stream, number, ',');)
					{
						numbers.push_back(std::strtof(number.data(), nullptr));
					}
				}
			}

			float number(const std::string& name) const
			{
				const auto found = this->values_.find(name);
				return found != this->values_.end() && !found->second.empty() ? found->second[0] : 0.0f;
			}

			vec3 vector(const std::string& name) const
			{
				const auto found = this->values_.find(name);
				return found != this->values_.end() && found->second.size() == 3 ? vec3{found->second[0], found->second[1], found->second[2]} : vec3{};
			}

		private:
			std::map<std::string, std::vector<float>> values_;
		};

		vec3 to_linear(vec3 color)
		{
			std::ranges::transform(color, color.begin(), [](const float value) { return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f); });
			return color;
		}

		float get_air_phase(const float cos_to_sun)
		{
			return 3.0f / (16.0f * pi) * (1.0f + cos_to_sun * cos_to_sun);
		}

		float get_haze_phase(const float anisotropy, const float cos_to_sun)
		{
			const auto spread = 1.0f - anisotropy * cos_to_sun;
			return (1.0f - anisotropy * anisotropy) / (4.0f * pi * spread * spread);
		}

		vec3 get_density(const fog_model& source)
		{
			return {std::max(source.air[0] + source.haze[0], 1e-4f), std::max(source.air[1] + source.haze[1], 1e-4f), std::max(source.air[2] + source.haze[2], 1e-4f)};
		}
	}

	std::optional<fog_model> read(const std::string& map_name)
	{
		const auto script = std::format("maps/createart/{}_fog_hdr", map_name);
		const auto source_text = text_file::read_rawfile(script + ".gsc");
		const fog_values values(source_text.empty() ? map_script::read(script) : source_text);
		if (values.number("atmosFogEnabled") == 0.0f || values.number("atmosFogHalfPlaneDistance") <= 0.0f)
		{
			ZONETOOL_WARNING("fog \"%s\": the map has no atmosphere fog", map_name.data());
			return {};
		}

		fog_model result{};
		const auto haze_strength = values.number("atmosFogHazeStrength");
		result.air = geometry::scale(to_linear(values.vector("atmosFogSunFogColor")), 1.0f - haze_strength);
		result.haze = geometry::scale(to_linear(values.vector("atmosFogHazeColor")), haze_strength);
		result.light = std::exp2(values.number("atmosFogInScatterStrength") - 2.84f) * 0.001f; // sub_140093450
		result.haze_anisotropy = std::max(-0.999f, 1.0f - 2.0f * values.number("atmosFogHazeSpread")); // 0x140629F53
		result.extinction = std::clamp(values.number("atmosFogExtinctionStrength"), 0.0f, 1.0f);
		result.distance_scale = values.number("atmosFogDistanceScale");
		result.start = values.number("atmosFogStartDistance");
		result.half_distance = values.number("atmosFogHalfPlaneDistance");
		result.sky_distance = values.number("atmosFogSkyDistance");
		result.sun_direction = values.vector("atmosFogSunDirection");
		result.sun_direction = geometry::scale(result.sun_direction, 1.0f / std::max(geometry::length(result.sun_direction), 1e-6f));
		if (values.number("atmosFogHeightFogEnabled") != 0.0f)
		{
			result.base_height = values.number("atmosFogHeightFogBaseHeight");
			result.half_height = values.number("atmosFogHeightFogHalfPlaneDistance");
		}

		if (values.number("atmosFogSkyAngularFalloffEnabled") != 0.0f)
		{
			const auto quarters = values.number("atmosFogSkyFalloffAngleRange") / 90.0f;
			result.sky_start = std::sin(values.number("atmosFogSkyFalloffStartAngle") * to_radians);
			result.sky_range = std::max(std::sin((quarters - std::floor(quarters)) * 90.0f * to_radians) + std::floor(quarters), 1e-3f); // 0x14062A036
		}

		return result;
	}

	void build(const fog_model& source, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		world.worldFogVolumeCount = 1;
		world.worldFogVolumes = allocator.allocate<target::GfxWorldFogVolume>();
		world.worldFogVolumePlaneCount = 6;
		world.worldFogVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
		target::sun_volume::set_box_planes(world.worldFogVolumePlanes, world.mins, world.maxs);

		auto& volume = world.worldFogVolumes[0];
		volume.planeCount = 6;
		volume.fogTransitionTime = 0.001f; // stock
		volume.lightingStateMask = 1;
		volume.unknown2C = 7; // stock, tested by sub_141CAA160

		const auto densities = get_density(source);
		const auto density = (densities[0] + densities[1] + densities[2]) / 3.0f;
		const auto haze = (source.haze[0] + source.haze[1] + source.haze[2]) / 3.0f / density;
		const auto distance_share = std::numbers::ln2_v<float> / source.distance_scale; // BO3 scales the distance by ln 2 (sub_141C4EE10)
		target::GfxConfig_FogBank bank{};
		bank.fogintensity = 1.0f;
		bank.probebakeworldfogdensityscaler = 1.0f;
		bank.sunfogintensity = 1.0f;
		bank.worldfogskysize = 1.0f; // the sky picture has its fog
		bank.basedist = source.start * distance_share;
		bank.halfdist = source.half_distance * distance_share / density;
		bank.baseheight = source.half_height > 0.0f ? source.base_height : 0.0f;
		bank.halfheight = source.half_height > 0.0f ? source.half_height : 65000.0f;
		bank.atmospherefogdensity = 1.0f;
		bank.atmospherehazedensity = haze;
		bank.atmospherehazespread = std::clamp(1.0f - source.haze_anisotropy / 0.999f, 0.0f, 1.0f);
		bank.atmospherehazefadedist = 1.0f;
		bank.atmosphereinscatterstrength = std::log2(source.light / comworld::light_shape::bo3_light_scale);
		bank.atmosphereextinctionstrength = source.extinction;
		bank.atmospheresunstrength = 1.0f;
		bank.atmospherepbramount = 0.0f; // one density for all channels, thin fog has MWR's color then
		for (auto channel = 0; channel < 3; channel++)
		{
			bank._atmospherefogcolor[channel] = haze < 1.0f ? source.air[channel] / density / (1.0f - haze) : 0.0f;
			bank._atmospherehazecolor[channel] = haze > 0.0f ? source.haze[channel] / density / haze : 0.0f;
		}

		std::fill_n(volume.bank, 3, bank);
		target::sun_volume::set_fog_off(volume.bank[3]);
		ZONETOOL_INFO("fog: start %g half distance %g, light %g (2^%g), opacity %g, air %g %g %g, haze share %g", bank.basedist, bank.halfdist, source.light, bank.atmosphereinscatterstrength,
			source.extinction, bank._atmospherefogcolor[0], bank._atmospherefogcolor[1], bank._atmospherefogcolor[2], haze);
	}

	vec3 add_to_sky(const fog_model& source, const vec3& direction, const vec3& color)
	{
		const auto fade = source.sky_range > 0.0f ? 1.0f - std::clamp((direction[2] - source.sky_start) / source.sky_range, 0.0f, 1.0f) : 1.0f;
		const auto depth = std::numbers::ln2_v<float> * std::max(source.sky_distance * source.distance_scale - source.start, 0.0f) / source.half_distance; // TODO: height fog
		const auto cos_to_sun = geometry::dot(direction, source.sun_direction);
		const auto air_phase = get_air_phase(cos_to_sun), haze_phase = get_haze_phase(source.haze_anisotropy, cos_to_sun);
		const auto densities = get_density(source);
		vec3 result{};
		for (auto channel = 0; channel < 3; channel++)
		{
			const auto opacity = source.extinction * (1.0f - std::exp(-densities[channel] * depth)) * fade;
			const auto light = source.light / densities[channel] * (source.air[channel] * air_phase + source.haze[channel] * haze_phase);
			result[channel] = std::lerp(color[channel], light, opacity);
		}

		return result;
	}
}
