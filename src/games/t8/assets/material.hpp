#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_physical_data(zone_reader& reader, MaterialPhysicalData& data);
	void read_texture_table(zone_reader& reader, MaterialTextureDef*& field, std::uint8_t count);

	class material
	{
	public:
		static void read(zone_reader& reader, Material* asset);
	};
}
