#pragma once
#include "sea.hpp"

namespace zonetool::t9::converter::t7::sun
{
	struct probe_volume // the light grid of every probe, in the form of BO3
	{
		std::array<std::uint32_t, 3> dims;
		DXGI_FORMAT format;
		std::string data; // the three textures
	};

	void set_probe_volume(probe_volume volume);
	void set_exposure_bias(float bias); // stops, a source game with the BO3 light settings
	void build(const Districts* asset, const GfxWorld* source, const TerrainRegionList* terrain, const std::string& map_name, unsigned int light_count, const EntityList* entities, zonetool::t7::GfxWorld& world,
		utils::memory::allocator& allocator);
	void log_exposure(const GfxWorld* source);
	void log_sky(const GfxImage* source);
	std::optional<sea::sea_light> get_sea_light(const Districts* asset);
	std::array<float, 3> get_white_balance(const Districts* asset);
}
