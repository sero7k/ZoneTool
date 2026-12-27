#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::reference_map
{
	struct converted_map
	{
		std::vector<mapents::entity> entities;
		std::vector<mapents::trigger> triggers;
		std::vector<navmesh::path_node> path_nodes;
		std::vector<navmesh::climb> climbs;
		std::string end_camera;
	};

	std::string dump_end_camera(const std::string& zone_name);
	std::optional<converted_map> load(const std::vector<mapents::entity>& objectives, const clipmap::ground_query& ground, const std::string& map_name);
}
