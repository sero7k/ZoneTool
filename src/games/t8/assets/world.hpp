#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class com_world
	{
	public:
		static void read(zone_reader& reader, ComWorld* asset);
	};

	class cpu_occlusion_data
	{
	public:
		static void read(zone_reader& reader, CpuOcclusionData* asset);
	};

	class glasses
	{
	public:
		static void read(zone_reader& reader, Glasses* asset);
	};

	class static_level_fx_list
	{
	public:
		static void read(zone_reader& reader, StaticLevelFxList* asset);
	};

	class streamer_world
	{
	public:
		static void read(zone_reader& reader, StreamerWorld* asset);
	};

	class streamer_hint
	{
	public:
		static void read(zone_reader& reader, StreamerHint* asset);
	};

	class nav_volume
	{
	public:
		static void read(zone_reader& reader, NavVolume* asset);
	};
}
