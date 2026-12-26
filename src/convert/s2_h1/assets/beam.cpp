#include <std_include.hpp>

#include "../include.hpp"
#include "beam.hpp"
#include "fxeffectdef.hpp"
#include "sound.hpp"
#include "xmodel.hpp"

#include <h1/assets/fxeffectdef.hpp>

namespace zonetool::s2::converter::h1::beam
{
	namespace
	{
		constexpr float stream_length = 600.0f;

		void scale_displacement(const Material* material)
		{
			static std::unordered_set<const MaterialConstantDef*> scaled;
			const auto* owner = material;
			while (!owner->constantTable && owner->parentMaterial)
			{
				owner = owner->parentMaterial;
			}

			for (auto i = 0; i < owner->constantCount; i++)
			{
				auto& constant = owner->constantTable[i];
				if (std::string_view(constant.name, strnlen(constant.name, sizeof(constant.name))).starts_with("fxDisplacem") && scaled.insert(&constant).second)
				{
					ZONETOOL_INFO("Stream material \"%s\": displacement %g", material->name, constant.literal[0]);
					constant.literal[0] /= stream_length;
				}
			}
		}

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

		void dump_stream_model(XModel* model)
		{
			for (auto i = 0; i < model->base->numsurfs; i++)
			{
				scale_displacement(model->materialHandles[i]);
			}

			set_curve_bounds(model);
			xmodel::reference(model);
		}

		void dump_stream_effect(const BeamDef* asset)
		{
			utils::memory::allocator allocator;
			auto* model = allocator.allocate<zonetool::h1::XModel>();
			model->name = asset->models[0]->name;

			zonetool::h1::FxElemVisStateSample samples[2]{};
			for (auto& sample : samples)
			{
				std::ranges::fill(sample.base.color, 1.0f);
				std::ranges::fill(sample.base.emissiveScale, 1.0f);
				sample.base.size[0] = stream_length;
				sample.base.size[1] = stream_length;
				sample.base.scale = stream_length;
			}

			zonetool::h1::FxElemVelStateSample velocities[2]{};
			zonetool::h1::FxElemDef elem{};
			elem.flags = static_cast<zonetool::h1::FxElemDefFlags>(zonetool::h1::FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | zonetool::h1::FX_ELEM_RUN_RELATIVE_TO_EFFECT);
			elem.spawn.oneShot.count.base = 1;
			elem.lifeSpanMsec.base = 200;
			elem.elemType = zonetool::h1::FX_ELEM_TYPE_MODEL;
			elem.visualCount = 1;
			elem.velIntervalCount = 1;
			elem.visStateIntervalCount = 1;
			elem.velSamples = velocities;
			elem.visSamples = samples;
			elem.visuals.instance.model = model;
			elem.emissiveScaleScale = 1.0f;

			zonetool::h1::FxEffectDef effect{};
			effect.name = allocator.duplicate_string(std::format("vfx/beam/{}", asset->name));
			effect.elemDefCountOneShot = 1;
			effect.elemMaxRadius = stream_length;
			effect.elemDefs = &elem;
			effect.totalSize = static_cast<int>(sizeof(effect) + sizeof(elem) + sizeof(samples) + sizeof(velocities) + std::strlen(effect.name) + 1);
			zonetool::h1::fx_effect_def::dump(&effect);
			add_csv_row("fx", effect.name);
		}
	}

	void dump(BeamDef* asset)
	{
		for (auto* effect : asset->effects)
		{
			if (effect)
			{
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

		if (asset->models[0])
		{
			dump_stream_effect(asset);
		}
	}
}
