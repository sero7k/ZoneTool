#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::weapon
{
	struct anim_slot
	{
		std::uint32_t source;
		std::uint32_t target;
	};

	std::string dump(const Weapon* asset); // name of its script
}
