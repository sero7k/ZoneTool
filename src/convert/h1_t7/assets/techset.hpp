#pragma once
#include "../include.hpp"
#include "stock.hpp"

namespace zonetool::h1::converter::t7::techset
{
	enum class mesh_kind
	{
		model,
		skinned,
		world,
	};

	struct converted_techset
	{
		std::string name;
		stock::shell shell;
		std::set<std::uint32_t> textures; // name hashes that the draw methods read
		std::uint32_t constant_rows;
		MaterialTechniqueType technique; // of MWR, source of the constants
		bool layers; // the vertex shader reads the layer picture
	};

	std::string_view get_prefix(mesh_kind kind);
	const converted_techset* find(const Material* material, mesh_kind kind); // empty if the shader of MWR cannot be converted
	void dump(const converted_techset& techset);
}
