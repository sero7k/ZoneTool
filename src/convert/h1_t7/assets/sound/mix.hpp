#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::sound::mix
{
	constexpr auto distance_scale = 0.5f; // BO3 keeps half units

	bool is_2d(const snd_alias_t& source);
	void convert(const snd_alias_t& source, bool looping, zonetool::t7::SndAlias& target);
}
