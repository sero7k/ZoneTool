#pragma once

#include "vector3.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	struct light_record // sub_140E5FC90
	{
		vector3 color;
		float uv_intensity;
		vector3 direction;
		std::uint32_t flags;
		vector3 half_axis;
		float bulb_radius;
		vector3 position;
		float inverse_radius;
		float cone_scale;
		float cone_offset;
		float cone_bulb_offset;
		float falloff_scale;
		float ies_offset;
		float ies_scale;
	}; static_assert(sizeof(light_record) == 88);

	struct map_light
	{
		std::uint32_t primary_light;
		bool is_spot;
		float radius;
		float cos_outer;
		box bounds;
		light_record record;
	};

	struct light_grid
	{
		vector3 origin;
		float cell_size;
		std::array<std::uint32_t, 3> cells;
		std::uint32_t mask_words;
	};

	std::vector<map_light> collect_lights(const GfxWorld* world, const ComWorld* com_world);
	void set_shadow_index(map_light& light, std::uint32_t shadow);
	void add_sun_constants(const GfxWorld* world, const ComWorld* com_world);
	void write_lights(const GfxWorld* world, const std::vector<map_light>& lights);
}
