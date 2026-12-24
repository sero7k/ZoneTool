#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class trigger_list
	{
	public:
		static void read(zone_reader& reader, TriggerList* asset);
		static void dump(TriggerList* asset);
	};

	class entity_list
	{
	public:
		static void read(zone_reader& reader, EntityList* asset);
		static void dump(EntityList* asset);
	};
}
