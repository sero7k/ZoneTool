#include <std_include.hpp>
#include "gfxworld.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void gfx_world::read(zone_reader& reader, GfxWorld* asset)
	{
		throw std::runtime_error(std::format("the stream order is unknown, {} surfaces, {} static models, {} decals, inline pointers at {}",
			asset->surfaceCount, asset->dpvs.smodelCount, asset->volumeDecalCount, describe_pointers(reader, asset, sizeof(*asset))));
	}
}
