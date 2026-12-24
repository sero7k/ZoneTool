#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class physpreset
	{
	public:
		static void read(zone_reader& reader, PhysPreset* asset);
	};

	class destructible_def
	{
	public:
		static void read(zone_reader& reader, DestructibleDef* asset);
	};

	class sanim
	{
	public:
		static void read(zone_reader& reader, SAnim* asset);
	};
}
