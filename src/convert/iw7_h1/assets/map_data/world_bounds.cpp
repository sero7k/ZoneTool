#include <std_include.hpp>

#include "../../include.hpp"
#include "world_bounds.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	box to_box(const Bounds& bounds)
	{
		const auto center = to_vector(bounds.midPoint);
		const auto half_size = to_vector(bounds.halfSize);
		return {center - half_size, center + half_size};
	}

	std::unordered_set<std::uint32_t> get_sky_surfaces(const GfxWorld* world)
	{
		std::unordered_set<std::uint32_t> surfaces;
		for (auto i = 0; i < world->skyCount; i++)
		{
			const auto& sky = world->skies[i];
			for (auto surface = 0; surface < sky.skySurfCount; surface++)
			{
				surfaces.insert(static_cast<std::uint32_t>(sky.skyStartSurfs[surface]));
			}
		}

		return surfaces;
	}

	box get_geometry_bounds(const GfxWorld* world)
	{
		box bounds;
		const auto sky_surfaces = get_sky_surfaces(world);
		for (auto i = 0u; i < world->surfaceCount; i++)
		{
			if (!sky_surfaces.contains(i))
			{
				bounds.add(to_box(world->dpvs.surfacesBounds[i].bounds));
			}
		}

		for (auto i = 0u; i < world->dpvs.smodelCount; i++)
		{
			bounds.add(to_box(world->dpvs.smodelInsts[i].bounds));
		}

		return bounds.is_empty() ? to_box(world->bounds) : bounds;
	}

	box get_light_probe_bounds(const GfxWorld* world, const float outliers)
	{
		const auto& data = world->lightGrid.probeData;
		if (!data.probePositions || !data.probeCount)
		{
			return get_geometry_bounds(world);
		}

		std::array<vector3, 2> corners;
		std::vector<float> values(data.probeCount);
		for (auto axis = 0u; axis < 3; axis++)
		{
			std::ranges::transform(std::span(data.probePositions, data.probeCount), values.begin(), [&](const auto& position) { return position.origin[axis]; });
			for (auto side = 0u; side < 2; side++)
			{
				const auto rank = static_cast<std::ptrdiff_t>((side ? 1.0f - outliers : outliers) * static_cast<float>(values.size() - 1));
				std::ranges::nth_element(values, values.begin() + rank);
				get_axis(corners[side], axis) = values[rank];
			}
		}

		return {corners[0], corners[1]};
	}
}
