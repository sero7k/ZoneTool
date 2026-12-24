#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_script_bundle_object(zone_reader& reader, ScriptBundleObject& object);

	class string_table
	{
	public:
		static void read(zone_reader& reader, StringTable* asset);
	};

	class structured_table
	{
	public:
		static void read(zone_reader& reader, StructuredTable* asset);
	};

	class key_value_pairs
	{
	public:
		static void read(zone_reader& reader, KeyValuePairs* asset);
		static void dump(KeyValuePairs* asset);
	};

	class bg_cache
	{
	public:
		static void read(zone_reader& reader, BGCache* asset);
	};

	class script_bundle
	{
	public:
		static void read(zone_reader& reader, ScriptBundle* asset);
	};

	class arena_seasons
	{
	public:
		static void read(zone_reader& reader, ArenaSeasons* asset);
	};

	class bitfield
	{
	public:
		static void read(zone_reader& reader, BitField* asset);
	};

	class bullet_penetration
	{
	public:
		static void read(zone_reader& reader, BulletPenetration* asset);
	};

	class cg_media_table
	{
	public:
		static void read(zone_reader& reader, CgMediaTable* asset);
	};

	class dlog_event
	{
	public:
		static void read(zone_reader& reader, DLogEvent* asset);
	};

	class feature_table
	{
	public:
		static void read(zone_reader& reader, FeatureTable* asset);
	};

	class footstep_table
	{
	public:
		static void read(zone_reader& reader, FootstepTable* asset);
	};

	class leaderboard_def
	{
	public:
		static void read(zone_reader& reader, LeaderboardDef* asset);
	};

	class loc_dmg_table
	{
	public:
		static void read(zone_reader& reader, LocDmgTable* asset);
	};

	class map_table
	{
	public:
		static void read(zone_reader& reader, MapTable* asset);
	};

	class map_table_list
	{
	public:
		static void read(zone_reader& reader, MapTableList* asset);
	};

	class playlists
	{
	public:
		static void read(zone_reader& reader, Playlists* asset);
	};

	class playlist_schedule
	{
	public:
		static void read(zone_reader& reader, PlaylistSchedule* asset);
	};

	class script_bundle_list
	{
	public:
		static void read(zone_reader& reader, ScriptBundleList* asset);
	};
}
