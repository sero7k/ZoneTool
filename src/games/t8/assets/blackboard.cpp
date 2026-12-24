#include <std_include.hpp>
#include "blackboard.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void blackboard::read(zone_reader& reader, Blackboard* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_array(unknown10[i].value, 3, unknown10[i].type == 2 ? 1 : 4);
			reader.read_array(unknown10[i].unknown30, 7, unknown10[i].unknown30Count);
		}
	}
}
