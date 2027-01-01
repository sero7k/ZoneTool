#include <std_include.hpp>
#include "light_shape.hpp"

namespace zonetool::h1::converter::t7::comworld::light_shape
{
	namespace
	{
		using parameters = std::array<float, 7>; // in the order of shape

		struct sample
		{
			float depth; // on the axis of a spot light, from the lamp of an omni light
			float tangent;
			float level;
			float weight;
		};

		float smoothstep(const float value)
		{
			const auto t = std::clamp(value, 0.0f, 1.0f);
			return t * t * (3.0f - 2.0f * t);
		}

		float get_source_level(const ComPrimaryLight& light, const float distance, const float cosine) // lmo_sm_lmpb_l0s and l0o, without the inverse square
		{
			const auto is_spot = light.type == GFX_LIGHT_TYPE_SPOT;
			const auto window = (distance * distance + 1.0f) / (light.radius * light.radius) - 1.0f;
			if (window >= 0.0f)
			{
				return 0.0f;
			}

			const auto power = is_spot ? 1.0f : 2.0f;
			const auto begin = std::pow(light.fadeOffset[0], power);
			const auto range = std::pow(light.fadeOffset[1], power) - begin;
			const auto fade = range > 0.001f ? std::clamp(((is_spot ? distance * cosine : distance * distance) - begin) / range, 0.0f, 1.0f) : 1.0f;
			const auto cone = is_spot ? std::clamp((cosine - light.cosHalfFovOuter) / std::max(light.cosHalfFovInner - light.cosHalfFovOuter, 1e-4f), 0.0f, 1.0f) : 1.0f;
			return window * distance * distance / (window - distance * distance) * fade * fade * std::pow(cone, static_cast<float>(light.exponent));
		}

		float get_level(const shape& light, const sample& place, const bool is_spot)
		{
			const auto cone = is_spot ? smoothstep((1.0f - place.tangent / light.tangent) / (1.0f - light.inner_scale)) : 1.0f;
			const auto near_fade = light.near_ramp > 0.001f ? smoothstep((place.depth - light.near_distance) / light.near_ramp) : 1.0f;
			return light.strength * cone * near_fade * smoothstep((light.far_distance - place.depth) / light.far_ramp);
		}

		std::vector<sample> make_samples(const ComPrimaryLight& light)
		{
			constexpr auto distances = 40;
			constexpr auto angles = 40;
			const auto is_spot = light.type == GFX_LIGHT_TYPE_SPOT;
			const auto widest = is_spot ? std::acos(std::clamp(light.cosHalfFovOuter, 0.05f, 1.0f)) : 0.0f;
			std::vector<sample> samples;
			for (auto i = 0; i < distances; i++)
			{
				const auto distance = light.radius * (static_cast<float>(i) + 0.5f) / distances;
				for (auto k = 0; k < (is_spot ? angles : 1); k++)
				{
					const auto angle = std::min(widest * 1.1f, 1.5f) * (static_cast<float>(k) + 0.5f) / angles;
					const auto cosine = std::cos(angle);
					samples.push_back({is_spot ? distance * cosine : distance, std::tan(angle), std::sqrt(get_source_level(light, distance, cosine)), is_spot ? std::sin(angle) : 1.0f});
				}
			}

			return samples;
		}

		shape make_shape(const parameters& values)
		{
			return {values[0], values[1], values[2], values[3], values[4], values[5], values[6]};
		}
	}

	float get_full_distance(const ComPrimaryLight& light)
	{
		return std::max({light.fadeOffset[0], light.bulbRadius, 1.0f});
	}

	shape fit(const ComPrimaryLight& light)
	{
		const auto is_spot = light.type == GFX_LIGHT_TYPE_SPOT;
		const auto samples = make_samples(light);
		const auto reach = light.radius;
		const auto tangent = is_spot ? std::tan(std::acos(std::clamp(light.cosHalfFovOuter, 0.17f, 0.9999f))) : 1.0f;
		const auto fade_range = std::max(light.fadeOffset[1] - light.fadeOffset[0], 0.0f);
		const parameters lowest{0.0f, 0.0f, reach * 0.6f, reach * 0.1f, tangent * 0.2f, 0.02f, 0.5f};
		const parameters highest{std::max(light.fadeOffset[1], 0.0f), std::max(light.fadeOffset[1] * 1.5f, 0.0f), reach, reach, tangent * 1.1f, 0.98f, 1.5f};
		parameters values{light.fadeOffset[0], fade_range, reach, reach, tangent, 0.3f, 1.0f};
		parameters steps{fade_range * 0.25f, fade_range * 0.25f, reach * 0.1f, reach * 0.2f, tangent * 0.2f, 0.2f, 0.2f};
		const auto get_error = [&](const parameters& candidate)
		{
			const auto candidate_shape = make_shape(candidate);
			auto error = 0.0f;
			for (const auto& place : samples)
			{
				const auto difference = std::sqrt(get_level(candidate_shape, place, is_spot)) - place.level;
				error += difference * difference * place.weight;
			}

			return error;
		};

		auto error = get_error(values);
		for (auto pass = 0; pass < 200 && steps[6] > 0.002f; pass++)
		{
			auto is_better = false;
			for (std::size_t i = 0; i < values.size(); i++)
			{
				for (const auto side : {1.0f, -1.0f})
				{
					auto next = values;
					next[i] = std::clamp(next[i] + side * steps[i], lowest[i], highest[i]);
					next[3] = std::min(next[3], next[2] - next[0]); // BO3 keeps the ramp in the range
					if (const auto next_error = get_error(next); next_error < error)
					{
						error = next_error;
						values = next;
						is_better = true;
						break;
					}
				}
			}

			if (!is_better)
			{
				std::ranges::transform(steps, steps.begin(), [](const float step) { return step * 0.5f; });
			}
		}

		auto wanted = 0.0f;
		for (const auto& place : samples)
		{
			wanted += place.level * place.level * place.weight;
		}

		ZONETOOL_INFO("comworld: light at %g %g %g, %.1f %% off in the mean", light.origin[0], light.origin[1], light.origin[2], 100.0f * std::sqrt(error / std::max(wanted, 1e-6f)));
		return make_shape(values);
	}
}
