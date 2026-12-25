#pragma once

namespace zonetool::t7::converter::h1::shader_join
{
	enum class wind_motion
	{
		foliage, // vertex shader bdb8c4c1: bends with the weather of the map
		flag, // vertex shader d29fb172: waves over the texture
	};

	struct vertex_wind
	{
		wind_motion motion = wind_motion::foliage;
		bool world = false; // a copy of a model, see pack_model_space
		std::array<float, 2> color_scale{1.0f, 1.0f};
		float speed = 0.0f;
		std::array<float, 2> direction{};
		std::array<float, 2> flag{}; // time scale, time offset
		std::array<std::array<float, 2>, 3> waves{};
	};

	struct wind_vertex
	{
		std::array<std::uint8_t, 3> color;
		float binormal_sign;
	};

	wind_vertex pack_model_space(const float (&position)[3], const float (&origin)[3], const std::uint8_t (&color)[4], float binormal_sign);
	bool has_wind_inputs(const std::string& program, const vertex_wind& wind);
	std::string add_vertex_wind(const std::string& program, const std::string& inputs, const vertex_wind& wind, std::uint32_t time_row); // inputs: the shader that belongs to the vertex declaration
	std::string get_key(const vertex_wind& wind);
}
