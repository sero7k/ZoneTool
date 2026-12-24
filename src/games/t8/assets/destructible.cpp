#include <std_include.hpp>
#include "destructible.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_z_barrier_unknown_c0(zone_reader& reader, ZBarrierUnknownC0& value)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown0);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown8);
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown10);
			reader.read_asset(ASSET_TYPE_FX, value.unknown58);
			reader.read_asset(ASSET_TYPE_FX, value.unknown60);
		}
	}

	void zbarrier::read(zone_reader& reader, ZBarrier* asset)
	{
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknownB8);
		for (auto& entry : asset->unknownC0)
		{
			read_z_barrier_unknown_c0(reader, entry);
		}
	}
}
