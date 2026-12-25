#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::glass
{
	struct glass_build
	{
		std::vector<target::FxGlassDef> defs;
		std::vector<target::FxGlassInitPieceState> pieces;
		std::vector<target::FxGlassGeometryData> geometry;
		std::map<std::pair<const GlassDef*, float>, unsigned char> def_indices;
	};

	struct piece_bounds
	{
		unsigned short piece_index;
		std::vector<std::array<float, 3>> points;
	};

	std::string get_material_name(const Material* material);
	std::vector<piece_bounds> pieces(const map_source& source);
	void dump(const map_source& source); // fx_map and glass_map
}
