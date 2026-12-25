#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::sound::rooms
{
	struct sound_zone
	{
		std::string name;
		const SndBank* bank;
		const SndAmbientRoom* room;
	};

	std::optional<std::string> use(const map_source& source, const std::string& name);
	const SndAmbientRoom* find_default(const map_source& source);
	void dump(const map_source& source); // soundtables/<map>.csv
	void clear();
}
