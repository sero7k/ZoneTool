#include <std_include.hpp>
#include "text.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void ttf::read(zone_reader& reader, TTFDef* asset)
	{
		check_layout(reader, *asset, {&asset->file, &asset->runtimeData, &asset->fallback});
		reader.read_asset(ASSET_TYPE_TTF, asset->fallback);
		reader.read_array(asset->file, 15, asset->fileSize + 1);

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->runtimeData, 1, asset->runtimeSize);
		reader.pop_stream();
	}

	void script_parse_tree_forced::read(zone_reader& reader, ScriptParseTreeForced* asset)
	{
		check_layout(reader, *asset, {&asset->includes, &asset->scripts});
		reader.read_array(asset->includes, 7, asset->includeCount);
		reader.read_array(asset->scripts, 7, asset->scriptCount);
	}

	void anim_tree::read(zone_reader& reader, AnimTree* asset)
	{
		reader.read_array(asset->unknown28, 15, asset->unknown28Count + 1);
	}
}
