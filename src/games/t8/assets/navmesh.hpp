#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class nav_mesh
	{
	public:
		static void read(zone_reader& reader, NavMesh* asset);
	};
}
