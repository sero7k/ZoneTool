#pragma once
#include "../iw5.hpp"

namespace zonetool::iw5
{
	class font
	{
	public:
		static void read(zone_reader32& reader, Font_s* asset);
	};
}
