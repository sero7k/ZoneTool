#include <std_include.hpp>
#include "effects.hpp"

namespace zonetool::t7::converter::h1::effects
{
	std::string use(const FxEffectDef* asset)
	{
		return asset && asset->name ? asset->name : "";
	}

	void dump(const map_source& source)
	{
	}
}
