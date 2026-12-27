#pragma once

#include "map_art.hpp"

namespace zonetool::iw7::converter::h1::client_triggers
{
	struct client_trigger
	{
		std::vector<TriggerHull> hulls;
		int contents;
		int type;
		std::string fog;
		std::string lightset;
		std::string clut;
		std::string audio;
		std::string npc_audio;
		std::array<float, 3> origin;
		float delay;
		short blend_node;
	};

	void convert(const MapEnts* source, zonetool::h1::MapEnts* converted, utils::memory::allocator& allocator);
}
