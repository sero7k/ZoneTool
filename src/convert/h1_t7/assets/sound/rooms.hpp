#pragma once
#include "../sound.hpp"

namespace zonetool::h1::converter::t7::sound::rooms
{
	struct zone
	{
		std::string name;
		std::string bed;
		const ReverbPreset* reverb;
		float dry_level;
		float wet_level;
		bool indoor;
		bool is_default;
	};

	std::vector<zone> read_zones(const map_source& map);
	void add(const std::vector<zone>& zones, zonetool::t7::SndBank& bank, utils::memory::allocator& allocator);
}
