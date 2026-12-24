#pragma once

#include "../map_data/light_probes.hpp"
#include "../map_data/lights.hpp"

#include <formats/light_grid.hpp>

namespace zonetool::iw7::converter::h1::gfxworld
{
	using map_data::probe_values;

	class probe_palette
	{
	public:
		unsigned int add(const probe_values& probe, std::span<const unsigned int> neighbors = {});
		unsigned int size() const;
		void write(const probe_values& fallback, zonetool::h1::GfxLightGrid& grid, utils::memory::allocator& allocator) const;

	private:
		std::vector<probe_values> probes_;
	};

	class voxel_grid // 32, 32, 64 units
	{
	public:
		explicit voxel_grid(const GfxLightGridProbeData& data);

		const std::array<int, 3>& count() const;
		bool has_near_probe(const std::array<int, 3>& voxel) const;
		std::array<int, 3> get_coordinates(const std::array<int, 3>& voxel) const;
		map_data::vector3 get_position(const std::array<int, 3>& voxel) const;

	private:
		std::array<int, 3> first_block_;
		std::array<int, 3> block_count_;
		std::array<int, 3> count_;
		std::vector<bool> near_probes_;

		std::optional<std::size_t> find_block(const std::array<int, 3>& block) const;
	};

	class solid_cells // 32, 32, 16 units
	{
	public:
		explicit solid_cells(const voxel_grid& grid);

		void add(const std::array<map_data::vector3, 3>& triangle);
		bool has_solid(const std::array<int, 3>& voxel, int first_layer, int last_layer) const;

	private:
		map_data::vector3 origin_;
		std::array<int, 3> count_;
		std::vector<bool> cells_;

		std::array<int, 3> get_cell(const map_data::vector3& position) const;
		std::size_t get_index(int x, int y, int z) const;
	};

	struct local_light
	{
		map_data::map_light source;
		float brightness;
		float far_plane;
		float tangent;
		map_data::vector3 forward;
		map_data::vector3 right;
		map_data::vector3 up;
		std::vector<float> casters; // 128 x 128, empty without a shadow map
	};

	struct voxel_lighting
	{
		probe_values probe;
		std::vector<std::uint16_t> lights;
	};

	void convert_light_grid(GfxWorld* asset, zonetool::h1::GfxWorld* world, utils::memory::allocator& allocator);
}
