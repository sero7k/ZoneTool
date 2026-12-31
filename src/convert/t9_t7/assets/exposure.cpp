#include <std_include.hpp>

#include "../include.hpp"
#include "exposure.hpp"

#include <io/output_cache.hpp>

#include <execution>
#include <immintrin.h>
#include <numeric>

namespace zonetool::t9::converter::t7::exposure
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		const auto spacing = 45.0f; // stock distance of two vertices
		const auto view_width = 15;
		const auto view_height = 10;
		const auto view_extent = 0.8391f; // field of view 80
		constexpr auto cell = 16.0f;

		std::array<unsigned int, 3> get_cell_dims(const vec3& mins, const vec3& maxs)
		{
			std::array<unsigned int, 3> dims{};
			for (auto axis = 0; axis < 3; axis++)
			{
				dims[axis] = static_cast<unsigned int>(std::ceil((maxs[axis] - mins[axis]) / cell)) + 1;
			}

			return dims;
		}

		struct box
		{
			vec3 mins{FLT_MAX, FLT_MAX, FLT_MAX};
			vec3 maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
		};

		struct tree_node
		{
			box bounds;
			std::uint32_t first; // first triangle, or the second child
			std::uint32_t count;
		};

		box get_bounds(const triangle& corners)
		{
			box bounds;
			for (auto i = 0; i < 9; i++)
			{
				bounds.mins[i % 3] = std::min(bounds.mins[i % 3], corners[i]);
				bounds.maxs[i % 3] = std::max(bounds.maxs[i % 3], corners[i]);
			}

			return bounds;
		}

		struct surface_hit
		{
			float distance = FLT_MAX;
			bool behind = false; // back side
		};

		class triangle_tree
		{
		public:
			explicit triangle_tree(std::vector<triangle>&& source) : triangles(std::move(source))
			{
				if (!this->triangles.empty())
				{
					this->nodes.reserve(this->triangles.size());
					this->add_node(0, static_cast<std::uint32_t>(this->triangles.size()), 0);
				}
			}

			surface_hit trace(const vec3& origin, const vec3& direction) const
			{
				surface_hit nearest;
				if (this->nodes.empty())
				{
					return nearest;
				}

				const vec3 inverse{1.0f / direction[0], 1.0f / direction[1], 1.0f / direction[2]};
				if (get_entry(this->nodes[0].bounds, origin, inverse, FLT_MAX) == FLT_MAX)
				{
					return nearest;
				}

				std::array<std::pair<std::uint32_t, float>, 128> stack{};
				auto depth = 1u;
				while (depth)
				{
					const auto [index, entry] = stack[--depth];
					if (entry > nearest.distance)
					{
						continue;
					}

					const auto& node = this->nodes[index];
					if (!node.count)
					{
						auto near_child = std::pair{index + 1, get_entry(this->nodes[index + 1].bounds, origin, inverse, nearest.distance)};
						auto far_child = std::pair{node.first, get_entry(this->nodes[node.first].bounds, origin, inverse, nearest.distance)};
						if (far_child.second < near_child.second)
						{
							std::swap(near_child, far_child);
						}

						for (const auto& child : {far_child, near_child})
						{
							if (child.second != FLT_MAX)
							{
								stack[depth++] = child;
							}
						}

						continue;
					}

					for (auto i = node.first; i < node.first + node.count; i++)
					{
						if (const auto hit = hit_triangle(this->triangles[i], origin, direction); hit.distance < nearest.distance)
						{
							nearest = hit;
						}
					}
				}

				return nearest;
			}

		private:
			std::vector<triangle> triangles;
			std::vector<tree_node> nodes;
			static constexpr auto max_depth = 100u;

			void add_node(const std::uint32_t first, const std::uint32_t count, const std::uint32_t depth)
			{
				const auto index = this->nodes.size();
				this->nodes.push_back({{}, first, count});
				box bounds;
				box middles;
				for (auto i = first; i < first + count; i++)
				{
					const auto& corners = this->triangles[i];
					const auto part = get_bounds(corners);
					expand(bounds, part);
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto middle = corners[axis] + corners[axis + 3] + corners[axis + 6];
						middles.mins[axis] = std::min(middles.mins[axis], middle);
						middles.maxs[axis] = std::max(middles.maxs[axis], middle);
					}
				}

				this->nodes[index].bounds = bounds;
				if (count <= 4)
				{
					return;
				}

				auto axis = 0;
				for (auto i = 1; i < 3; i++)
				{
					if (middles.maxs[i] - middles.mins[i] > middles.maxs[axis] - middles.mins[axis])
					{
						axis = i;
					}
				}

				const auto half = this->split(first, count, axis, middles, max_depth - depth);
				this->nodes[index].count = 0;
				this->add_node(first, half, depth + 1);
				this->nodes[index].first = static_cast<std::uint32_t>(this->nodes.size());
				this->add_node(first + half, count - half, depth + 1);
			}

			std::uint32_t split(const std::uint32_t first, const std::uint32_t count, const int axis, const box& middles, const std::uint32_t levels) // the cheapest of 16 cuts by area
			{
				constexpr auto bin_count = 16;
				const auto begin = this->triangles.begin() + first;
				const auto get_middle = [axis](const triangle& corners) { return corners[axis] + corners[axis + 3] + corners[axis + 6]; };
				const auto width = middles.maxs[axis] - middles.mins[axis];
				if (width > 0.0f && std::bit_width(count) + 2u < levels)
				{
					const auto get_bin = [&](const triangle& corners)
					{
						return std::clamp(static_cast<int>((get_middle(corners) - middles.mins[axis]) / width * bin_count), 0, bin_count - 1);
					};
					std::array<box, bin_count> bins{};
					std::array<std::uint32_t, bin_count> counts{};
					for (auto i = begin; i != begin + count; ++i)
					{
						const auto bin = get_bin(*i);
						expand(bins[bin], get_bounds(*i));
						counts[bin]++;
					}

					std::array<float, bin_count> costs{};
					box left;
					box right;
					auto left_count = 0u;
					auto right_count = 0u;
					for (auto i = 0; i + 1 < bin_count; i++)
					{
						expand(left, bins[i]);
						left_count += counts[i];
						costs[i] += left_count ? get_area(left) * static_cast<float>(left_count) : FLT_MAX;
						const auto other = bin_count - 1 - i;
						expand(right, bins[other]);
						right_count += counts[other];
						costs[other - 1] += right_count ? get_area(right) * static_cast<float>(right_count) : FLT_MAX;
					}

					const auto best = static_cast<int>(std::ranges::min_element(costs.begin(), costs.end() - 1) - costs.begin());
					const auto middle = std::partition(begin, begin + count, [&](const triangle& corners) { return get_bin(corners) <= best; });
					const auto part = static_cast<std::uint32_t>(middle - begin);
					if (part && part < count)
					{
						return part;
					}
				}

				std::nth_element(begin, begin + count / 2, begin + count, [&](const triangle& a, const triangle& b) { return get_middle(a) < get_middle(b); });
				return count / 2;
			}

			static void expand(box& bounds, const box& part)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					bounds.mins[axis] = std::min(bounds.mins[axis], part.mins[axis]);
					bounds.maxs[axis] = std::max(bounds.maxs[axis], part.maxs[axis]);
				}
			}

			static float get_area(const box& bounds)
			{
				const auto x = bounds.maxs[0] - bounds.mins[0], y = bounds.maxs[1] - bounds.mins[1], z = bounds.maxs[2] - bounds.mins[2];
				return x * y + y * z + z * x;
			}

			static float get_entry(const box& bounds, const vec3& origin, const vec3& inverse, const float nearest)
			{
				const auto start = _mm_setr_ps(origin[0], origin[1], origin[2], 0.0f);
				const auto scale = _mm_setr_ps(inverse[0], inverse[1], inverse[2], 0.0f);
				const auto a = _mm_mul_ps(_mm_sub_ps(_mm_setr_ps(bounds.mins[0], bounds.mins[1], bounds.mins[2], 0.0f), start), scale);
				const auto b = _mm_mul_ps(_mm_sub_ps(_mm_setr_ps(bounds.maxs[0], bounds.maxs[1], bounds.maxs[2], 0.0f), start), scale);
				const auto enters = _mm_min_ps(a, b); // the fourth lane is 0
				const auto leaves = _mm_blend_ps(_mm_max_ps(a, b), _mm_set1_ps(nearest), 8);
				const auto enter_pair = _mm_max_ps(enters, _mm_movehl_ps(enters, enters));
				const auto leave_pair = _mm_min_ps(leaves, _mm_movehl_ps(leaves, leaves));
				const auto enter = _mm_cvtss_f32(_mm_max_ss(enter_pair, _mm_shuffle_ps(enter_pair, enter_pair, 1)));
				const auto leave = _mm_cvtss_f32(_mm_min_ss(leave_pair, _mm_shuffle_ps(leave_pair, leave_pair, 1)));
				return enter <= leave ? enter : FLT_MAX;
			}

			static surface_hit hit_triangle(const triangle& corners, const vec3& origin, const vec3& direction)
			{
				const vec3 a{corners[3] - corners[0], corners[4] - corners[1], corners[5] - corners[2]};
				const vec3 b{corners[6] - corners[0], corners[7] - corners[1], corners[8] - corners[2]};
				const auto p = cross(direction, b);
				const auto determinant = dot(a, p);
				if (std::abs(determinant) < 1e-8f)
				{
					return {};
				}

				const vec3 offset{origin[0] - corners[0], origin[1] - corners[1], origin[2] - corners[2]};
				const auto u = dot(offset, p) / determinant;
				const auto q = cross(offset, a);
				const auto v = dot(direction, q) / determinant;
				const auto distance = dot(b, q) / determinant;
				return u >= 0.0f && v >= 0.0f && u + v <= 1.0f && distance > 0.0f ? surface_hit{distance, determinant > 0.0f} : surface_hit{};
			}

			static float dot(const vec3& a, const vec3& b)
			{
				return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
			}

			static vec3 cross(const vec3& a, const vec3& b)
			{
				return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			}
		};

		float get_blend_weight(const LightingProbeBlend& blend, const vec3& point)
		{
			const vec3 offset{point[0] - blend.origin[0], point[1] - blend.origin[1], point[2] - blend.origin[2]};
			auto weight = 1.0f;
			vec3 local{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto* row = blend.rotation[axis];
				local[axis] = row[0] * offset[0] + row[1] * offset[1] + row[2] * offset[2];
				weight *= std::clamp((blend.sizeMax[axis] + blend.blendMaxs[axis] - local[axis]) / std::max(blend.blendMaxs[axis], 0.01f), 0.0f, 1.0f);
				weight *= std::clamp((local[axis] + blend.sizeMin[axis] + blend.blendMins[axis]) / std::max(blend.blendMins[axis], 0.01f), 0.0f, 1.0f);
			}

			return weight;
		}

		class cube_finder // which T9 probe lights a point
		{
		public:
			cube_finder(const std::vector<light_cube>& cubes, const vec3& mins, const vec3& maxs) : mins(mins), dims(get_cell_dims(mins, maxs))
			{
				this->indices.resize(static_cast<std::size_t>(this->dims[0]) * this->dims[1] * this->dims[2]);
				std::vector<unsigned int> layers(this->dims[2]);
				std::iota(layers.begin(), layers.end(), 0u);
				std::for_each(std::execution::par, layers.begin(), layers.end(), [&](const unsigned int z)
				{
					for (auto y = 0u; y < this->dims[1]; y++)
					{
						for (auto x = 0u; x < this->dims[0]; x++)
						{
							const vec3 point{mins[0] + x * cell, mins[1] + y * cell, mins[2] + z * cell};
							this->indices[this->get_index(x, y, z)] = find_strongest(cubes, point);
						}
					}
				});
			}

			std::uint16_t find(const vec3& point) const
			{
				unsigned int position[3]{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto value = std::round((point[axis] - this->mins[axis]) / cell);
					if (value < 0.0f || value >= static_cast<float>(this->dims[axis]))
					{
						return 0;
					}

					position[axis] = static_cast<unsigned int>(value);
				}

				return this->indices[this->get_index(position[0], position[1], position[2])];
			}

		private:
			vec3 mins;
			std::array<unsigned int, 3> dims;
			std::vector<std::uint16_t> indices;

			std::size_t get_index(const unsigned int x, const unsigned int y, const unsigned int z) const
			{
				return (static_cast<std::size_t>(z) * this->dims[1] + y) * this->dims[0] + x;
			}

			static std::uint16_t find_strongest(const std::vector<light_cube>& cubes, const vec3& point)
			{
				auto strongest = 0.0f;
				std::uint16_t result = 0;
				for (auto i = 1u; i < cubes.size(); i++)
				{
					auto weight = 0.0f;
					for (const auto* blend : cubes[i].blends)
					{
						const auto part = get_blend_weight(*blend, point);
						weight = blend->negative ? weight * (1.0f - part) : std::max(weight, part);
					}

					if (weight > strongest)
					{
						strongest = weight;
						result = static_cast<std::uint16_t>(i);
					}
				}

				return result;
			}
		};

		float sample_cube(const light_cube& cube, const vec3& direction)
		{
			auto axis = 0;
			for (auto i = 1; i < 3; i++)
			{
				if (std::abs(direction[i]) > std::abs(direction[axis]))
				{
					axis = i;
				}
			}

			const auto depth = std::abs(direction[axis]);
			const auto x = direction[0] / depth, y = direction[1] / depth, z = direction[2] / depth;
			const auto positive = direction[axis] > 0.0f;
			const auto u = axis == 0 ? (positive ? -z : z) : axis == 1 ? x : (positive ? x : -x);
			const auto v = axis == 1 ? (positive ? z : -z) : -y;
			const auto face = axis * 2 + (positive ? 0 : 1);
			const auto column = std::clamp(static_cast<int>((u + 1.0f) * 0.5f * cube_size), 0, static_cast<int>(cube_size) - 1);
			const auto row = std::clamp(static_cast<int>((v + 1.0f) * 0.5f * cube_size), 0, static_cast<int>(cube_size) - 1);
			return cube.light[(static_cast<std::size_t>(face) * cube_size + row) * cube_size + column];
		}

		vec3 get_view_direction(const int view, const int pixel) // 16:9
		{
			const auto axis = view % 3;
			const auto side = axis == 0 ? 1 : 0;
			const auto up = axis == 2 ? 1 : 2;
			vec3 direction{};
			direction[axis] = view < 3 ? 1.0f : -1.0f;
			direction[side] = ((pixel % view_width + 0.5f) * 2.0f / view_width - 1.0f) * view_extent;
			direction[up] = ((pixel / view_width + 0.5f) * 2.0f / view_height - 1.0f) * view_extent * 9.0f / 16.0f;
			const auto length = std::sqrt(1.0f + direction[side] * direction[side] + direction[up] * direction[up]);
			for (auto& value : direction)
			{
				value = value / length + 1e-6f;
			}

			return direction;
		}

		class view_meter // the last level of the T9 scene mips at 1920x1080: 3x2 texels (0x7FF6E09042D3)
		{
		public:
			void add(const int pixel, const float light)
			{
				this->blocks[pixel / view_width * 2 / view_height * 3 + pixel % view_width * 3 / view_width] += light;
			}

			float get_light() const
			{
				auto sum = 0.0f;
				for (const auto block : this->blocks)
				{
					sum += std::log(std::max(block * 6.0f / (view_width * view_height), 0.001f));
				}

				return std::exp(sum / static_cast<float>(this->blocks.size()));
			}

		private:
			std::array<float, 6> blocks{};
		};

		struct view_light
		{
			std::array<float, 6> values;
			bool closed; // inside of a wall, or in a gap that is seen from behind
		};

		view_light measure(const triangle_tree& tree, const cube_finder& finder, const std::vector<light_cube>& cubes, const std::vector<vec3>& origins, const vec3& point)
		{
			view_light result{};
			auto near_hits = 0;
			auto back_hits = 0;
			for (auto view = 0; view < 6; view++)
			{
				view_meter meter;
				for (auto i = 0; i < view_width * view_height; i++)
				{
					const auto direction = get_view_direction(view, i);
					const auto [distance, behind] = tree.trace(point, direction);
					if (distance == FLT_MAX)
					{
						meter.add(i, sample_cube(cubes[0], direction));
						continue;
					}

					near_hits += distance < 10.0f;
					back_hits += behind;
					const auto reach = std::max(distance - 4.0f, 0.0f);
					const vec3 hit{point[0] + direction[0] * reach, point[1] + direction[1] * reach, point[2] + direction[2] * reach};
					const auto cube = finder.find(hit);
					const vec3 from_probe{hit[0] - origins[cube][0], hit[1] - origins[cube][1], hit[2] - origins[cube][2]};
					meter.add(i, sample_cube(cubes[cube], cube ? from_probe : direction));
				}

				result.values[view] = meter.get_light();
			}

			result.closed = std::max(near_hits, back_hits) > view_width * view_height * 3;
			return result;
		}

		bool is_near_camera(const view_block& block, const std::optional<mapents::minimap_frame>& area)
		{
			const auto margin = 1024.0f;
			for (auto axis = 0; area && axis < 2; axis++)
			{
				if (block.center[axis] + block.half[axis] < area->mins[axis] - margin || block.center[axis] - block.half[axis] > area->maxs[axis] + margin)
				{
					return false;
				}
			}

			return true;
		}

		class light_grid // the vertices of all blocks, neighbour blocks share their ends
		{
		public:
			light_grid(const vec3& mins, const std::vector<view_block>& blocks, const std::vector<std::vector<view_light>>& lights, const std::array<unsigned int, 3>& counts,
				const std::array<std::uint16_t, 3>& block_dims) : mins(mins), block_dims(block_dims)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					this->dims[axis] = static_cast<std::size_t>(counts[axis]) * (block_dims[axis] - 1) + 1;
				}

				this->cells.resize(this->dims[0] * this->dims[1] * this->dims[2]);
				for (auto i = 0u; i < blocks.size(); i++)
				{
					for (auto k = 0u; k < lights[i].size(); k++)
					{
						this->cells[this->get_index(blocks[i], k)] = lights[i][k];
					}
				}
			}

			void fill_closed_cells() // BO3 mixes the vertices across walls, a bright gap behind a dark room darkens it
			{
				const std::array<std::ptrdiff_t, 3> strides{1, static_cast<std::ptrdiff_t>(this->dims[0]), static_cast<std::ptrdiff_t>(this->dims[0] * this->dims[1])};
				std::size_t closed = 0;
				std::size_t filled = 0;
				for (auto pass = 0; pass < 3; pass++) // a vertex of the same grid box is 3 steps away
				{
					const auto source = this->cells;
					for (auto i = 0u; i < source.size(); i++)
					{
						if (!source[i] || !source[i]->closed)
						{
							continue;
						}

						closed += pass == 0;
						auto light = view_light{{FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX}, true};
						for (auto axis = 0; axis < 3; axis++)
						{
							const auto place = i / strides[axis] % this->dims[axis];
							for (const auto side : {-1, 1})
							{
								if ((side < 0 && place == 0) || (side > 0 && place + 1 == this->dims[axis]))
								{
									continue;
								}

								const auto& other = source[i + side * strides[axis]];
								for (auto view = 0; view < 6 && other && !other->closed; view++)
								{
									light.values[view] = std::min(light.values[view], other->values[view]);
									light.closed = false;
								}
							}
						}

						if (!light.closed)
						{
							this->cells[i] = light;
							filled++;
						}
					}
				}

				ZONETOOL_INFO("exposure grid: %zu of %zu vertices are closed in, %zu take the light of their neighbours", closed, this->cells.size(), filled);
			}

			void store(std::vector<view_block>& blocks, const std::vector<std::vector<view_light>>& lights) const
			{
				for (auto b = 0u; b < blocks.size(); b++)
				{
					const auto count = lights[b].size();
					blocks[b].values.resize(count * 6);
					for (auto i = 0u; i < count; i++)
					{
						const auto& light = this->cells[this->get_index(blocks[b], i)];
						for (auto view = 0; view < 6; view++)
						{
							blocks[b].values[view * count + i] = light->values[view];
						}
					}
				}
			}

		private:
			vec3 mins;
			std::array<std::uint16_t, 3> block_dims;
			std::array<std::size_t, 3> dims{};
			std::vector<std::optional<view_light>> cells;

			std::size_t get_index(const view_block& block, const std::size_t vertex) const
			{
				const std::array<std::size_t, 3> position{vertex % this->block_dims[0], vertex / this->block_dims[0] % this->block_dims[1], vertex / this->block_dims[0] / this->block_dims[1]};
				std::array<std::size_t, 3> place{};
				for (auto axis = 0; axis < 3; axis++)
				{
					place[axis] = static_cast<std::size_t>(std::lround((block.center[axis] - block.half[axis] - this->mins[axis]) / spacing)) + position[axis];
				}

				return (place[2] * this->dims[1] + place[1]) * this->dims[0] + place[0];
			}
		};

		float measure_lit_air(const triangle_tree& tree, const std::vector<light_cube>& cubes, const std::optional<mapents::minimap_frame>& camera_area, const sun_air& air)
		{
			constexpr auto turns = 16;
			constexpr auto steps = 16;
			std::vector<std::array<float, 2>> sums(cubes.size());
			std::vector<std::size_t> order(cubes.size());
			std::iota(order.begin(), order.end(), std::size_t{0});
			std::for_each(std::execution::par, order.begin(), order.end(), [&](const std::size_t index)
			{
				const auto& eye = cubes[index].origin;
				if (!index || (camera_area && (eye[0] < camera_area->mins[0] || eye[0] > camera_area->maxs[0] || eye[1] < camera_area->mins[1] || eye[1] > camera_area->maxs[1])))
				{
					return;
				}

				for (auto view = 0; view < turns * 3; view++)
				{
					const auto azimuth = 2.0f * std::numbers::pi_v<float> * (static_cast<float>(view % turns) + 0.5f) / turns;
					const auto elevation = static_cast<float>(view / turns) * 0.15f - 0.1f;
					const vec3 direction{std::cos(elevation) * std::cos(azimuth), std::cos(elevation) * std::sin(azimuth), std::sin(elevation)};
					const auto length = std::min(tree.trace(eye, direction).distance, air.distance) / steps;
					const auto angle = 1.0f - air.phase * (direction[0] * air.to_sun[0] + direction[1] * air.to_sun[1] + direction[2] * air.to_sun[2]);
					for (auto step = 0; step < steps; step++)
					{
						const auto distance = length * (static_cast<float>(step) + 0.5f);
						const vec3 point{eye[0] + direction[0] * distance, eye[1] + direction[1] * distance, eye[2] + direction[2] * distance};
						const auto light = length * std::exp2(-distance * air.extinction) / (angle * angle);
						sums[index][0] += tree.trace(point, air.to_sun).distance == FLT_MAX ? light : 0.0f;
						sums[index][1] += light;
					}
				}
			});

			auto lit = 0.0f;
			auto all = 0.0f;
			for (const auto& sum : sums)
			{
				lit += sum[0];
				all += sum[1];
			}

			return all > 0.0f ? lit / all : 1.0f;
		}

		view_light_data trace_views(std::vector<triangle>&& triangles, const std::vector<light_cube>& cubes, const std::array<float, 3>& mins, const std::array<float, 3>& maxs,
			const std::optional<mapents::minimap_frame>& camera_area, const sun_air& air)
		{
			const triangle_tree tree(std::move(triangles));
			const cube_finder finder(cubes, mins, maxs);
			std::vector<vec3> origins;
			for (const auto& cube : cubes)
			{
				origins.push_back(cube.origin);
			}

			std::vector<view_block> blocks;
			const std::array<std::uint16_t, 3> dims{16, 16, 12};
			std::array<unsigned int, 3> counts{};
			for (auto axis = 0; axis < 3; axis++)
			{
				counts[axis] = std::max(static_cast<unsigned int>(std::ceil((maxs[axis] - mins[axis]) / ((dims[axis] - 1) * spacing))), 1u);
			}

			for (auto i = 0u; i < counts[0] * counts[1] * counts[2]; i++)
			{
				const std::array<unsigned int, 3> position{i % counts[0], i / counts[0] % counts[1], i / counts[0] / counts[1]};
				view_block block{{}, {}, dims};
				for (auto axis = 0; axis < 3; axis++)
				{
					block.half[axis] = (dims[axis] - 1) * spacing * 0.5f;
					block.center[axis] = mins[axis] + (position[axis] * 2 + 1) * block.half[axis];
				}

				if (is_near_camera(block, camera_area))
				{
					blocks.push_back(std::move(block));
				}
			}

			std::vector<std::vector<view_light>> lights(blocks.size());
			std::vector<std::size_t> order(blocks.size());
			std::iota(order.begin(), order.end(), std::size_t{0});
			std::for_each(std::execution::par, order.begin(), order.end(), [&](const std::size_t index)
			{
				const auto& block = blocks[index];
				std::vector<vec3> points(static_cast<std::size_t>(dims[0]) * dims[1] * dims[2]);
				for (auto i = 0u; i < points.size(); i++)
				{
					const std::array<std::size_t, 3> position{i % dims[0], i / dims[0] % dims[1], i / dims[0] / dims[1]};
					for (auto axis = 0; axis < 3; axis++)
					{
						points[i][axis] = block.center[axis] - block.half[axis] + position[axis] * spacing;
					}
				}

				if (std::ranges::none_of(points, [&](const vec3& point) { return finder.find(point) != 0; }))
				{
					return;
				}

				lights[index].resize(points.size());
				std::ranges::transform(points, lights[index].begin(), [&](const vec3& point) { return measure(tree, finder, cubes, origins, point); });
			});

			light_grid grid(mins, blocks, lights, counts, dims);
			grid.fill_closed_cells();
			grid.store(blocks, lights);

			std::erase_if(blocks, [](const view_block& block) { return block.values.empty(); });
			return {std::move(blocks), measure_lit_air(tree, cubes, camera_area, air)};
		}

		std::uint64_t get_key(const std::vector<triangle>& triangles, const std::vector<light_cube>& cubes, const vec3& mins, const vec3& maxs,
			const std::optional<mapents::minimap_frame>& camera_area, const sun_air& air)
		{
			fingerprint key;
			key.add_value(5u).add_value(air).add_value(mins).add_value(maxs); // revision
			if (camera_area)
			{
				key.add_value(camera_area->mins).add_value(camera_area->maxs);
			}

			key.add({reinterpret_cast<const char*>(triangles.data()), triangles.size() * sizeof(triangle)});
			for (const auto& cube : cubes)
			{
				key.add_value(cube.origin).add({reinterpret_cast<const char*>(cube.light.data()), cube.light.size() * sizeof(float)});
				for (const auto* blend : cube.blends)
				{
					key.add_value(blend->origin).add_value(blend->rotation).add_value(blend->sizeMin).add_value(blend->sizeMax);
					key.add_value(blend->blendMins).add_value(blend->blendMaxs).add_value(blend->negative);
				}
			}

			return key.value();
		}

		void save_views(const std::filesystem::path& path, const view_light_data& views)
		{
			std::filesystem::create_directories(path.parent_path());
			std::ofstream file(path, std::ios::binary);
			file.write(reinterpret_cast<const char*>(&views.lit_air), sizeof(views.lit_air));
			for (const auto& block : views.blocks)
			{
				file.write(reinterpret_cast<const char*>(&block.center), sizeof(block.center));
				file.write(reinterpret_cast<const char*>(&block.half), sizeof(block.half));
				file.write(reinterpret_cast<const char*>(&block.dims), sizeof(block.dims));
				file.write(reinterpret_cast<const char*>(block.values.data()), static_cast<std::streamsize>(block.values.size() * sizeof(float)));
			}
		}

		view_light_data load_views(const std::filesystem::path& path)
		{
			view_light_data views{};
			std::ifstream file(path, std::ios::binary);
			file.read(reinterpret_cast<char*>(&views.lit_air), sizeof(views.lit_air));
			view_block block{};
			while (file.read(reinterpret_cast<char*>(&block.center), sizeof(block.center)))
			{
				file.read(reinterpret_cast<char*>(&block.half), sizeof(block.half));
				file.read(reinterpret_cast<char*>(&block.dims), sizeof(block.dims));
				block.values.resize(static_cast<std::size_t>(block.dims[0]) * block.dims[1] * block.dims[2] * 6);
				file.read(reinterpret_cast<char*>(block.values.data()), static_cast<std::streamsize>(block.values.size() * sizeof(float)));
				views.blocks.push_back(block);
			}

			return views;
		}
	}

	std::uint64_t get_cell_count(const std::array<float, 3>& mins, const std::array<float, 3>& maxs)
	{
		const auto dims = get_cell_dims(mins, maxs);
		return static_cast<std::uint64_t>(dims[0]) * dims[1] * dims[2];
	}

	float measure_horizon(const light_cube& cube)
	{
		auto sum = 0.0f;
		for (const auto view : {0, 1, 3, 4})
		{
			view_meter meter;
			for (auto i = 0; i < view_width * view_height; i++)
			{
				meter.add(i, sample_cube(cube, get_view_direction(view, i)));
			}

			sum += std::log(meter.get_light());
		}

		return std::exp(sum / 4.0f);
	}

	view_light_data measure_views(std::vector<triangle>&& triangles, const std::vector<light_cube>& cubes, const std::array<float, 3>& mins, const std::array<float, 3>& maxs,
		const std::optional<mapents::minimap_frame>& camera_area, const sun_air& air)
	{
		const auto path = std::filesystem::path(filesystem::get_dump_path()) / "cache" / "exposure_views.bin";
		const auto key = get_key(triangles, cubes, mins, maxs, camera_area, air);
		if (is_dump_current(path, key))
		{
			return load_views(path);
		}

		auto views = trace_views(std::move(triangles), cubes, mins, maxs, camera_area, air);
		save_views(path, views);
		update_dump_cache(path, key);
		return views;
	}
}
