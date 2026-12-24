#pragma once

#include "vector3.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	using probe_values = std::array<float, 28>; // 27 SH values, sun visibility

	probe_values unpack_probe(const GfxSHProbeData& probe);
	GfxSHProbeData pack_probe(const probe_values& values);

	class light_probes
	{
	public:
		explicit light_probes(const GfxWorld* world);

		std::optional<probe_values> interpolate(const vector3& position) const; // empty outside of the tetrahedra
		probe_values get_fallback() const;
		probe_values evaluate(const vector3& position) const;

	private:
		const GfxLightGridProbeData& data_;
		std::span<const GfxVoxelTree> trees_;

		std::uint32_t find_start(const GfxVoxelTree& tree, const GfxGpuLightGridZone& zone, const vector3& position) const;
		std::optional<std::uint32_t> find_tetrahedron(std::uint32_t start, const vector3& position, std::array<float, 4>& weights) const;
		std::array<float, 4> get_corner_weights(std::uint32_t tetrahedron, const vector3& position) const;
		std::array<float, 4> get_visibility(std::uint32_t tetrahedron, const std::array<float, 4>& weights) const;
	};
}
