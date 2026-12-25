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

	enum class weapon_layer
	{
		shot,
		foley,
	};

	struct weapon_mix
	{
		weapon_layer layer;
		float scale; // H1 volume of BO3's full level
	};

	struct sound_list
	{
		std::string name;
		std::string alias; // of BO3
		bool loop;
		std::optional<weapon_mix> mix;
	};

	bool has_variant(const std::string& alias); // for a player outdoors, above water
	float find_loudest(const std::string& alias); // of its layers
	bool dump(const sound_list& sound, const std::function<bool(const std::string&)>& use_secondary);
	void finish();
}
