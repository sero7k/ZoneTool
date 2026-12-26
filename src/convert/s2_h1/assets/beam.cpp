#include <std_include.hpp>

#include "../include.hpp"
#include "beam.hpp"
#include "fxeffectdef.hpp"
#include "sound.hpp"
#include "xmodel.hpp"

namespace zonetool::s2::converter::h1::beam
{
	namespace
	{
		void set_curve_bounds(XModel* model)
		{
			auto* base = model->base;
			base->radius = 1.0f;
			base->boundsMidPoint[0] = 0.5f;
			base->boundsMidPoint[1] = 0.0f;
			base->boundsMidPoint[2] = 0.0f;
			base->boundsHalfSize[0] = 0.5f;
			base->boundsHalfSize[1] = 0.2f;
			base->boundsHalfSize[2] = 0.2f;
		}

		void limit_loop(FxEffectDef* effect)
		{
			constexpr auto shot_interval = 200;
			if (effect->msecLoopingLife != std::numeric_limits<int>::max())
			{
				return;
			}

			effect->msecLoopingLife = shot_interval;
			for (auto i = 0; i < effect->elemDefCountLooping; i++)
			{
				auto& looping = const_cast<FxElemDef&>(effect->elemDefs[i]).spawn.looping;
				looping.count = std::max(shot_interval / std::max(looping.intervalMsec, 1), 1);
			}
		}

		void dump_stream_model(XModel* model)
		{
			set_curve_bounds(model);
			xmodel::reference(model);
		}
	}

	void dump(BeamDef* asset)
	{
		for (auto* effect : asset->effects)
		{
			if (effect)
			{
				limit_loop(effect);
				fxeffectdef::dump(effect);
			}
		}

		for (const auto* list : {asset->sounds[0], asset->sounds[1], asset->sounds[2], asset->sounds[3], asset->sounds2[0], asset->sounds2[1]})
		{
			if (list)
			{
				sound::dump_used(list->name);
			}
		}

		for (auto* model : asset->models)
		{
			if (model)
			{
				dump_stream_model(model);
			}
		}
	}
}
