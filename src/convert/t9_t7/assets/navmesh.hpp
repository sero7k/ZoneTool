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

	struct climb
	{
		std::array<float, 3> begin;
		std::array<float, 3> end;
	};

	struct path_node
	{
		std::string targetname;
		std::string target;
		std::array<float, 3> origin;
		float yaw;
	};

	struct native_navigation // Havok tagfiles of the BO3 objects (T8)
	{
		std::string settings;
		std::string graph;
		std::string mesh;
		std::array<std::string, 4> volume; // settings and volume of the small and the large agents
	};

	void set_native(native_navigation navigation);
	std::vector<std::array<float, 3>> read_ground(const NavMesh* mesh); // one point in each cell of 64 units where a player can stand
	std::vector<jump> dump(const NavMesh* mesh, const std::vector<climb>& climbs, const std::string& map_name);
	void dump_path_nodes(const std::vector<jump>& jumps, const std::vector<path_node>& path, const std::string& map_name);
	std::string make_entity_text(const std::vector<jump>& jumps);
	void dump(const NavVolume* volume, const std::string& map_name);
}
