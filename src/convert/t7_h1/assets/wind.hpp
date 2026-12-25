#pragma once

#include "../include.hpp"
#include "shader_join/vertex_wind.hpp"

namespace zonetool::t7::converter::h1::wind
{
	const GfxWeatherGrimeVolume* find_main_volume(const map_source& source); // the one that is on and holds most of the ground
	void read_weather(const map_source& source);
	std::optional<shader_join::vertex_wind> find(const Material* asset, bool model); // that the vertex shader of BO3 gives to the surface
	void finish();
	void clear();
}
