#pragma once
#include "../include.hpp"
#include "stock.hpp"

namespace zonetool::h1::converter::t7::techset
{
	constexpr auto fresnel_table_hash = 0xCD7DF742u;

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
		bool lets_light_through; // leaves
		bool is_glass; // drawn after the light, techniques 6 and 7
	};

	std::string_view get_prefix(mesh_kind kind);
	bool is_glass(const Material* material); // drawn after the light
	bool lies_on_ground(const Material* material); // a transparent one that darkens or covers, drawn as a decal
	bool has_constant_vertex_alpha(const Material* material); // it moves the vertices in the wind
	const converted_techset* find(const Material* material, mesh_kind kind); // empty if the shader of MWR cannot be converted
	void dump(const converted_techset& techset);
}
