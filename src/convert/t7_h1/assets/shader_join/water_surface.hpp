#pragma once

namespace zonetool::t7::converter::h1::shader_join
{
	struct water_layout
	{
		std::uint32_t color_map;
		std::uint32_t control_map;
		std::uint32_t scene_buffer;
		std::uint32_t game_time_row;
		std::uint32_t eye_row;
		std::uint32_t shore_uv_row;
		std::uint32_t foam_scroll_row; // and the next one
		std::uint32_t foam_scale_row; // and the next one
		std::uint32_t fresnel_row;
		std::uint32_t reflection_row;
		bool world_uv; // the vertex shader makes the coordinates from the position
	};

	std::string make_water_surface(const std::string& program, const water_layout& layout); // targets of a forward surface
}
