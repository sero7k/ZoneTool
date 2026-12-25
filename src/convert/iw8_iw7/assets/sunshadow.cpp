#include <std_include.hpp>

#include "../include.hpp"
#include "sunshadow.hpp"

namespace zonetool::iw8::converter::iw7::sunshadow
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		vec3 normalize(const vec3& value)
		{
			const auto length = std::sqrt(dot(value, value));
			return length > 0.0f ? vec3{value[0] / length, value[1] / length, value[2] / length} : value;
		}

		vec3 offset(const vec3& point, const vec3& direction, const float distance)
		{
			return {point[0] + direction[0] * distance, point[1] + direction[1] * distance, point[2] + direction[2] * distance};
		}

		vec3 rotate(const zonetool::iw7::GfxPackedPlacement& placement, const vec3& value)
		{
			vec3 result{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				result[axis] = placement.axis[0][axis] * value[0] + placement.axis[1][axis] * value[1] + placement.axis[2][axis] * value[2];
			}

			return result;
		}

		void draw_triangle(const shadow_tree& tree, texel_grid& grid, const std::array<const zonetool::iw7::GfxWorldVertex*, 3>& vertices)
		{
			std::array<std::array<float, 2>, 3> uv{};
			std::array<vec3, 3> positions{};
			std::array<vec3, 3> normals{};
			for (auto i = 0u; i < 3; i++)
			{
				uv[i] = {vertices[i]->lmapCoord[0] * grid.width - 0.5f, vertices[i]->lmapCoord[1] * grid.height - 0.5f};
				positions[i] = {vertices[i]->xyz[0], vertices[i]->xyz[1], vertices[i]->xyz[2]};
				normals[i] = xsurface::unpack_unit_vec(vertices[i]->normal.packed);
			}

			const auto area = (uv[1][0] - uv[0][0]) * (uv[2][1] - uv[0][1]) - (uv[2][0] - uv[0][0]) * (uv[1][1] - uv[0][1]);
			if (std::abs(area) < 1e-6f)
			{
				return;
			}

			const auto get_range = [&](const unsigned int axis, const std::size_t size)
			{
				const auto [low, high] = std::minmax({uv[0][axis], uv[1][axis], uv[2][axis]});
				return std::pair{static_cast<std::ptrdiff_t>(std::max(std::ceil(low), 0.0f)),
					static_cast<std::ptrdiff_t>(std::min(std::floor(high), static_cast<float>(size - 1)))};
			};

			const auto [first_x, last_x] = get_range(0, grid.width);
			const auto [first_y, last_y] = get_range(1, grid.height);
			for (auto y = first_y; y <= last_y; y++)
			{
				for (auto x = first_x; x <= last_x; x++)
				{
					const auto get_weight = [&](const std::array<float, 2>& a, const std::array<float, 2>& b)
					{
						return ((b[0] - a[0]) * (y - a[1]) - (x - a[0]) * (b[1] - a[1])) / area;
					};

					const std::array<float, 3> weights{get_weight(uv[1], uv[2]), get_weight(uv[2], uv[0]), get_weight(uv[0], uv[1])};
					if (std::ranges::min(weights) < -1e-4f)
					{
						continue;
					}

					vec3 position{};
					vec3 normal{};
					for (auto i = 0u; i < 3; i++)
					{
						position = offset(position, positions[i], weights[i]);
						normal = offset(normal, normals[i], weights[i]);
					}

					grid.texels[y * grid.width + x] = tree.is_lit(offset(position, normalize(normal), 2.0f), 3.0f) ? texel_lit : texel_shadow;
				}
			}
		}

		void fill_empty_texels(texel_grid& grid)
		{
			const auto source = grid;
			for (auto y = 0; y < static_cast<int>(grid.height); y++)
			{
				for (auto x = 0; x < static_cast<int>(grid.width); x++)
				{
					auto& texel = grid.texels[y * grid.width + x];
					if (texel != texel_empty)
					{
						continue;
					}

					auto lit = 0;
					auto shadow = 0;
					for (auto j = -1; j <= 1; j++)
					{
						for (auto i = -1; i <= 1; i++)
						{
							lit += source.get(x + i, y + j) == texel_lit;
							shadow += source.get(x + i, y + j) == texel_shadow;
						}
					}

					if (lit || shadow)
					{
						texel = lit > shadow ? texel_lit : texel_shadow;
					}
				}
			}
		}

		unsigned char get_edge_value(const texel_grid& grid, const int x, const int y)
		{
			const auto state = grid.get(x, y);
			if (state == texel_empty)
			{
				return 0xFF;
			}

			auto distance = 2.0f;
			for (auto j = -2; j <= 2; j++)
			{
				for (auto i = -2; i <= 2; i++)
				{
					const auto other = grid.get(x + i, y + j);
					if (other != texel_empty && other != state)
					{
						distance = std::min(distance, std::hypot(static_cast<float>(i), static_cast<float>(j)) - 0.5f);
					}
				}
			}

			const auto value = std::clamp(0.5f + (state == texel_lit ? distance : -distance) / 3.0f, 0.0f, 1.0f);
			return static_cast<unsigned char>(value * 255.0f + 0.5f);
		}
	}

	shadow_tree::shadow_tree(const GfxWorldDraw& draw)
		: data_(draw.compressedSunShadow, draw.compressedSunShadow ? draw.compressedSunShadowSize : 0)
	{
		const auto& params = draw.compressedSunShadowParams;
		this->sun_ = normalize({params.sunDirection[0], params.sunDirection[1], params.sunDirection[2]});
		this->axis_u_ = normalize(cross({0.0f, 0.0f, 1.0f}, this->sun_));
		this->axis_v_ = cross(this->sun_, this->axis_u_);
		this->center_u_ = params.centerX;
		this->center_v_ = params.centerY;
		this->extent_ = static_cast<float>(params.resolution) * params.sampleSize;
	}

	bool shadow_tree::is_loaded() const
	{
		return this->data_.size() > 32 && this->extent_ > 0.0f;
	}

	std::uint32_t shadow_tree::read_dword(const std::size_t offset) const
	{
		if (offset + sizeof(std::uint32_t) > this->data_.size())
		{
			throw std::runtime_error("sun shadow tree reads past its end");
		}

		std::uint32_t value{};
		std::memcpy(&value, this->data_.data() + offset, sizeof(value));
		return value;
	}

	float shadow_tree::read_float(const std::size_t offset) const
	{
		return std::bit_cast<float>(this->read_dword(offset));
	}

	float shadow_tree::find_tile_depth(const std::size_t tree, const std::uint32_t x, const std::uint32_t y) const
	{
		static const std::array<std::size_t, 4> node_sizes{0, 4, 8, 4};

		auto level = std::bit_width(this->read_dword(tree + 4)) - 2;
		const auto get_child = [&]
		{
			return ((x >> level) & 1) + 2 * ((y >> level) & 1);
		};

		auto node = tree + 32 + 12 * get_child();
		auto type = static_cast<std::uint32_t>(node_inner_value);
		auto value = 0.0f;
		level--;
		while (type != node_empty)
		{
			if (type == node_leaf)
			{
				return this->read_float(node);
			}

			if (type == node_inner_value)
			{
				value = this->read_float(node + 4);
			}

			if (level < 0)
			{
				break;
			}

			const auto children = this->read_dword(node);
			const auto child = get_child();
			node += children >> 8;
			for (auto i = 0u; i < child; i++)
			{
				node += node_sizes[(children >> (2 * i)) & 3];
			}

			type = (children >> (2 * child)) & 3;
			level--;
		}

		return value;
	}

	bool shadow_tree::is_lit(const std::array<float, 3>& point, const float bias) const
	{
		if (!this->is_loaded())
		{
			return true;
		}

		const auto resolution = static_cast<float>(this->read_dword(4));
		const auto x = std::floor(((dot(point, this->axis_u_) - this->center_u_) / this->extent_ + 0.5f) * resolution);
		const auto y = std::floor((0.5f - (dot(point, this->axis_v_) - this->center_v_) / this->extent_) * resolution);
		if (x < 0.0f || y < 0.0f || x >= resolution || y >= resolution)
		{
			return true;
		}

		const auto shift = this->read_dword(16) & 0x1F;
		const auto tiles = this->read_dword(20);
		const auto tile_x = static_cast<std::uint32_t>(x) >> shift;
		const auto tile_y = static_cast<std::uint32_t>(y) >> shift;
		if (tile_x >= (tiles & 0xFFFF) || tile_y >= tiles >> 16)
		{
			return true;
		}

		const auto cell = this->read_dword(32 + 4 * (static_cast<std::size_t>(tile_y) * (tiles & 0xFFFF) + tile_x));
		const auto has_tree = (cell & 0x80000000) != 0;
		const std::size_t header = has_tree ? cell & 0x7FFFFFFF : 0;
		const auto mask = (1u << shift) - 1;
		const auto depth = has_tree
			? this->find_tile_depth(header, static_cast<std::uint32_t>(x) & mask, static_cast<std::uint32_t>(y) & mask)
			: std::bit_cast<float>(cell);
		return depth == 0.0f || (dot(point, this->sun_) + bias + this->read_float(header + 24)) * this->read_float(header + 28) >= depth;
	}

	float shadow_tree::get_visibility(const std::vector<xsurface::surface_point>& points, const zonetool::iw7::GfxPackedPlacement& placement,
		const float fallback) const
	{
		auto lit = 0.0f;
		auto total = 0.0f;
		for (const auto& point : points)
		{
			const auto normal = rotate(placement, point.normal);
			const auto weight = dot(normal, this->sun_);
			if (weight <= 0.0f)
			{
				continue;
			}

			const auto local = rotate(placement, point.position);
			const vec3 origin{placement.origin[0], placement.origin[1], placement.origin[2]};
			total += weight;
			if (this->is_lit(offset(offset(origin, local, placement.scale), normal, 2.0f), 3.0f))
			{
				lit += weight;
			}
		}

		return total > 0.0f ? lit / total : fallback;
	}

	shadow_mask bake_lightmap(const shadow_tree& tree, const GfxWorld* asset, const gfxworld::world_geometry& geometry, const unsigned int lightmap,
		const std::size_t width, const std::size_t height)
	{
		texel_grid grid{width, height, std::vector<texel_state>(width * height)};
		for (auto i = 0u; i < asset->surfaces.count; i++)
		{
			const auto& surface = asset->surfaces.surfaces[i];
			if (surface.lightmapIndex != lightmap)
			{
				continue;
			}

			const auto* vertices = &geometry.vertices[geometry.blocks[surface.surfDataIndex].first_vertex];
			const auto* indices = &geometry.indices[geometry.zone_index_base[surface.transientZone] + surface.tris.baseIndex];
			for (auto j = 0u; j < surface.tris.triCount * 3u; j += 3)
			{
				draw_triangle(tree, grid, {&vertices[indices[j]], &vertices[indices[j + 1]], &vertices[indices[j + 2]]});
			}
		}

		const auto lit = std::ranges::count(grid.texels, texel_lit);
		const auto shadow = std::ranges::count(grid.texels, texel_shadow);
		ZONETOOL_INFO("Baked the sun shadow of lightmap %u: %zu lit texels, %zu texels in the shade", lightmap, static_cast<std::size_t>(lit),
			static_cast<std::size_t>(shadow));

		for (auto i = 0; i < 4; i++)
		{
			fill_empty_texels(grid);
		}

		shadow_mask mask{width, height, std::vector<unsigned char>(width * height)};
		for (auto y = 0u; y < height; y++)
		{
			for (auto x = 0u; x < width; x++)
			{
				mask.pixels[y * width + x] = get_edge_value(grid, static_cast<int>(x), static_cast<int>(y));
			}
		}

		return mask;
	}
}
