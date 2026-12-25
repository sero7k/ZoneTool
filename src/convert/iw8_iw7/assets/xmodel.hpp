#pragma once
#include "xsurface.hpp"

namespace zonetool::iw8::converter::iw7::xmodel
{
	struct merged_bone
	{
		const XModel* model;
		unsigned int index;
		int parent;
		DObjAnimMat pose;
	};

	struct merged_skeleton
	{
		std::vector<merged_bone> bones;
		std::unordered_map<unsigned int, int> bone_by_name;
		std::unordered_map<const XModel*, std::vector<int>> bone_map;
		std::unordered_map<const XModel*, DObjAnimMat> transforms;
	};

	bool is_supported(const XModel* asset);
	std::vector<xsurface::surface_point> sample_points(const XModel* asset, std::size_t max_count);
	unsigned char get_material_skin_index(const XModel* asset, unsigned char index);
	bool dump(XModel* asset);
	bool dump_with_parts(XModel* asset, const std::vector<XModel*>& parts);
}
