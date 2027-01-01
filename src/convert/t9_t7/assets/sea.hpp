#pragma once
#include "material.hpp"

namespace zonetool::t9::converter::t7::sea
{
	struct sea_light // radiance over the white of the BO3 water shader
	{
		std::array<float, 3> sky;
		std::array<float, 3> water; // radiance that comes out of the water
		std::array<float, 3> color; // the same over the light on a level surface
		std::array<float, 3> extinction; // powers of 2 per unit
		float sun_azimuth; // radians
		float sun_height;
	};

	struct sea_plane
	{
		float width = 0.0f;
		std::vector<float> foam; // empty without foam
		std::array<float, 4> ship{}; // mins and maxs of the foam, the view starts there
	};

	void set_world(const Districts* districts);
	void clear_plane(const Material* material); // each lod starts new, the finest comes last
	void find_ship(const Material* material, std::span<const float> positions, std::span<const XSurfaceVertex> vertices);
	void place(const Material* material, std::span<float> positions, std::span<XSurfaceVertex> vertices, std::span<const std::uint16_t> indices, float width);
	float get_width(std::span<const float> positions);
	float get_tile_size();
	void limit_bounds(const float* origin, float* mins, float* maxs);
	std::string dump_material(const Material* source);
	std::string dump_coast(const Material* source, const material::wave_layers& layers); // water with a normal map for its waves
}
