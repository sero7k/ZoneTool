#pragma once

#include "depth_raster.hpp"
#include "lights.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	struct shadow_record // sub_140E5FC90
	{
		float unknown00;
		float inverse_radius;
		float unknown08;
		float unknown0C;
		float exponent_scale;
		float multiply;
		float add;
		float inverse_near;
		std::array<std::array<float, 4>, 4> rows;
	}; static_assert(sizeof(shadow_record) == 96);

	struct caster_vertex
	{
		vector3 position;
		float s;
		float t;
		float alpha;
	};

	struct spot_projection // sub_140E41480
	{
		vector3 origin;
		double near_plane;
		double far_plane;
		std::array<std::array<double, 4>, 4> rows;

		raster_vertex project(const caster_vertex& vertex) const;
	};

	struct shadow_material
	{
		std::uint32_t cull;
		std::optional<alpha_mask> mask;
	};

	using shadow_materials = std::unordered_map<const Material*, std::optional<shadow_material>>;

	struct caster_counts
	{
		std::atomic<std::uint32_t> surfaces;
		std::atomic<std::uint32_t> models;
		std::atomic<std::uint32_t> missing_models;
	};

	void write_spot_shadows(const GfxWorld* world, const ComWorld* com_world, std::vector<map_light>& lights);
}
