#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class ballistic_desc
	{
	public:
		static void read(zone_reader& reader, BallisticDesc* asset);
	};

	class beam
	{
	public:
		static void read(zone_reader& reader, Beam* asset);
	};

	class flame_table
	{
	public:
		static void read(zone_reader& reader, FlameTable* asset);
	};

	class laser
	{
	public:
		static void read(zone_reader& reader, Laser* asset);
	};

	class shell_shock
	{
	public:
		static void read(zone_reader& reader, ShellShock* asset);
	};

	class status_effect
	{
	public:
		static void read(zone_reader& reader, StatusEffect* asset);
	};

	class tag_fx
	{
	public:
		static void read(zone_reader& reader, TagFx* asset);
	};

	class tracer
	{
	public:
		static void read(zone_reader& reader, Tracer* asset);
	};

	class vehicle_fx_def
	{
	public:
		static void read(zone_reader& reader, VehicleFxDef* asset);
	};
}
