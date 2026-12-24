#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class cinematic_camera
	{
	public:
		static void read(zone_reader& reader, CinematicCamera* asset);
	};

	class cinematic_sequence
	{
	public:
		static void read(zone_reader& reader, CinematicSequence* asset);
	};

	class highlight_reel_info_defines
	{
	public:
		static void read(zone_reader& reader, HighlightReelInfoDefines* asset);
	};

	class highlight_reel_value_table
	{
	public:
		static void read(zone_reader& reader, HighlightReelValueTable* asset);
	};

	class spectate_camera
	{
	public:
		static void read(zone_reader& reader, SpectateCamera* asset);
	};
}
