#pragma once

#include "scenes.hpp"

namespace zonetool::t7::converter::h1::scripts::map_script
{
	struct bump_sound
	{
		std::string trigger;
		std::string sound;
	};

	struct step_sound
	{
		std::string label;
		std::string own; // heard by the player who walks
		std::string other;
	};

	struct map_features
	{
		std::string compass;
		std::string compass_range;
		scenes::scene_script scenes;
		std::string submodels;
		std::string emitters;
		std::vector<bump_sound> bumps; // by the BO3 alias of the trigger
		std::vector<step_sound> steps;
		bool out_of_bounds;
		bool rotating_objects;
		bool destructibles;
		bool events; // of the BO3 map script
		bool rattles;
		bool water;
		bool undertow;
		std::optional<std::string> waterfall; // sound
	};

	std::string make_emitters(const map_source& source); // body of the sound script
	std::string make_sound_script(const std::string& emitters);
	std::string make(const std::string& map, const map_features& features, const std::vector<std::string>& sounds);
}
