#include <std_include.hpp>

#include "../../include.hpp"
#include "distance_fade.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	namespace
	{
		std::array<float, 129> sample_fade(const ParticleCurveDef& curve)
		{
			std::array<float, 129> samples{};
			for (auto i = 0u; i < samples.size(); i++)
			{
				samples[i] = curve_value(curve, static_cast<float>(i) / static_cast<float>(samples.size() - 1));
			}

			return samples;
		}

		float ramp_error(const std::span<const float> samples, const fade_ramp& ramp, const bool rising)
		{
			auto error = 0.0f;
			for (auto i = 0; i < static_cast<int>(samples.size()); i++)
			{
				const auto progress = std::clamp(static_cast<float>(i - ramp.begin) / static_cast<float>(ramp.end - ramp.begin), 0.0f, 1.0f);
				const auto difference = (rising ? progress : 1.0f - progress) - samples[i];
				error += difference * difference;
			}

			return error;
		}

		fade_ramp fit_ramp(const std::span<const float> samples, const bool rising)
		{
			fade_ramp best{0, static_cast<int>(samples.size()) - 1};
			auto best_error = ramp_error(samples, best, rising);
			for (auto begin = 0; begin < static_cast<int>(samples.size()) - 1; begin++)
			{
				for (auto end = begin + 1; end < static_cast<int>(samples.size()); end++)
				{
					const auto error = ramp_error(samples, {begin, end}, rising);
					if (error < best_error)
					{
						best = {begin, end};
						best_error = error;
					}
				}
			}

			return best;
		}
	}

	void set_distance_fade(const emitter_source& source, zonetool::h1::FxElemDef* elem)
	{
		const auto* spawn = source.find(PARTICLE_MODULE_INIT_SPAWN, &ParticleModuleTypeDef::initSpawn);
		const auto distance = source.emitter->fadeOutMaxDistance;
		if (distance <= 0.0f || !spawn || spawn->m_curves[0].numControlPoints <= 0)
		{
			return;
		}

		const auto samples = sample_fade(spawn->m_curves[0]); // sub_140D0B960
		const auto step = distance / static_cast<float>(samples.size() - 1);
		const auto peak = std::ranges::max(samples);
		const auto is_peak = [&](const float value) { return value >= peak * 0.999f; };
		const auto first_peak = std::ranges::find_if(samples, is_peak) - samples.begin();
		const auto last_peak = samples.size() - 1 - (std::find_if(samples.rbegin(), samples.rend(), is_peak) - samples.rbegin());
		if (first_peak > 0)
		{
			const auto ramp = fit_ramp(std::span(samples).first(first_peak + 1), true);
			elem->fadeOutRange = {static_cast<float>(ramp.begin) * step, static_cast<float>(ramp.end - ramp.begin) * step};
		}
		if (last_peak + 1 < samples.size())
		{
			const auto ramp = fit_ramp(std::span(samples).subspan(last_peak), false);
			elem->fadeInRange = {static_cast<float>(last_peak + ramp.begin) * step, static_cast<float>(ramp.end - ramp.begin) * step};
		}
	}
}
