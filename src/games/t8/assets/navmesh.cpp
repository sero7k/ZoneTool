#include <std_include.hpp>
#include "navmesh.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void nav_mesh::read(zone_reader& reader, NavMesh* asset)
	{
		reader.read_array(asset->unknown18, 31, asset->unknown18Count);
		reader.read_array(asset->unknown28, 31, asset->unknown28Count);
		reader.read_array(asset->unknown38, 31, asset->unknown38Count);
		reader.read_array(asset->unknown48, 31, asset->unknown48Count);
		reader.read_array(asset->unknown58, 31, asset->unknown58Count);
		reader.read_array(asset->unknown68, 3, asset->unknown68Count);
	}
}
