#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class vehicle
	{
	public:
		static void read(zone_reader& reader, Vehicle* asset);
	};

	class vehicle_sound_def
	{
	public:
		static void read(zone_reader& reader, VehicleSoundDef* asset);
	};
}
