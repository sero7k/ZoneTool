#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::sound
{
	struct played_sound
	{
		std::string name;
		bool loop;
		float range;
	};

	std::string use_shot(const std::string& alias, const std::string& gun_shot, float volume); // of the loudest layer of the gun without attachments
	std::string use_foley(const std::string& alias);
	std::string use(const std::string& alias); // "" when BO3 has no such sound or no audio
	std::optional<played_sound> use(const std::string& alias, bool loop);
	std::vector<std::string> used();

	std::optional<std::string> use_room(const map_source& source, const std::string& room); // H1 sound zone
	bool has_map_zone(const map_source& source);

	void dump(const map_source& source);
	void clear();
}
