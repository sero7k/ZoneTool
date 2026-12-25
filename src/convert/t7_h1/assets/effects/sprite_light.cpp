#include <std_include.hpp>
#include "sprite_light.hpp"
#include "../comworld.hpp"
#include "../comworld/light_shape.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/parallel.hpp>
#include <t7_iw7/assets/light_fit.hpp>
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

		double luminance(const double red, const double green, const double blue)
		{
			return red * 0.2126 + green * 0.7152 + blue * 0.0722;
		}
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

	struct sprite_light::impl
	{
		struct local_light
		{
			const GfxConfig_Light* source;
			const target::ComPrimaryLight* light;
			double source_brightness;
			double target_brightness;
			std::uint16_t index;
		};

		explicit impl(const map_source& source)
			: sun(comworld::convert_sun(source.gfx_world))
			, blockers(source.gfx_world)
			, probes(source.gfx_world, iw7::map::lighting_state())
		{
			for (auto volume = 0u; volume < this->probes.volume_count(); volume++)
			{
				this->probes.load(volume);
			}

			const auto& color = this->sun.color;
			this->sun_level = luminance(color[0], color[1], color[2]);
			this->add_local_lights(source);
		}

		void add_local_lights(const map_source& source)
		{
			const auto* world = comworld::get(source);
			for (auto i = 0u; world && i < source.com_world->primaryLightCount; i++)
			{
				const auto index = comworld::find_light(source, i);
				if (!index)
				{
					continue;
				}

				const auto& config = source.com_world->primaryLights[i].config;
				const auto& light = world->primaryLights[*index];
				this->lights.push_back({&config, &light, luminance(config._color[0], config._color[1], config._color[2]) * config.exploderFade * iw7::map::bo3_light_scale,
					luminance(light.color[0], light.color[1], light.color[2]), *index});
			}
		}

		light_levels evaluate_local_lights(const iw7::light_fit::vec3& position) const
		{
			light_levels result{};
			for (const auto& local : this->lights)
			{
				iw7::light_fit::vec3 to_light{};
				for (auto axis = 0; axis < 3; axis++)
				{
					to_light[axis] = local.light->origin[axis] - position[axis];
				}

				const auto distance = std::hypot(to_light[0], to_light[1], to_light[2]);
				if (distance >= local.light->radius || distance < 1.0e-3)
				{
					continue;
				}

				auto end = position;
				for (auto axis = 0; axis < 3; axis++)
				{
					to_light[axis] /= distance;
					end[axis] += to_light[axis] * std::max(distance - 1.0, 0.0); // near plane of the shadow map
				}

				if (!this->blockers.blocked(position.data(), end.data()))
				{
					const auto image = static_cast<double>(comworld::get_image_level(local.index, position));
					result.source += iw7::light_fit::level_in_air(*local.source, position) * local.source_brightness * image;
					result.target += comworld::light_shape::get_level(*local.light, position, to_light) * local.target_brightness * image;
				}
			}

			return result;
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
			const auto local = this->evaluate_local_lights({origin[0], origin[1], origin[2]});
			return
			{
				harmonic * ambient_light_scale + (this->sun_level * this->sun_seen(sample) + local.source) * source_direct_share,
				harmonic + (this->sun_level * center + local.target) * target_direct_share,
			};
		}

		target::ComPrimaryLight sun; // fx_compute_sprite_light reads the sun shadow tree
		iw7::world_lightmap::sun_blockers blockers;
		iw7::probe_lighting::evaluator probes;
		double sun_level;
		std::vector<local_light> lights;
	};

	sprite_light::sprite_light(const map_source& source)
		: impl_(std::make_unique<impl>(source))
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
			return {ambient_light_scale, 0.0f, 1.0f};
		}

		light_match result{static_cast<float>(std::exp(sum / total)), static_cast<float>(std::exp(level / total)), 0.0f};
		for (auto i = 0u; i < samples.size(); i++)
		{
			const auto excess = static_cast<float>(levels[i].target * result.scale / std::max(levels[i].source, 1.0e-6));
			if (samples[i].weight > 0.0 && excess > result.worst)
			{
				result.worst = excess;
				result.worst_place = samples[i].origin;
				result.worst_level = static_cast<float>(levels[i].source);
			}
		}

		return result;
	}
}
