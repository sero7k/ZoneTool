#include <std_include.hpp>
#include "rumble.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void rumble::read(zone_reader& reader, RumbleInfo* asset)
	{
		reader.read_array(asset->unknown18, 7);
		reader.read_array(asset->unknown20, 7);
	}
}
