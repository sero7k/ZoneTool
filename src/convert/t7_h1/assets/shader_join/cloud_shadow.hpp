#pragma once

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	struct sun_cloud
	{
		std::array<std::array<float, 4>, 2> rows; // world position to coordinates
		float intensity;
		float mean_level;
		bool has_image; // the clouds stand still
	};

	struct cloud_registers
	{
		std::uint32_t work;
		std::uint32_t view; // input, from the eye
		alys::shader::detail::operand_t eye;
		std::uint32_t texture;
	};

	bool shade_live_sun(std::vector<alys::shader::detail::instruction_t>& light, std::uint32_t work); // the primary lightmap holds the clouds in its second channel
	std::optional<std::size_t> find_model_sun(const std::vector<alys::shader::detail::instruction_t>& light); // where the shadow map replaces the baked sun of a model
	void shade_model_sun(std::vector<alys::shader::detail::instruction_t>& light, std::size_t blend, const sun_cloud& cloud, const cloud_registers& registers);
}
