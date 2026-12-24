#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class surface_sound_def
	{
	public:
		static void read(zone_reader& reader, SurfaceSoundDef* asset);
	};

	class entity_sound_impacts
	{
	public:
		static void read(zone_reader& reader, EntitySoundImpacts* asset);
	};

	class impact_sounds_table
	{
	public:
		static void read(zone_reader& reader, ImpactSoundsTable* asset);
	};

	class surface_fx_table
	{
	public:
		static void read(zone_reader& reader, SurfaceFxTable* asset);
	};

	class entity_fx_impacts
	{
	public:
		static void read(zone_reader& reader, EntityFxImpacts* asset);
	};

	class fx_impact_table
	{
	public:
		static void read(zone_reader& reader, FxImpactTable* asset);
	};
}
