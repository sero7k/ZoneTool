#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "view_light.hpp"

#include <parallel.hpp>

namespace zonetool::h1::converter::t7::view_light
{
	namespace
	{
		using geometry::vec3;

		struct hit
		{
			float distance = FLT_MAX;
			vec3 normal{};
			float albedo{};
		};

		class triangle_tree
		{
		public:
			explicit triangle_tree(std::vector<surface_triangle> world) : triangles_(std::move(world))
			{
				this->nodes_.reserve(this->triangles_.size());
				if (!this->triangles_.empty())
				{
					this->add_node(0, static_cast<std::uint32_t>(this->triangles_.size()));
				}
			}

			hit find(const vec3& origin, const vec3& direction, const bool any) const
			{
				hit nearest;
				const vec3 inverse{1.0f / direction[0], 1.0f / direction[1], 1.0f / direction[2]};
				std::array<std::pair<std::uint32_t, float>, 64> waiting;
				auto count = 0u;
				if (!this->nodes_.empty())
				{
					waiting[count++] = {0u, 0.0f};
				}

				while (count)
				{
					const auto [index, entry] = waiting[--count];
					if (entry >= nearest.distance)
					{
						continue;
					}

					const auto& node = this->nodes_[index];
					if (!node.count)
					{
						std::array children{std::pair(index + 1, 0.0f), std::pair(node.first, 0.0f)};
						for (auto& [child, distance] : children)
						{
							distance = get_entry(this->nodes_[child].bounds, origin, inverse);
						}

						if (children[0].second < children[1].second)
						{
							std::swap(children[0], children[1]);
						}

						for (const auto& child : children) // the nearer one is next
						{
							if (child.second < nearest.distance)
							{
								waiting[count++] = child;
							}
						}

						continue;
					}

					for (const auto& triangle : std::span(this->triangles_).subspan(node.first, node.count))
					{
						add_hit(nearest, triangle, origin, direction);
					}

					if (any && nearest.distance < FLT_MAX)
					{
						break;
					}
				}

				return nearest;
			}

		private:
			struct node
			{
				geometry::box bounds;
				std::uint32_t first; // triangle, or the second child
				std::uint32_t count;
			};

			std::vector<surface_triangle> triangles_;
			std::vector<node> nodes_;

			void add_node(const std::uint32_t first, const std::uint32_t count)
			{
				constexpr auto leaf_size = 4u;
				const auto index = this->nodes_.size();
				geometry::box bounds, middles;
				const auto part = std::span(this->triangles_).subspan(first, count);
				for (const auto& triangle : part)
				{
					std::ranges::for_each(triangle.corners, [&](const vec3& corner) { bounds.include(corner); });
					middles.include(get_middle(triangle.corners));
				}

				this->nodes_.push_back({bounds, first, count});
				if (count <= leaf_size)
				{
					return;
				}

				const auto size = geometry::subtract(middles.max, middles.min);
				const auto axis = std::ranges::max_element(size) - size.begin();
				const auto half = count / 2;
				std::ranges::nth_element(part, part.begin() + half, {}, [axis](const surface_triangle& triangle) { return get_middle(triangle.corners)[axis]; });
				this->nodes_[index].count = 0;
				this->add_node(first, half);
				this->nodes_[index].first = static_cast<std::uint32_t>(this->nodes_.size());
				this->add_node(first + half, count - half);
			}

			static vec3 get_middle(const geometry::triangle& triangle)
			{
				return {triangle[0][0] + triangle[1][0] + triangle[2][0], triangle[0][1] + triangle[1][1] + triangle[2][1], triangle[0][2] + triangle[1][2] + triangle[2][2]};
			}

			static float get_entry(const geometry::box& bounds, const vec3& origin, const vec3& inverse)
			{
				auto enter = 0.0f, leave = FLT_MAX;
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto a = (bounds.min[axis] - origin[axis]) * inverse[axis], b = (bounds.max[axis] - origin[axis]) * inverse[axis];
					enter = std::max(enter, std::min(a, b));
					leave = std::min(leave, std::max(a, b));
				}

				return enter <= leave ? enter : FLT_MAX;
			}

