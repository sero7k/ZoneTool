#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class image
	{
	public:
		static void read(zone_reader& reader, GfxImage* asset);
	};
}
