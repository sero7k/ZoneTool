#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class font_icon
	{
	public:
		static void read(zone_reader& reader, FontIcon* asset);
	};

	class objective
	{
	public:
		static void read(zone_reader& reader, Objective* asset);
	};

	class objective_list
	{
	public:
		static void read(zone_reader& reader, ObjectiveList* asset);
	};

	class player_global_tunables
	{
	public:
		static void read(zone_reader& reader, PlayerGlobalTunables* asset);
	};
}
