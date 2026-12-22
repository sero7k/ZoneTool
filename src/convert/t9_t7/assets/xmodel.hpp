#pragma once
#include "source_export.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	using triangle_callback = std::function<void(const float* a, const float* b, const float* c, const Material* material)>;

	bool for_each_triangle(const XModel* asset, const triangle_callback& callback);
	std::vector<source_export::source_surface> read_source_surfaces(const XModel* asset);
	bool dump(const XModel* asset);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name);
}
