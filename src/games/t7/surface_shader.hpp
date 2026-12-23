#pragma once

namespace zonetool::t7::surface_shader
{
	struct surface
	{
		const MaterialPixelShader* shader;
		const MaterialPixelShader* constants_shader;
		std::uint32_t technique;
		std::uint32_t targets;
		bool decal;
	};

	std::optional<surface> find(const Material* material);
}
