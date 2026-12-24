#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class zbarrier
	{
	public:
		static void read(zone_reader& reader, ZBarrier* asset);
	};
}
