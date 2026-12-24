#pragma once

#include "../include.hpp"

namespace zonetool::iw7::converter::h1::game_modes
{
	using entity = std::vector<std::pair<std::string, std::string>>;

	std::string_view find_spawn_class(std::string_view name);
	void convert_entities(std::vector<entity>& entities, const MapTriggers& triggers);
}
