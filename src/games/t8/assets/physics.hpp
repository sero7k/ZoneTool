#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_phys_constraint(zone_reader& reader, PhysConstraintDef& constraint);

	class physpreset
	{
	public:
		static void read(zone_reader& reader, PhysPreset* asset);
	};

	class ragdoll
	{
	public:
		static void read(zone_reader& reader, Ragdoll* asset);
	};

	class physconstraints
	{
	public:
		static void read(zone_reader& reader, PhysConstraints* asset);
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
