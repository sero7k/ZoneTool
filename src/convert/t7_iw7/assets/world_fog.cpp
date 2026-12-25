#include <std_include.hpp>
#include "../include.hpp"
#include "../map_common.hpp"

#include "world_fog.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::world_fog
	{
		namespace
		{
			constexpr auto ln2 = 0.69314718f;

			float median_probe_height(const GfxSunVolume& volume)
			{
				const auto& array = volume.reflectionProbes[map::lighting_state()];
				std::vector<float> heights;
				for (auto k = 1u; array.configs && k <= array.localReflectionProbeCount; k++)
				{
					heights.push_back(array.configs[k].config.origin[2]);
				}
				if (heights.empty())
				{
					return 0.0f;
				}
				std::ranges::nth_element(heights, heights.begin() + heights.size() / 2);
				return heights[heights.size() / 2];
			}

			float density_at_viewer(const fog& bank, const float half_height)
			{
				return half_height > 0.0f ? std::exp2(-(bank.viewer_height - bank.base_height) / half_height) : 1.0f;
			}

			float optical_depth(const fog& bank, const float distance, const float rise, const float half_height)
			{
				if (bank.half_distance <= 0.0f)
				{
					return 0.0f;
				}
				auto depth = ln2 * std::max(ln2 * distance - bank.start, 0.0f) / bank.half_distance * density_at_viewer(bank, half_height); // sub_141C4EE10
				if (half_height > 0.0f && std::fabs(rise) > 0.01f)
				{
					const auto h = std::max(ln2 * rise / half_height, -60.0f);
					depth *= std::fabs(h) > 1e-4f ? (1.0f - std::exp(-h)) / h : 1.0f;
				}
				return depth;
			}

			float haze_phase(const fog& bank, const float cos_to_sun)
			{
				const auto k = bank.haze_anisotropy;
				const auto spread = 1.0f - k * cos_to_sun;
				return (1.0f - k * k) / (4.0f * std::numbers::pi_v<float> * spread * spread);
			}

			float transmittance(const fog& bank, const float depth, const int channel)
			{
				return std::clamp(1.0f - bank.extinction * (1.0f - std::exp(-depth * bank.absorption[channel])), 0.0f, 1.0f);
			}
		}

		std::optional<fog> read(const GfxWorld* world)
		{
			const auto* bank = map::fog_bank(world);
			if (!bank || bank->atmosphereextinctionstrength <= 0.0f || bank->atmospherefogdensity <= 0.0f || bank->halfdist <= 0.0f)
			{
				return {};
			}

			fog out{};
			const auto intensity = std::exp2(bank->atmosphereinscatterstrength);
			const auto haze_density = bank->atmospherehazedensity * bank->atmospheresunstrength;
			for (auto c = 0; c < 3; c++)
			{
				const auto air = bank->_atmospherefogcolor[c] * bank->atmospherefogdensity * (1.0f - haze_density); // sub_141C4EE10
				const auto haze = bank->_atmospherehazecolor[c] * bank->atmospherefogdensity * haze_density;
				out.absorption[c] = std::max(air + haze, 1e-4f);
				out.radiance[c] = air * intensity;
				out.haze_radiance[c] = haze * intensity;
			}
			const auto mean = (out.absorption[0] + out.absorption[1] + out.absorption[2]) / 3.0f;
			for (auto& absorption : out.absorption)
			{
				absorption = std::lerp(mean, absorption, bank->atmospherepbramount);
			}
			out.haze_anisotropy = 0.999f * (1.0f - bank->atmospherehazespread);
			out.haze_start = bank->atmospherehazebasedist;
			out.haze_fade_distance = std::max(bank->atmospherehazefadedist, 1e-3f);
			out.extinction = std::clamp(bank->atmosphereextinctionstrength, 0.0f, 1.0f);
			out.start = std::max(bank->basedist, 0.0f);
			out.half_distance = bank->halfdist;
			out.base_height = bank->baseheight;
			out.half_height = bank->halfheight;
			out.sky_half_height = bank->halfheight + bank->skyhalfheightoffset;
			out.sky_distance = bank->worldfogskysize;
			out.sun_strength = std::clamp(bank->atmospheresunstrength, 0.0f, 1.0f);
			if (world->sunVolumes && world->sunVolumeCount)
			{
				const auto& volume = world->sunVolumes[map::main_sun_volume(world)];
				const auto& sun = volume.sun.settings[map::lighting_state()];
				const auto deg2rad = 0.01745329252f;
				const auto pitch = sun.pitch * deg2rad, yaw = sun.yaw * deg2rad;
				out.sun_direction[0] = -std::cos(pitch) * std::cos(yaw);
				out.sun_direction[1] = -std::cos(pitch) * std::sin(yaw);
				out.sun_direction[2] = std::sin(pitch);
				out.viewer_height = median_probe_height(volume);
			}
			return out;
		}

		float phase(const fog& bank, const float cos_to_sun)
		{
			const auto c = std::clamp(cos_to_sun, 0.0f, 1.0f);
			return 1.0f + bank.sun_strength * (0.059683f * (1.0f + c * c) - 1.0f);
		}

		float haze_share(const fog& bank, const float distance)
		{
			return std::clamp((distance - bank.haze_start) / bank.haze_fade_distance, 0.0f, 1.0f);
		}

		void apply_to_sky(const fog& bank, const float direction[3], float (&rgb)[3])
		{
			const auto depth = optical_depth(bank, bank.sky_distance, bank.sky_distance * direction[2], bank.sky_half_height);
			const auto cos_to_sun = direction[0] * bank.sun_direction[0] + direction[1] * bank.sun_direction[1] + direction[2] * bank.sun_direction[2];
			const auto scatter = phase(bank, cos_to_sun);
			const auto haze_scatter = haze_phase(bank, cos_to_sun) * haze_share(bank, bank.sky_distance);
			for (auto c = 0; c < 3; c++)
			{
				const auto t = transmittance(bank, depth, c);
				rgb[c] = rgb[c] * t + (bank.radiance[c] * scatter + bank.haze_radiance[c] * haze_scatter) * (1.0f - t);
			}
		}

		exponential fit_exponential(const fog& bank)
		{
			constexpr auto samples = 128;
			constexpr float weights[3] = { 0.2126f, 0.7152f, 0.0722f };
			const auto start = bank.start / ln2;
			const auto range = bank.half_distance * 4.0f;

			std::array<float, samples> target{};
			for (auto i = 0; i < samples; i++)
			{
				const auto depth = optical_depth(bank, start + range * (i + 1) / samples, 0.0f, bank.half_height);
				for (auto c = 0; c < 3; c++)
				{
					target[i] += weights[c] * transmittance(bank, depth, c);
				}
			}

			auto best = 70000.0f;
			auto best_error = std::numeric_limits<float>::max();
			for (auto half = 1.0f; half <= 70000.0f; half *= 1.01f)
			{
				auto error = 0.0f;
				for (auto i = 0; i < samples; i++)
				{
					const auto t = std::max(std::exp2(-range * (i + 1) / samples / half), 1.0f - bank.extinction);
					error += (t - target[i]) * (t - target[i]);
				}
				if (error < best_error)
				{
					best_error = error;
					best = half;
				}
			}
			return { start, best, bank.extinction };
		}
	}
}
