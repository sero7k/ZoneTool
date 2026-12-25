#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

#include <formats/light_grid.hpp>

namespace zonetool::t7::converter::h1::world_light
{
	class light_palette
	{
	public:
		unsigned int add(const light_grid::palette_sh& light, std::span<const unsigned int> neighbors = {});
		unsigned int size() const;
		void write(const light_grid::palette_sh& fallback, target::GfxLightGrid& grid, utils::memory::allocator& allocator) const;

	private:
		static constexpr auto sky_color = 1; // the game reads the sky from this entry (0x140630290)
		std::vector<light_grid::palette_sh> entries_ = std::vector<light_grid::palette_sh>(sky_color);
	};

	struct model_vertex
	{
		vector3 position;
		vector3 normal;
	};

	struct voxel_light
	{
		light_grid::palette_sh color;
		std::vector<std::uint16_t> lights;
		bool has_baked_lights;
	};

	namespace voxel_lighting
	{
		void build(gfxworld::world_build& build, const light_scene& scene);
	}
}
