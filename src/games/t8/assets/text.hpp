#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class ttf
	{
	public:
		static void read(zone_reader& reader, TTFDef* asset);
	};

	class script_parse_tree_forced
	{
	public:
		static void read(zone_reader& reader, ScriptParseTreeForced* asset);
	};

	class anim_tree
	{
	public:
		static void read(zone_reader& reader, AnimTree* asset);
	};
}
