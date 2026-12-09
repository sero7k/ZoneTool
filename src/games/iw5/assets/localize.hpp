#pragma once
#include "../iw5.hpp"

namespace zonetool::iw5
{
	class localize
	{
	public:
		static void read(zone_reader32& reader, LocalizeEntry* asset);
	};
}
