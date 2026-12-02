#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void walk_lightset_probe_data(Walk walk, GfxDynamicLightsetProbeData& data)
	{
		walk.array(data.chunkG, data.numGChunk, 3);
		walk.array(data.chunkGBF, data.numGChunkBF, 1);
		walk.array(data.origProbes, data.numOrigProbes, 31);
		walk.array(data.bfProbes, data.numBFProbes, 31);
		walk.array(data.skipRecords, data.numSkipRecords, 1);
		walk.array(data.palletteRecords, data.numSkipRecords, 3);
		walk.array(data.tempRemap, data.numOrigProbes, 3);
	}

	template <typename Walk, typename T>
	void walk_kept_array(Walk& walk, const XFileBlock block, T*& field, const std::size_t count, const std::uint32_t alignment)
	{
		walk.push_stream(block);
		walk.array(field, count, alignment);
		walk.keep_temp(field, count);
		walk.pop_stream();
	}

	template <typename Walk, typename T>
	void walk_temp_array(Walk& walk, T*& field, const std::size_t count, const std::uint32_t alignment)
	{
		walk_kept_array(walk, XFILE_BLOCK_UNKNOWN_3, field, count, alignment);
	}

	template <typename Walk>
	void walk_light_grid_probe_data(Walk& walk, GfxLightGridProbeData& data)
	{
		walk.array(data.unknown8, data.unknown8Count * 0x18, 3);
		walk.array(data.unknown18, data.unknown18Count, 1);
		walk_temp_array(walk, data.unknown28, data.unknown28Count * 0x20, 31);
		walk_temp_array(walk, data.unknown38, data.unknown38Count * 0x20, 31);
		walk_temp_array(walk, data.unknown48, data.unknown48Count, 1);
		walk_temp_array(walk, data.unknown58, data.unknown48Count, 3);
		walk_temp_array(walk, data.unknown68, data.unknown28Count, 3);
	}

	class gfx_world_transient_zone : public asset_interface
	{
	private:
		std::string name_;
		GfxWorldTransientZone* asset_ = nullptr;

	public:
		GfxWorldTransientZone* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read(zone_reader& reader, GfxWorldTransientZone* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(GfxWorldTransientZone* asset);
	};
}
