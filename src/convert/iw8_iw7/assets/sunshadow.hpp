#pragma once
#include "xsurface.hpp"
#include "gfxworld.hpp"

namespace zonetool::iw8::converter::iw7::sunshadow
{
	class shadow_tree
	{
	public:
		explicit shadow_tree(const GfxWorldDraw& draw);

		bool is_loaded() const;
		bool is_lit(const std::array<float, 3>& point, float bias) const;
		float get_visibility(const std::vector<xsurface::surface_point>& points, const zonetool::iw7::GfxPackedPlacement& placement, float fallback) const;

	private:
		std::uint32_t read_dword(std::size_t offset) const;
		float read_float(std::size_t offset) const;
		float find_tile_depth(std::size_t tree, std::uint32_t x, std::uint32_t y) const;

		std::span<const unsigned char> data_;
		std::array<float, 3> sun_{};
		std::array<float, 3> axis_u_{};
		std::array<float, 3> axis_v_{};
		float center_u_{};
		float center_v_{};
		float extent_{};
	};

	struct shadow_mask
	{
		std::size_t width;
		std::size_t height;
		std::vector<unsigned char> pixels;
	};

	shadow_mask bake_lightmap(const shadow_tree& tree, const GfxWorld* asset, const gfxworld::world_geometry& geometry, unsigned int lightmap,
		std::size_t width, std::size_t height);

	enum texel_state : unsigned char
	{
		texel_empty,
		texel_shadow,
		texel_lit,
	};

	struct texel_grid
	{
		std::size_t width;
		std::size_t height;
		std::vector<texel_state> texels;

		texel_state get(const std::ptrdiff_t x, const std::ptrdiff_t y) const
		{
			const auto is_inside = x >= 0 && y >= 0 && x < static_cast<std::ptrdiff_t>(this->width) && y < static_cast<std::ptrdiff_t>(this->height);
			return is_inside ? this->texels[y * this->width + x] : texel_empty;
		}
	};

	enum node_type
	{
		node_empty,
		node_inner,
		node_inner_value,
		node_leaf,
	};
}