			static void add_hit(hit& nearest, const surface_triangle& surface, const vec3& origin, const vec3& direction)
			{
				const auto& triangle = surface.corners;
				const auto a = geometry::subtract(triangle[1], triangle[0]), b = geometry::subtract(triangle[2], triangle[0]);
				const auto p = geometry::cross(direction, b);
				const auto determinant = geometry::dot(a, p);
				if (std::abs(determinant) < 1e-8f)
				{
					return;
				}

				const auto offset = geometry::subtract(origin, triangle[0]);
				const auto q = geometry::cross(offset, a);
				const auto u = geometry::dot(offset, p) / determinant, v = geometry::dot(direction, q) / determinant, distance = geometry::dot(b, q) / determinant;
				if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f && distance > 0.0f && distance < nearest.distance)
				{
					nearest = {distance, geometry::cross(b, a), surface.albedo}; // front faces are clockwise
				}
			}
		};

		constexpr auto side_count = 6u;
		constexpr auto columns = 4u, rows = 2u; // of rays in a view

		vec3 get_ray(const std::uint32_t side, const std::uint32_t ray)
		{
			constexpr auto wide = 0.76f, high = 0.43f;
			constexpr auto slant = 0.001f; // no ray along an axis
			const auto right = ((static_cast<float>(ray % columns) + 0.5f) / columns * 2.0f - 1.0f) * wide + slant;
			const auto up = ((static_cast<float>(ray / columns) + 0.5f) / rows * 2.0f - 1.0f) * high + slant;
			const auto axis = side % 3;
			vec3 result{};
			result[axis] = side < 3 ? 1.0f : -1.0f;
			result[axis == 0 ? 1 : 0] = right;
			result[axis == 2 ? 1 : 2] = up;
			return geometry::scale(result, 1.0f / geometry::length(result));
		}

		float get_level(const light_volume::axis_light& light, const vec3& normal)
		{
			auto level = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				level += geometry::dot(light[axis * 2 + (normal[axis] < 0.0f ? 1 : 0)], {0.2126f, 0.7152f, 0.0722f}) * normal[axis] * normal[axis];
			}

			return level;
		}
	}

	view_grid measure(std::vector<surface_triangle> world, const light_volume::volume& light, const vec3& to_sun, const float sun_light, const std::function<float(const vec3& direction)>& get_sky_light)
	{
		constexpr vec3 spacing{192.0f, 192.0f, 128.0f};
		constexpr auto horizon = 12000.0f;
		constexpr auto darkest = 0.01f / comworld::light_shape::bo3_light_scale;
		constexpr auto offset = 0.9f; // BO3 meters more than the picture shows, 18 views of mp_crash and mp_shipment
		view_grid result{light.bounds, {}, {}};
		for (auto axis = 0; axis < 3; axis++)
		{
			result.dims[axis] = static_cast<std::uint16_t>(std::ceil((light.bounds.max[axis] - light.bounds.min[axis]) / spacing[axis]) + 1.0f);
			result.bounds.max[axis] = light.bounds.min[axis] + static_cast<float>(result.dims[axis] - 1) * spacing[axis];
		}

		const auto vertex_count = static_cast<std::size_t>(result.dims[0]) * result.dims[1] * result.dims[2];
		result.stops.resize(vertex_count * side_count);
		std::array<float, side_count * columns * rows> sky_levels;
		for (auto i = 0u; i < sky_levels.size(); i++)
		{
			sky_levels[i] = get_sky_light(get_ray(i / (columns * rows), i % (columns * rows)));
		}

		const triangle_tree tree(std::move(world));
		parallel::for_each(vertex_count, 256, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto i = begin; i < end; i++)
			{
				const std::array<std::size_t, 3> cell{i % result.dims[0], i / result.dims[0] % result.dims[1], i / result.dims[0] / result.dims[1]};
				vec3 place{};
				for (auto axis = 0; axis < 3; axis++)
				{
					place[axis] = result.bounds.min[axis] + static_cast<float>(cell[axis]) * spacing[axis];
				}

				for (auto side = 0u; side < side_count; side++)
				{
					auto sum = 0.0f;
					for (auto ray = 0u; ray < columns * rows; ray++)
					{
						const auto direction = get_ray(side, ray);
						const auto found = tree.find(place, direction, false);
						auto level = sky_levels[side * columns * rows + ray];
						if (found.distance < horizon)
						{
							auto normal = geometry::scale(found.normal, 1.0f / std::max(geometry::length(found.normal), 1e-9f));
							normal = geometry::scale(normal, geometry::dot(normal, direction) > 0.0f ? -1.0f : 1.0f);
							auto point = geometry::subtract(place, geometry::scale(direction, -found.distance));
							point = geometry::subtract(point, geometry::scale(normal, -2.0f));
							const auto facing = geometry::dot(normal, to_sun);
							const auto sun = facing > 0.0f && tree.find(point, to_sun, true).distance == FLT_MAX ? facing * sun_light : 0.0f;
							level = found.albedo * (get_level(light_volume::sample(light, point), normal) + sun);
						}

						sum += std::log2((level + darkest) / 0.18f);
					}

					result.stops[side * vertex_count + i] = sum / (columns * rows) + offset;
				}
			}
		});
		return result;
	}
}
