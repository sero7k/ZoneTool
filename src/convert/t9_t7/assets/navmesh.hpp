#pragma once

namespace zonetool::t9::converter::t7::navmesh
{
	struct jump
	{
		std::array<std::array<float, 3>, 4> corners; // metres, side A then side B
		std::array<std::uint32_t, 2> faces;
		bool both_ways;

		std::array<float, 3> get_origin(std::size_t side) const;
		float get_yaw() const;
	};

	std::vector<jump> dump(const NavMesh* mesh, const std::string& map_name);
	void dump_path_nodes(const std::vector<jump>& jumps, const std::string& map_name);
	std::string make_entity_text(const std::vector<jump>& jumps);
	void dump(const NavVolume* volume, const std::string& map_name);
}
