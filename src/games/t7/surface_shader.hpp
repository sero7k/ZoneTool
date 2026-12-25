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
		bool multiply;
		std::array<std::uint8_t, 3> written; // components of each target
	};

	struct forward_surface
	{
		const MaterialPixelShader* shader; // the permutation with the debug overrides
		std::uint32_t technique;
		bool blend;
		bool additive;
		bool decal;
	};

	std::optional<surface> find(const Material* material);
	std::optional<forward_surface> find_forward(const Material* material);
	bool writes_no_color(const Material* material);
	std::optional<surface> find_scatter_decal(const Material* material); // writes only the light that passes through
	void clear(); // the shaders of volume decals, by techset pointer
}
