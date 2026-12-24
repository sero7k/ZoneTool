#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class rumble
	{
	public:
		static void read(zone_reader& reader, RumbleInfo* asset);
	};
}
