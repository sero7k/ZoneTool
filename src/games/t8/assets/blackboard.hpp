#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class blackboard
	{
	public:
		static void read(zone_reader& reader, Blackboard* asset);
	};
}
