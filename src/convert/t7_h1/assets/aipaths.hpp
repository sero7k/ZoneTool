#pragma once

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/aipaths/path_builder.hpp>
#include <t7_iw7/include.hpp>

namespace zonetool::t7::converter::h1::aipaths
{
	using vec3 = std::array<float, 3>;

	struct path_node
	{
		vec3 origin;
		std::vector<std::size_t> links;
		std::size_t group;
	};

	const std::vector<std::array<float, 3>>& node_origins(); // of the last dump, one node entity each
	void dump(const NavMeshData* asset, const std::string& map_name, const zonetool::h1::clipMap_t& clip_map,
		const std::vector<zonetool::iw7::converter::h1::aipaths::sight_triangle>& blockers);
	void clear();
}
