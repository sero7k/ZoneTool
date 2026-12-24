#include <std_include.hpp>
#include "sprite_light.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/parallel.hpp>
#include <t7_iw7/assets/comworld.hpp>
#include <t7_iw7/assets/probe_lighting.hpp>
#include <t7_iw7/assets/world_lightmap.hpp>

#include <formats/lightgrid/probes.hpp>
#include <formats/lightgrid/sh.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto source_direct_share = 0.25; // fx_compute_sprite_light
		constexpr auto target_direct_share = 0.5; // 0x14062C4B0

		struct light_levels
		{
			double source;
			double target;
		};

		struct sprite_sample
		{
			std::array<float, 3> origin;
			float size;
			double weight;
		};

		double luminance(const double red, const double green, const double blue)
		{
			return red * 0.2126 + green * 0.7152 + blue * 0.0722;
		}

		std::vector<sprite_sample> sample_sprite(const FxElemDef* elem, const placement& place)
		{
			float axis[3][3];
			iw7::map::angles_to_axis(place.angles.data(), axis);
			const auto relative = (elem->flags & FX_ELEM_SPAWN_RELATIVE_TO_EFFECT) != 0;
			std::vector<sprite_sample> samples;
			for (auto i = 0; i <= elem->visStateIntervalCount; i++)
			{
				const auto time = static_cast<float>(i) / static_cast<float>(std::max<int>(elem->visStateIntervalCount, 1));
				const auto life = static_cast<float>(elem->lifeSpanMsec.base) + static_cast<float>(elem->lifeSpanMsec.amplitude) * 0.5f;
				const auto& velocity = elem->velSamples[static_cast<int>(time * static_cast<float>(elem->velIntervalCount))];
				const auto& state = elem->visSamples[i];
				sprite_sample sample{place.origin, state.base.size[0] + state.amplitude.size[0] * 0.5f, 0.0};
				for (auto a = 0; a < 3; a++)
				{
					const auto spawn = elem->spawnOrigin[a].base + elem->spawnOrigin[a].amplitude * 0.5f;
					const auto local = (velocity.local.totalDelta.base[a] + velocity.local.totalDelta.amplitude[a] * 0.5f) * life;
					const auto world = (velocity.world.totalDelta.base[a] + velocity.world.totalDelta.amplitude[a] * 0.5f) * life;
					sample.origin[a] += world + (relative ? 0.0f : spawn);
					for (auto c = 0; c < 3; c++)
					{
						sample.origin[c] += axis[a][c] * (local + (relative ? spawn : 0.0f));
					}
				}

				const auto alpha = static_cast<double>(state.base.color[3] + state.amplitude.color[3]) / 510.0;
				sample.weight = alpha * sample.size * sample.size;
				samples.push_back(sample);
			}

			return samples;
		}
	}

	struct sprite_light::impl
	{
		explicit impl(const GfxWorld* world)
			: sun(iw7::comworld::convert_sun(world))
			, blockers(world)
			, probes(world, iw7::map::lighting_state())
		{
			for (auto volume = 0u; volume < this->probes.volume_count(); volume++)
			{
				this->probes.load(volume);
			}

			const auto& color = this->sun.color;
			this->sun_level = luminance(color[0], color[1], color[2]) / iw7::map::sun_diffuse_brdf_balance;
		}

		double ambient(const float (&origin)[3]) const
		{
			float light[56][3], harmonics[27];
			this->probes.diffuse(this->probes.volume_at(origin), origin, lightgrid_sh::grid_basis_dirs, 56, light);
			lightgrid_probes::project_sh(light, lightgrid_sh::grid_basis_dirs, 56, iw7::map::bo3_light_scale, harmonics);
			return luminance(harmonics[0], harmonics[9], harmonics[18]);
		}

		double sun_seen(const sprite_sample& sample) const // mean over the sprite, upright and across the sun
		{
			constexpr auto steps = 4;
			const auto& dir = this->sun.dir;
			const auto level = std::max(std::hypot(dir[0], dir[1]), 1.0e-6f);
			auto seen = 0.0;
			for (auto i = 0; i < steps * steps; i++)
			{
				const auto along = (static_cast<float>(i % steps) / (steps - 1) * 2.0f - 1.0f) * sample.size;
				const auto above = (static_cast<float>(i / steps) / (steps - 1) * 2.0f - 1.0f) * sample.size;
				const float point[3]{sample.origin[0] - dir[1] / level * along, sample.origin[1] + dir[0] / level * along, sample.origin[2] + above};
				seen += iw7::world_lightmap::sun_fraction(this->blockers, dir, point, nullptr);
			}

			return seen / (steps * steps);
		}

		light_levels evaluate(const sprite_sample& sample) const
		{
			const float origin[3]{sample.origin[0], sample.origin[1], sample.origin[2]};
			const auto harmonic = std::max(this->ambient(origin), 0.0);
			const auto center = static_cast<double>(iw7::world_lightmap::sun_fraction(this->blockers, this->sun.dir, origin, nullptr));
			return
			{
				harmonic * ambient_light_scale + this->sun_level * source_direct_share * this->sun_seen(sample),
				harmonic + this->sun_level * target_direct_share * center,
			};
		}

		zonetool::iw7::ComPrimaryLight sun;
		iw7::world_lightmap::sun_blockers blockers;
		iw7::probe_lighting::evaluator probes;
		double sun_level;
	};

	sprite_light::sprite_light(const GfxWorld* world)
		: impl_(std::make_unique<impl>(world))
	{
	}

	sprite_light::~sprite_light() = default;

	light_match sprite_light::match(const FxElemDef* elem, const std::vector<placement>& places) const
	{
		std::vector<sprite_sample> samples;
		for (const auto& place : places)
		{
			std::ranges::move(sample_sprite(elem, place), std::back_inserter(samples));
		}

		std::vector<light_levels> levels(samples.size());
		iw7::parallel_for(static_cast<std::uint32_t>(samples.size()), [&](const std::uint32_t i, std::uint32_t)
		{
			levels[i] = this->impl_->evaluate(samples[i]);
		});

		auto sum = 0.0, level = 0.0, total = 0.0;
		for (auto i = 0u; i < samples.size(); i++)
		{
			sum += samples[i].weight * std::log(std::max(levels[i].source, 1.0e-6) / std::max(levels[i].target, 1.0e-6));
			level += samples[i].weight * std::log(std::max(levels[i].source, 1.0e-6));
			total += samples[i].weight;
		}

		if (total <= 0.0)
		{
			return {ambient_light_scale, 0.0f};
		}

		return {static_cast<float>(std::exp(sum / total)), static_cast<float>(std::exp(level / total))};
	}
}
