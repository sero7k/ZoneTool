#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class sound_bank
	{
	public:
		static void read(zone_reader& reader, SndBank* asset);
		static void dump(SndBank* asset);
	};

	class snd_driver_globals
	{
	public:
		static void read(zone_reader& reader, SndDriverGlobals* asset);
	};
}
