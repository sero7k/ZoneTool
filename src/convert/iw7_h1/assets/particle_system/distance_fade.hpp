#pragma once

#include "emitter.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	struct fade_ramp
	{
		int begin;
		int end;
	};

	void set_distance_fade(const emitter_source& source, zonetool::h1::FxElemDef* elem);
}
