#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::comworld
{
	const target::ComWorld* get(const map_source& source); // light index order of the H1 GfxWorld
	std::uint16_t get_light_env(const map_source& source, std::vector<std::uint16_t> lights); // at most 4 lights
	std::optional<std::uint16_t> find_light(const map_source& source, unsigned int source_light); // H1 index of a T7 primary light
	void dump(const map_source& source);
	void clear();
}
