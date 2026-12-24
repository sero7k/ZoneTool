#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::sound::alias
{
	struct group_target
	{
		std::string_view group; // BO3 volume group
		target::SoundDspBus bus;
		std::string_view volume_mod;
	};

	struct sound_list
	{
		std::string name;
		std::string alias; // of BO3
		bool loop;
	};

	bool dump(const sound_list& sound, const std::function<bool(const std::string&)>& use_secondary);
	void finish();
}
