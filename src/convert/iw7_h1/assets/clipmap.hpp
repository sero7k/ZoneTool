#pragma once

namespace zonetool::iw7::converter::h1::clipmap
{
	void dump(clipMap_t* asset);
	void dump_map_ents(MapEnts* asset);
	float get_radiometric_scale(const clipMap_t* asset, std::uint32_t stage);
	std::vector<std::string> scriptable_animations();
	void finish();
}
