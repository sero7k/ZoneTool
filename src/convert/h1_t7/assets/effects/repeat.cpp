#include <std_include.hpp>
#include "element.hpp"
#include "repeat.hpp"

namespace zonetool::h1::converter::t7::effects
{
	std::string dump_repeated(const std::string& name, const int interval)
	{
		const auto child = effects::dump(name);
		if (child.empty() || interval <= 0)
		{
			return child;
		}

		const auto repeated = std::format("{}_every_{}", child, interval);
		if (!mark_written(zonetool::t7::ASSET_TYPE_FX, repeated))
		{
			return repeated;
		}

		constexpr auto endless = std::numeric_limits<int>::max();
		FxEffectDef handle{};
		handle.name = name.data();
		FxElemDef runner{};
		runner.elemType = FX_ELEM_TYPE_RUNNER;
		runner.flags = static_cast<FxElemDefFlags>(FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | FX_ELEM_RUN_RELATIVE_TO_EFFECT);
		runner.spawn.looping = {interval, endless};
		runner.lifeSpanMsec.base = interval;
		runner.visualCount = 1;
		runner.visuals.instance.effectDef.handle = &handle;

		FxEffectDef source{};
		source.name = repeated.data();
		utils::memory::allocator allocator;
		auto elem = convert_element({&source, &runner, 0, true}, allocator);
		if (!elem)
		{
			return child;
		}

		zonetool::t7::FxEffectDef effect{};
		effect.name = repeated.data();
		effect.flags = static_cast<int>(zonetool::t7::FX_EFFECT_HAS_RUNNER);
		effect.msecLoopingLife = endless;
		effect.elemDefCountLooping = 1;
		effect.elemDefs = &*elem;
		effect.libDefIndex = 0xFFFF;
		write_asset(zonetool::t7::ASSET_TYPE_FX, &effect, repeated);
		return repeated;
	}
}
