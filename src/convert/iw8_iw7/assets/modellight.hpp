#pragma once
#include "xmodel.hpp"
#include "gfxworld.hpp"

namespace zonetool::iw8::converter::iw7::modellight
{
	struct light_volume
	{
		const GfxLightGridVolumeAtlasDataTemp* atlas;
		std::array<unsigned int, 3> first;
		std::array<unsigned int, 3> size;
		std::array<std::array<float, 4>, 3> transform; // world to volume, 0 to 1
	};

	struct probe_lattice
	{
		std::array<unsigned int, 3> size;
		std::array<std::array<float, 4>, 3> transform; // model to volume, 0 to 1
		std::vector<std::array<float, 3>> points; // in model space

		zonetool::iw7::SHProbeSimplexData1 get_weights(const std::array<float, 3>& position) const;
		unsigned int get_axis_count() const;
	};

	std::optional<light_volume> find_volume(const GfxWorld* asset, unsigned int instance);
	void read_average(const GfxWorld* asset, const light_volume& volume, gfxworld::light_grid_probe& probe);
	void read_point(const GfxWorld* asset, const light_volume& volume, const std::array<float, 3>& position, gfxworld::light_grid_probe& probe);
	const probe_lattice* find_lattice(const XModel* model);
}
