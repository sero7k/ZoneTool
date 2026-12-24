#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class lighting
	{
	public:
		static void read(zone_reader& reader, Lighting* asset);
	};
}
