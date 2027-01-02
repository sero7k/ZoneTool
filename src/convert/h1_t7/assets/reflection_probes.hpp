#pragma once
#include "light_volume.hpp"

namespace zonetool::h1::converter::t7::reflection_probes
{
	struct region // where MWR's surfaces read one probe
	{
		std::uint32_t probe;
		geometry::box bounds;
	};

	std::vector<region> find_regions(const GfxWorld* source, const geometry::box& play_area); // the one with the most surfaces first
	std::vector<region> split_by_light(const GfxWorld* source, const std::vector<region>& regions, const light_volume::volume& light);
	bool build(const GfxWorld* source, std::vector<region> regions, const light_volume::volume& light, const std::string& map_name, zonetool::t7::GfxReflectionProbeArray& probes, utils::memory::allocator& allocator);
}
