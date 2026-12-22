#pragma once

namespace zonetool::t9::converter::t7::navmesh
{
	void dump(const NavMesh* mesh, const std::string& map_name);
	void dump(const NavVolume* volume, const std::string& map_name);
}
