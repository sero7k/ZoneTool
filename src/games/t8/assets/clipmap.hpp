#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_clip_map_model(zone_reader& reader, ClipMapModel& model);

	class clip_map
	{
	public:
		static void read(zone_reader& reader, ClipMap* asset);
	};
}
