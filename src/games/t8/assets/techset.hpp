#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class techset
	{
	public:
		static void read(zone_reader& reader, MaterialTechniqueSet* asset);
	};
}
