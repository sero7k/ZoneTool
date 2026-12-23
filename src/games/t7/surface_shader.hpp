#pragma once

namespace zonetool::t7::surface_shader
{
	struct surface
	{
		const MaterialPixelShader* shader;
		std::uint32_t technique;
		bool decal;
	};

	std::optional<surface> find(const Material* material);
}
