#pragma once

#include "mapents.hpp"

namespace zonetool::t9::converter::t7::exposure
{
	using triangle = std::array<float, 9>;

	struct light_cube
	{
		std::array<float, 3> origin;
		std::vector<float> light; // as the T9 meter weights it, D3D face order
		std::vector<const LightingProbeBlend*> blends;
	};

	struct view_block // light that a view along +x +y +z -x -y -z meters at each vertex, as BO3 samples it (sub_141CE5ED0)
	{
		std::array<float, 3> center;
		std::array<float, 3> half;
		std::array<std::uint16_t, 3> dims;
		std::vector<float> values;
	};

	struct sun_air
	{
		std::array<float, 3> to_sun;
		float extinction; // power of 2 per unit
		float distance;
		float phase; // Schlick
	};

	struct view_light_data
	{
		std::vector<view_block> blocks;
		float lit_air; // share of the haze that the sun reaches
	};

	inline constexpr auto cube_size = 32u;

	float measure_horizon(const light_cube& cube);
	std::uint64_t get_cell_count(const std::array<float, 3>& mins, const std::array<float, 3>& maxs);
	view_light_data measure_views(std::vector<triangle>&& triangles, const std::vector<light_cube>& cubes, const std::array<float, 3>& mins, const std::array<float, 3>& maxs,
		const std::optional<mapents::minimap_frame>& camera_area, const sun_air& air);
}
