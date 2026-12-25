#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::navmesh
{
	void dump(NavMeshData* asset);
	void dump_missing(const std::string& map);
}
