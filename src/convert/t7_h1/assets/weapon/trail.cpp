#include <std_include.hpp>
#include "trail.hpp"
#include "parts.hpp"
#include "../effects.hpp"

#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::weapon::trail
{
	namespace
	{
		constexpr auto piece_count = 8;

		FxElemDef make_flash(const FxEffectDef* flash)
		{
			FxElemDef elem{};
			elem.flags = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | FX_ELEM_RUN_RELATIVE_TO_EFFECT;
			elem.elemType = FX_ELEM_TYPE_RUNNER;
			elem.spawn.oneShot.count.base = 1;
			elem.lifeSpanMsec.base = 1;
			elem.visualCount = 1;
			elem.visuals.instance.effectDef.name = flash->name;
			return elem;
		}

		float sample_alpha(const TracerDef* tracer, const float fraction)
		{
			const auto stage = fraction * static_cast<float>(std::size(tracer->colors) - 1);
			const auto index = static_cast<int>(stage);
			return std::lerp(tracer->colors[index][3], tracer->colors[index + 1][3], stage - static_cast<float>(index));
		}

		std::array<FxElemVisStateSample, 2> make_samples(const TracerDef* tracer, const int piece)
		{
			std::array<FxElemVisStateSample, 2> samples{};
			const auto alpha = sample_alpha(tracer, (static_cast<float>(piece) + 0.5f) / piece_count);
			for (auto i = 0; i < 2; i++)
			{
				auto& state = samples[i].base;
				for (auto channel = 0; channel < 3; channel++)
				{
					state.color[channel] = static_cast<std::uint8_t>(std::lround(std::clamp(tracer->colors[0][channel], 0.0f, 1.0f) * 255.0f));
				}

				state.color[3] = i ? 0 : static_cast<std::uint8_t>(std::lround(alpha * 255.0f));
				state.size[0] = tracer->beamWidth * (i ? tracer->fadeScale : 1.0f);
				state.size[1] = tracer->beamLength / piece_count * 0.5f;
				state.scale = 1.0f;
				state.intensity = 1.0f;
				state.childScale = 1.0f;
			}

			return samples;
		}

		FxElemDef make_piece(const TracerDef* tracer, const int piece, FxElemVisStateSample* samples)
		{
			FxElemDef elem{};
			elem.flags = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | FX_ELEM_RUN_RELATIVE_TO_SPAWN;
			elem.elemType = FX_ELEM_TYPE_LINE;
			elem.spawn.oneShot.count.base = 1;
			elem.spawnRange.amplitude = tracer->beamLength * 2.0f;
			elem.lifeSpanMsec.base = static_cast<int>(tracer->fadeTime * 1000.0f);
			elem.spawnOrigin[0].base = tracer->beamLength / piece_count * static_cast<float>(piece);
			elem.visualCount = 1;
			elem.visuals.instance.material = tracer->material;
			elem.visStateIntervalCount = 1;
			elem.visSamples = samples;
			elem.alphaDissolve = 1.0f;
			return elem;
		}
	}

	target::FxEffectDef* convert_flash(const FxEffectDef* flash, const TracerDef* tracer, utils::memory::allocator& allocator)
	{
		tracer = tracer && tracer->name[0] == ',' ? iw7::find_asset<TracerDef>(ASSET_TYPE_TRACER, tracer->name + 1) : tracer;
		auto* converted = convert_effect(flash, allocator);
		if (!converted || !tracer || !tracer->type || !tracer->material || tracer->fadeTime <= 0.0f)
		{
			return converted;
		}

		std::array<std::array<FxElemVisStateSample, 2>, piece_count> samples;
		std::array<FxElemDef, piece_count + 1> elems{make_flash(flash)};
		for (auto i = 0; i < piece_count; i++)
		{
			samples[i] = make_samples(tracer, i);
			elems[i + 1] = make_piece(tracer, i, samples[i].data());
		}

		const auto name = std::format("{}_{}", flash->name[0] == ',' ? flash->name + 1 : flash->name, tracer->name);
		FxEffectDef effect{};
		effect.name = name.data();
		effect.elemDefCountOneShot = static_cast<short>(elems.size());
		effect.elemDefs = elems.data();
		converted->name = allocator.duplicate_string(effects::add(&effect));
		return converted;
	}
}
