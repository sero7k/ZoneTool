#pragma once

#include "rig/xanim_retarget.hpp"

namespace zonetool::iw7::converter::h1::xanim
{
	struct notetrack_fx
	{
		std::string fx;
		std::string tag;
		float time;
		float duration;
	};

	bool dump_used(const std::string& name);
	bool dump_viewmodel(const std::string& name);
	bool dump_layered(const std::string& name, const xanim_retarget::layered_anim& source);
	const std::vector<notetrack_fx>& get_notetrack_fx(const std::string& name);
}
