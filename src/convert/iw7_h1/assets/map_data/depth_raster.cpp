#include <std_include.hpp>

#include "../../include.hpp"
#include "depth_raster.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		raster_plane operator+(const raster_plane& a, const raster_plane& b)
		{
			return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
		}

		raster_plane operator*(const raster_plane& a, const double scale)
		{
			return {a[0] * scale, a[1] * scale, a[2] * scale};
		}

		raster_plane cross(const raster_plane& a, const raster_plane& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		raster_plane get_position(const raster_vertex& vertex)
		{
			return {vertex.x, vertex.y, vertex.w};
		}

		double evaluate(const raster_plane& plane, const double u, const double v)
		{
			return plane[0] * u + plane[1] * v + plane[2];
		}

		bool is_outside(const std::array<raster_vertex, 3>& triangle, const double near_plane, const double far_plane)
		{
			return std::ranges::all_of(triangle, [](const auto& vertex) { return vertex.x < 0.0; })
				|| std::ranges::all_of(triangle, [](const auto& vertex) { return vertex.y < 0.0; })
				|| std::ranges::all_of(triangle, [](const auto& vertex) { return vertex.x > vertex.w; })
				|| std::ranges::all_of(triangle, [](const auto& vertex) { return vertex.y > vertex.w; })
				|| std::ranges::all_of(triangle, [&](const auto& vertex) { return vertex.w < near_plane; })
				|| std::ranges::all_of(triangle, [&](const auto& vertex) { return vertex.w > far_plane; });
		}

		std::uint32_t clip_near(const std::array<raster_vertex, 3>& triangle, const double near_plane, std::array<raster_vertex, 4>& polygon)
		{
			auto count = 0u;
			for (auto i = 0u; i < triangle.size(); i++)
			{
				const auto& vertex = triangle[i];
				const auto& next = triangle[(i + 1) % triangle.size()];
				if (vertex.w >= near_plane)
				{
					polygon[count++] = vertex;
				}

				if ((vertex.w >= near_plane) != (next.w >= near_plane))
				{
					const auto t = (near_plane - vertex.w) / (next.w - vertex.w);
					polygon[count++] = {std::lerp(vertex.x, next.x, t), std::lerp(vertex.y, next.y, t), near_plane};
				}
			}

			return count;
		}

		mask_planes get_mask_planes(const std::array<raster_vertex, 3>& triangle, const double facing)
		{
			const auto& [a, b, c] = triangle;
			const auto edge_a = cross(get_position(b), get_position(c)) * (1.0 / facing);
			const auto edge_b = cross(get_position(c), get_position(a)) * (1.0 / facing);
			const auto edge_c = cross(get_position(a), get_position(b)) * (1.0 / facing);
			return
			{
				edge_a + edge_b + edge_c,
				edge_a * a.s + edge_b * b.s + edge_c * c.s,
				edge_a * a.t + edge_b * b.t + edge_c * c.t,
				edge_a * a.alpha + edge_b * b.alpha + edge_c * c.alpha,
			};
		}
	}

	depth_raster::depth_raster(const std::uint32_t size, const double near_plane, const double far_plane)
		: size_(size), near_plane_(near_plane), far_plane_(far_plane), depth_(size * size), spans_(size)
	{
	}

	void depth_raster::trace_edge(raster_vertex from, raster_vertex to)
	{
		if (std::tie(to.y, to.x) < std::tie(from.y, from.x))
		{
			std::swap(from, to);
		}

		const auto first = std::max(std::ceil(from.y - 0.5), 0.0);
		const auto last = std::min(std::floor(to.y - 0.5), this->size_ - 1.0);
		if (first > last || from.y == to.y)
		{
			return;
		}

		const auto slope = (to.x - from.x) / (to.y - from.y);
		for (auto row = static_cast<std::uint32_t>(first); row <= static_cast<std::uint32_t>(last); row++)
		{
			const auto x = from.x + (row + 0.5 - from.y) * slope;
			auto& [left, right] = this->spans_[row];
			left = std::min(left, x);
			right = std::max(right, x);
		}
	}

	std::pair<std::uint32_t, std::uint32_t> depth_raster::trace_polygon(const std::span<raster_vertex> polygon)
	{
		auto top = std::numeric_limits<double>::max();
		auto bottom = 0.0;
		for (auto& corner : polygon)
		{
			corner.x *= this->size_ / corner.w;
			corner.y *= this->size_ / corner.w;
			top = std::min(top, corner.y);
			bottom = std::max(bottom, corner.y);
		}

		const auto first = std::max(std::ceil(top - 0.5), 0.0);
		const auto last = std::min(std::floor(bottom - 0.5), this->size_ - 1.0);
		if (first > last)
		{
			return {};
		}

		const std::pair rows{static_cast<std::uint32_t>(first), static_cast<std::uint32_t>(last) + 1};
		std::fill(this->spans_.begin() + rows.first, this->spans_.begin() + rows.second, std::array{std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest()});
		for (auto i = 0u; i < polygon.size(); i++)
		{
			this->trace_edge(polygon[i], polygon[(i + 1) % polygon.size()]);
		}

		return rows;
	}

	double depth_raster::get_lod(const mask_planes& planes, const alpha_mask& mask, const double u, const double v) const
	{
		const auto inverse_w = evaluate(planes.inverse_w, u, v);
		const auto scale = 1.0 / (inverse_w * inverse_w * this->size_);
		std::array<double, 2> lengths{};
		for (auto axis = 0u; axis < lengths.size(); axis++)
		{
			const auto s = (planes.s[axis] * inverse_w - evaluate(planes.s, u, v) * planes.inverse_w[axis]) * scale * mask.width();
			const auto t = (planes.t[axis] * inverse_w - evaluate(planes.t, u, v) * planes.inverse_w[axis]) * scale * mask.height();
			lengths[axis] = std::hypot(s, t);
		}

		const auto [minor, major] = std::minmax(lengths[0], lengths[1]);
		return std::log2(std::max({minor, major / 16.0, 1.0}));
	}

	void depth_raster::draw(const std::array<raster_vertex, 3>& triangle, const std::uint32_t cull, const alpha_mask* mask)
	{
		if (is_outside(triangle, this->near_plane_, this->far_plane_))
		{
			return;
		}

		const auto& [a, b, c] = triangle;
		const auto normal = cross({b.x - a.x, b.y - a.y, b.w - a.w}, {c.x - a.x, c.y - a.y, c.w - a.w});
		const auto facing = normal[0] * a.x + normal[1] * a.y + normal[2] * a.w;
		if (facing == 0.0 || (cull == GFXS0_CULL_BACK && facing < 0.0) || (cull == GFXS0_CULL_FRONT && facing > 0.0))
		{
			return;
		}

		std::array<raster_vertex, 4> polygon;
		const auto corners = clip_near(triangle, this->near_plane_, polygon);
		const auto [first_row, last_row] = this->trace_polygon(std::span(polygon.data(), corners));
		const auto planes = mask ? get_mask_planes(triangle, facing) : mask_planes{};

		const auto texel_size = 1.0 / this->size_;
		const auto depth_offset = this->near_plane_ / (this->far_plane_ - this->near_plane_);
		const auto depth = normal * (depth_offset * this->far_plane_ / facing);
		const auto step = depth[0] * texel_size;
		const auto bias = 2.0 * std::max(std::abs(step), std::abs(depth[1] * texel_size));
		for (auto row = first_row; row < last_row; row++)
		{
			const auto begin = std::max(std::ceil(this->spans_[row][0] - 0.5), 0.0);
			const auto end = std::min(std::floor(this->spans_[row][1] - 0.5), this->size_ - 1.0);
			if (begin > end)
			{
				continue;
			}

			const auto u = (begin + 0.5) * texel_size;
			const auto v = (row + 0.5) * texel_size;
			const auto count = static_cast<std::int32_t>(end - begin) + 1;
			const auto lod = mask ? this->get_lod(planes, *mask, (begin + end + 1.0) * 0.5 * texel_size, v) : 0.0;
			const auto start = static_cast<float>(evaluate(depth, u, v) - depth_offset - bias);
			auto* texels = this->depth_.data() + row * this->size_ + static_cast<std::uint32_t>(begin);
			for (auto i = 0; i < count; i++)
			{
				const auto value = start + static_cast<float>(step) * static_cast<float>(i);
				if (value <= texels[i])
				{
					continue;
				}

				if (mask)
				{
					const auto x = u + i * texel_size;
					const auto w = 1.0 / evaluate(planes.inverse_w, x, v);
					if (!mask->is_opaque(evaluate(planes.s, x, v) * w, evaluate(planes.t, x, v) * w, evaluate(planes.alpha, x, v) * w, lod))
					{
						continue;
					}
				}

				texels[i] = value;
			}
		}
	}

	std::vector<float> depth_raster::resolve() const // cs c8d2c8aa
	{
		const auto near_plane = static_cast<float>(this->near_plane_);
		const auto far_plane = static_cast<float>(this->far_plane_);
		const auto get_linear = [&](const std::uint32_t x, const std::uint32_t y)
		{
			const auto depth = this->depth_[y * this->size_ + x];
			return std::clamp(depth * far_plane / (depth * (far_plane - near_plane) + near_plane), 0.0f, 1.0f);
		};

		const auto size = this->size_ / 2;
		std::vector<float> texels(size * size);
		for (auto y = 0u; y < size; y++)
		{
			for (auto x = 0u; x < size; x++)
			{
				texels[y * size + x] = 0.25f * (get_linear(x * 2, y * 2) + get_linear(x * 2 + 1, y * 2) + get_linear(x * 2, y * 2 + 1) + get_linear(x * 2 + 1, y * 2 + 1));
			}
		}

		return texels;
	}
}
