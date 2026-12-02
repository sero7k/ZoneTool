#pragma once
#include "../jup.hpp"
#include "sndasset.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void walk_compressed_buffer(Walk& walk, CompressedBuffer& buffer)
	{
		if (!(buffer.blockInfo & 0x40))
		{
			walk.array(buffer.blocks, (buffer.blockInfo >> 7) * 0x10, 3);
		}

		const auto resident = (buffer.flags & 0x80000000) != 0;
		if (resident && (buffer.blockInfo & 1))
		{
			walk.push_stream(XFILE_BLOCK_TEMP);
			walk.array(buffer.data, buffer.size, 31);
			walk.keep_temp(buffer.data, buffer.size);
			walk.pop_stream();
		}
		else
		{
			walk.array(buffer.data, resident ? buffer.size : 0, 127);
		}
	}

	inline void read_compressed_buffer(zone_reader& reader, CompressedBuffer& buffer)
	{
		read_walk walk{reader};
		walk_compressed_buffer(walk, buffer);
	}

	class st_terrain : public walked_asset<st_terrain, StTerrain, ASSET_TYPE_ST_TERRAIN>
	{
	public:
		static constexpr auto folder = "stterrain";
		static constexpr auto extension = ".stterrainb";

		template <typename Walk>
		static void walk(Walk walk, StTerrain& asset);
	};

	extern template class walked_asset<st_terrain, StTerrain, ASSET_TYPE_ST_TERRAIN>;
}
