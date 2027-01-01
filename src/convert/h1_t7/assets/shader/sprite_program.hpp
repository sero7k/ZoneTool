#pragma once

#include <string>

namespace zonetool::h1::converter::t7::shader
{
	struct sprite_look
	{
		bool is_additive;
		bool has_fog;
		bool squares_alpha;
		bool is_linear; // the picture holds light
		bool dissolves; // the alpha of the vertex eats into the picture
	};

	struct sprite_constants // rows 0 to 4 of cb0, free in the stock shaders
	{
		float unused;
		float glow_scale;
		float depth_scale;
		float depth_offset;
		float falloff_scale;
		float falloff_offset;
		float dissolve_opacity;
		float dissolve_fade;
		float color_range[4]; // facing color less the edge color
		float edge_color[4];
		float ambient_light[4];
	};

	std::string make_sprite_program(const std::string& stock_program, const sprite_look& look);
}
