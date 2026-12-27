#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class stream_key
	{
	public:
		static void read(zone_reader& reader, StreamKey* asset);
	};
}
