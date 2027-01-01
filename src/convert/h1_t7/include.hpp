#pragma once

#include <h1/h1.hpp>
#include <t7/t7.hpp>

namespace zonetool::h1::converter::t7
{
	struct map_source
	{
		std::string name;
		const GfxWorld* gfx_world;
		const ComWorld* com_world;
		const clipMap_t* clip_map;
		const MapEnts* map_ents;
		const GlassWorld* glass_world;
		const FxWorld* fx_world;
		const PathData* path_data;
		const PhysWorld* phys_world;
	};

	void write_asset(zonetool::t7::XAssetType type, void* header, const std::string& name);
	void write_stream(std::uint64_t key, const std::string& data);
	bool mark_written(zonetool::t7::XAssetType type, const std::string& name);
	void add_run_time_asset(zonetool::t7::BGCacheTypes type, const std::string& name);

	const std::filesystem::path& get_t7_folder();
}
