#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_physical_data(zone_reader& reader, MaterialPhysicalData& data);

	class material
	{
	public:
		static void read(zone_reader& reader, Material* asset);
	};
}
