#pragma once

namespace zonetool::t9::converter::iw8::lights
{
	std::vector<zonetool::iw8::ComPrimaryLight> convert_primary_lights(const Districts* asset);
	bool is_indoor(const Districts* asset);
	void log_lossy_fields(const Districts* asset);
	void build_frustum_lights(const std::vector<zonetool::iw8::ComPrimaryLight>& lights, zonetool::iw8::GfxFrustumLights& frustum_lights,
		utils::memory::allocator& allocator);
	void build_light_aabb(const std::vector<zonetool::iw8::ComPrimaryLight>& lights, zonetool::iw8::GfxLightAABB& light_aabb,
		utils::memory::allocator& allocator);
}
