#include <std_include.hpp>

#include "../../include.hpp"
#include "waypoints.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	namespace
	{
		using cell = std::pair<int, int>;

		struct border
		{
			vec3 start;
			vec3 end;
		};

		cell get_cell(const vec3& position, const float size)
		{
			return {static_cast<int>(std::floor(position[0] / size)), static_cast<int>(std::floor(position[1] / size))};
		}

		float get_distance(const vec3& a, const vec3& b)
		{
			return std::hypot(b[0] - a[0], b[1] - a[1]);
		}

		std::unordered_set<int> find_used_islands(const nav_surface& surface)
		{
			std::unordered_map<int, float> sizes;
			for (const auto& area : surface.areas())
			{
				sizes[area.island] += area.size;
			}

			const auto largest = sizes.empty() ? 0.0f : std::ranges::max(sizes | std::views::values);
			std::unordered_set<int> islands;
			for (const auto& [island, size] : sizes)
			{
				if (size >= largest * 0.02f)
				{
					islands.insert(island);
				}
			}

			return islands;
		}

		std::map<cell, std::vector<border>> find_borders(const nav_surface& surface)
		{
			std::map<cell, std::vector<border>> borders;
			for (const auto& area : surface.areas())
			{
				for (auto i = 0ull; i < area.edges.size(); i++)
				{
					if (area.edges[i].neighbor >= 0)
					{
						continue;
					}

					const auto& a = area.edges[i].vertex;
					const auto& b = area.edges[(i + 1) % area.edges.size()].vertex;
					const auto first = get_cell({std::min(a[0], b[0]) - 96.0f, std::min(a[1], b[1]) - 96.0f, 0.0f}, 128.0f);
					const auto last = get_cell({std::max(a[0], b[0]) + 96.0f, std::max(a[1], b[1]) + 96.0f, 0.0f}, 128.0f);
					for (auto x = first.first; x <= last.first; x++)
					{
						for (auto y = first.second; y <= last.second; y++)
						{
							borders[{x, y}].push_back({a, b});
						}
					}
				}
			}

			return borders;
		}

		float get_border_distance(const border& line, const vec3& position)
		{
			const auto x = line.end[0] - line.start[0];
			const auto y = line.end[1] - line.start[1];
			const auto length = x * x + y * y;
			const auto projection = (position[0] - line.start[0]) * x + (position[1] - line.start[1]) * y;
			const auto factor = length > 0.0f ? std::clamp(projection / length, 0.0f, 1.0f) : 0.0f;
			return std::hypot(position[0] - line.start[0] - factor * x, position[1] - line.start[1] - factor * y);
		}

		int get_clearance(const std::map<cell, std::vector<border>>& borders, const vec3& position)
		{
			auto distance = 96.0f;
			if (const auto iter = borders.find(get_cell(position, 128.0f)); iter != borders.end())
			{
				for (const auto& line : iter->second)
				{
					if (std::abs((line.start[2] + line.end[2]) * 0.5f - position[2]) < 96.0f)
					{
						distance = std::min(distance, get_border_distance(line, position));
					}
				}
			}

			return static_cast<int>(distance / 8.0f);
		}

		std::vector<waypoint_candidate> find_candidates(const nav_surface& surface)
		{
			const auto islands = find_used_islands(surface);
			const auto borders = find_borders(surface);
			std::vector<waypoint_candidate> candidates;
			const auto add = [&](const int area, const vec3& position)
			{
				candidates.push_back({{position, area}, get_clearance(borders, position)});
			};

			for (auto i = 0; i < static_cast<int>(surface.areas().size()); i++)
			{
				const auto& area = surface.areas()[i];
				if (area.edges.size() < 3 || !islands.contains(area.island))
				{
					continue;
				}

				add(i, {area.center[0], area.center[1], surface.get_height(i, area.center[0], area.center[1])});

				auto mins = area.edges.front().vertex;
				auto maxs = mins;
				for (const auto& edge : area.edges)
				{
					for (auto axis = 0; axis < 2; axis++)
					{
						mins[axis] = std::min(mins[axis], edge.vertex[axis]);
						maxs[axis] = std::max(maxs[axis], edge.vertex[axis]);
					}
				}

				for (auto x = std::ceil(mins[0] / 32.0f) * 32.0f; x <= maxs[0]; x += 32.0f)
				{
					for (auto y = std::ceil(mins[1] / 32.0f) * 32.0f; y <= maxs[1]; y += 32.0f)
					{
						if (surface.contains(i, x, y))
						{
							add(i, {x, y, surface.get_height(i, x, y)});
						}
					}
				}
			}

			std::ranges::stable_sort(candidates, std::greater{}, &waypoint_candidate::clearance);
			return candidates;
		}

		class waypoint_graph
		{
		public:
			waypoint_graph(const nav_surface& surface, const std::vector<vec3>& fixed_points)
				: surface_(surface), fixed_count_(fixed_points.size())
			{
				for (const auto& position : fixed_points)
				{
					this->add_waypoint(surface.find_point(position));
				}
			}

			void add_candidate(const surface_point& point, const float spacing)
			{
				const auto is_free = std::ranges::all_of(this->find_near(point, spacing), [&](const std::uint16_t index)
				{
					return index < this->fixed_count_;
				});

				if (is_free)
				{
					this->add_waypoint(point);
				}
			}

			void add_links()
			{
				for (auto i = 0ull; i < this->waypoints_.size(); i++)
				{
					this->waypoints_[i].links = this->find_near(this->waypoints_[i].point, 256.0f);
					std::erase(this->waypoints_[i].links, static_cast<std::uint16_t>(i));
				}
			}

			std::size_t size() const
			{
				return this->waypoints_.size();
			}

			std::vector<waypoint> take()
			{
				return std::move(this->waypoints_);
			}

		private:
			void add_waypoint(const surface_point& point)
			{
				this->cells_[get_cell(point.position, 256.0f)].push_back(static_cast<std::uint16_t>(this->waypoints_.size()));
				this->waypoints_.push_back({point, {}});
			}

			std::vector<std::uint16_t> find_near(const surface_point& point, const float distance) const
			{
				std::vector<std::uint16_t> result;
				const auto [x, y] = get_cell(point.position, 256.0f);
				for (auto i = 0; i < 9; i++)
				{
					const auto iter = this->cells_.find({x + i % 3 - 1, y + i / 3 - 1});
					if (iter == this->cells_.end())
					{
						continue;
					}

					std::ranges::copy_if(iter->second, std::back_inserter(result), [&](const std::uint16_t index)
					{
						const auto& other = this->waypoints_[index].point;
						return get_distance(point.position, other.position) <= distance && this->surface_.can_walk(point, other);
					});
				}

				return result;
			}

			const nav_surface& surface_;
			std::size_t fixed_count_;
			std::map<cell, std::vector<std::uint16_t>> cells_;
			std::vector<waypoint> waypoints_;
		};
	}

	std::vector<waypoint> build_waypoints(const nav_surface& surface, const std::vector<vec3>& fixed_points)
	{
		waypoint_graph graph(surface, fixed_points);
		for (const auto& candidate : find_candidates(surface))
		{
			if (graph.size() >= 0x1F00) // 0x2000 nodes with the zones (0x140319AC0)
			{
				ZONETOOL_WARNING("bot paths: the map is too large, some areas get no path nodes");
				break;
			}

			graph.add_candidate(candidate.point, 96.0f);
		}

		graph.add_links();
		return graph.take();
	}
}
