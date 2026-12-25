#include <std_include.hpp>

#include "../../include.hpp"
#include "emitter.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	emitter_source read_emitter(const ParticleEmitterDef* emitter)
	{
		emitter_source source{emitter, emitter->stateDefs, {}};
		if (!source.state || !source.state->moduleGroupDefs)
		{
			return source;
		}

		for (auto group = 0; group < PARTICLE_MODULE_GROUP_COUNT; group++)
		{
			const auto& module_group = source.state->moduleGroupDefs[group];
			for (auto i = 0; i < module_group.numModules; i++)
			{
				const auto& module = module_group.moduleDefs[i];
				if ((module.moduleData.moduleBase.m_flags & PARTICLE_MODULE_FLAG_DISABLED) == 0)
				{
					source.modules.try_emplace(module.moduleType, &module.moduleData);
				}
			}
		}

		return source;
	}

	float curve_value(const ParticleCurveDef& curve, const float time)
	{
		if (!curve.controlPoints || curve.numControlPoints <= 0)
		{
			return 0.0f;
		}

		const auto points = curve.controlPoints;
		if (time <= points[0].time || curve.numControlPoints == 1)
		{
			return points[0].value * curve.scale;
		}

		for (auto i = 1; i < curve.numControlPoints; i++)
		{
			if (time <= points[i].time)
			{
				const auto span = points[i].time - points[i - 1].time;
				const auto lerp = span > 0.0f ? (time - points[i - 1].time) / span : 1.0f;
				return (points[i - 1].value + (points[i].value - points[i - 1].value) * lerp) * curve.scale;
			}
		}

		return points[curve.numControlPoints - 1].value * curve.scale;
	}

	sample_range curve_range(const ParticleCurveDef& first, const ParticleCurveDef& second, const unsigned int flags, const float time)
	{
		const auto base = curve_value(first, time);
		const auto other = (flags & PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES) ? curve_value(second, time) : base;
		return {base, other - base};
	}

	void add_curve_times(std::vector<float>& times, const std::span<const ParticleCurveDef> curves)
	{
		for (const auto& curve : curves)
		{
			for (auto i = 0; curve.controlPoints && i < curve.numControlPoints; i++)
			{
				times.emplace_back(std::clamp(curve.controlPoints[i].time, 0.0f, 1.0f));
			}
		}
	}

	int find_interval_count(const std::vector<float>& times)
	{
		for (auto count = 1; count < 64; count++)
		{
			const auto is_sampled = std::ranges::all_of(times, [&](const float time)
			{
				const auto sample = time * static_cast<float>(count);
				return std::abs(std::round(sample) - sample) <= static_cast<float>(count) / 256.0f;
			});

			if (is_sampled)
			{
				return count;
			}
		}

		return 64;
	}
}
