#pragma once

namespace zonetool::t9::converter::t7::glasses
{
	struct pane
	{
		const GlassEntry* source;
		const ClipMapMesh* mesh;
		std::uint32_t brush_model;
	};

	std::vector<pane> find_panes(const Glasses* asset, const ClipMap* clip_map, const std::string& map_name);
	void dump(const Glasses* asset, const std::vector<pane>& panes, const std::string& map_name);
	std::vector<XHash> find_sounds(const Glasses* asset);
	std::string get_def_name(const GlassEntry& entry);
}
