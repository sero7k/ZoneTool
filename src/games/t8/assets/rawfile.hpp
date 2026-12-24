#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class rawfile
	{
	public:
		static void read(zone_reader& reader, RawFile* asset);
		static void dump(RawFile* asset);
	};

	class script_parse_tree
	{
	public:
		static void read(zone_reader& reader, ScriptParseTree* asset);
		static void dump(ScriptParseTree* asset);
	};

	class raw_string
	{
	public:
		static void read(zone_reader& reader, RawString* asset);
	};

	class localize
	{
	public:
		static void read(zone_reader& reader, LocalizeEntry* asset);
	};
}
