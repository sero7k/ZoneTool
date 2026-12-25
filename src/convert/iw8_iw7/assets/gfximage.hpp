#pragma once
#include "sunshadow.hpp"

namespace zonetool::iw8::converter::iw7::gfximage
{
	bool dump(GfxImage* asset);
	std::optional<std::string> dump_grading_clut(const GfxGradingClut* clut, const std::array<std::array<float, 3>, 3>& white_balance);
	void dump_reflection_probe_array(const GfxImage* octahedron, const GfxSH3Vec* luminance, std::size_t luminance_count, const char* name);
	std::optional<std::array<std::string, 3>> dump_lightmap(const GfxLightmapRaw& lightmap, const std::string& name, float scale,
		const std::function<sunshadow::shadow_mask(std::size_t width, std::size_t height)>& bake_sun_shadow);
}
