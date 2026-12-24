#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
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
}
