#include <std_include.hpp>

#include "../../include.hpp"
#include "flare.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	namespace
	{
		namespace target = zonetool::h1;

		target::FxFloatRange copy_range(const ParticleFloatRange& range)
		{
			return {range.min, range.max};
		}

		float* sample_curve(const ParticleCurveDef& curve, int& interval_count, utils::memory::allocator& allocator)
		{
			std::vector<float> times;
			add_curve_times(times, {&curve, 1});
			interval_count = find_interval_count(times);

			const auto values = allocator.allocate_array<float>(interval_count + 1);
			for (auto i = 0; i <= interval_count; i++)
			{
				values[i] = curve_value(curve, static_cast<float>(i) / static_cast<float>(interval_count));
			}

			return values;
		}

		bool uses_occlusion_query(const ParticleSystemDef* asset, const emitter_source& source)
		{
			return source.state && (asset->flags & PARTICLE_SYSTEM_DEF_FLAG_USE_OCCLUSION_QUERY)
				&& (source.state->flags & PARTICLE_STATE_DEF_FLAG_USE_OCCLUSION_QUERY);
		}
	}

	void set_flare(const emitter_source& source, target::FxElemDef* elem, utils::memory::allocator& allocator)
	{
		const auto flare = allocator.allocate<target::FxFlareDef>();
		elem->extended.flareDef = flare;
		elem->flags2 |= target::FX_ELEM2_USE_EMISSIVE_DRAW;

		const auto* module = source.find(PARTICLE_MODULE_INIT_FLARE, &ParticleModuleTypeDef::initFlare);
		if (!module)
		{
			return;
		}

		flare->position = module->m_position;
		flare->angularRotCount = module->m_angularRotCount;
		flare->flags = static_cast<int>(module->m_flareFlags | target::FX_FLARE_SEPARATE_RADIAL_SCALE_Y); // sub_140D07090
		flare->depthScaleRange = copy_range(module->m_depthScaleRange);
		flare->depthScaleValue = copy_range(module->m_depthScaleValue);
		flare->radialRot = copy_range(module->m_radialRot);
		flare->radialScaleX = copy_range(module->m_radialScaleX);
		flare->radialScaleY = copy_range(module->m_radialScaleY);
		std::copy_n(module->m_direction.v, 3, flare->dir);
		flare->intensityX = sample_curve(module->m_curves[0], flare->intensityXIntervalCount, allocator);
		flare->intensityY = sample_curve(module->m_curves[1], flare->intensityYIntervalCount, allocator);
		flare->srcCosIntensity = sample_curve(module->m_curves[2], flare->srcCosIntensityIntervalCount, allocator);
		flare->srcCosScale = sample_curve(module->m_curves[3], flare->srcCosScaleIntervalCount, allocator);
	}

	void set_occlusion_query(const ParticleSystemDef* asset, const emitter_source& source, target::FxElemDef* elem)
	{
		if (uses_occlusion_query(asset, source))
		{
			elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_USE_OCCLUSION_QUERY);
			elem->flags2 |= target::FX_ELEM2_USE_EMISSIVE_DRAW;
		}
	}

	void set_occlusion_fade(const ParticleSystemDef* asset, target::FxEffectDef* effect)
	{
		for (auto i = 0; i < asset->numEmitters; i++)
		{
			const auto source = read_emitter(&asset->emitterDefs[i]);
			const auto* query = source.find(PARTICLE_MODULE_INIT_OCCLUSION_QUERY, &ParticleModuleTypeDef::initOcclusionQuery);
			if (!query || !uses_occlusion_query(asset, source))
			{
				continue;
			}

			effect->occlusionQueryDepthBias = query->m_fadeOutTime; // shifted iw7 names (sub_140D2D290)
			effect->occlusionQueryFadeIn = static_cast<int>(query->m_scale.min * 1000.0f);
			effect->occlusionQueryFadeOut = static_cast<int>(query->m_scale.max * 1000.0f);
			effect->occlusionQueryScaleRange = {query->m_worldSize[0], query->m_worldSize[1] - query->m_worldSize[0]};
		}
	}

	int flare_size(const target::FxFlareDef* flare)
	{
		const auto sample_count = flare->intensityXIntervalCount + flare->intensityYIntervalCount
			+ flare->srcCosIntensityIntervalCount + flare->srcCosScaleIntervalCount + 4;
		return static_cast<int>(sizeof(target::FxFlareDef) + sample_count * sizeof(float));
	}
}
