#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class material
	{
	public:
		static void read(zone_reader& reader, Material* asset);
	};
}
