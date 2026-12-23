#pragma once

#include "../map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace navmesh
		{
			struct walk_mesh
			{
				std::vector<std::array<float, 3>> vertices;
				std::vector<std::vector<std::uint32_t>> areas;
				std::vector<std::vector<std::int32_t>> adjacent;
			};

			walk_mesh get_walk_mesh(const NavMeshData* asset);
			std::vector<map_entities::entity> convert(const NavMeshData* asset, const std::string& bsp_name, const std::string& t7_entities);
		}
	}
}
