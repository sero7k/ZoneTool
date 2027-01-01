#pragma once
#include "baked_light.hpp"

namespace zonetool::h1::converter::t7::light_volume
{
	using axis_light = std::array<geometry::vec3, 6>; // +x -x +y -y +z -z

	struct volume // MWR's light grid as a box of cells
	{
		std::array<std::uint32_t, 3> dims;
		geometry::box bounds; // of the cell centers
		std::vector<axis_light> cells; // in the light units of BO3
	};

	std::optional<volume> read(const GfxWorld* world, std::span<const geometry::triangle> triangles);
	std::optional<volume> read_grid(const GfxLightGrid& grid, std::span<const geometry::triangle> triangles); // without the lightmaps
	axis_light sample(const volume& source, const geometry::vec3& position); // of the nearest cell
	void place(const volume& source, zonetool::t7::GfxReflectionProbe& probe); // the cells in the box of the probe
	void build(const volume& source, const std::string& map_name, zonetool::t7::GfxSunVolume& target_volume, utils::memory::allocator& allocator);
}
