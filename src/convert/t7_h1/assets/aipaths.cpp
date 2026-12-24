#include <std_include.hpp>
#include "aipaths.hpp"

#include <iw7_h1/converter.hpp>
#include <t7_iw7/assets/navmesh.hpp>

namespace zonetool::t7::converter::h1::aipaths
{
	namespace target_paths = zonetool::iw7::converter::h1::aipaths;

	namespace
	{
		using vec3 = std::array<float, 3>;
		using cell = std::pair<int, int>;

		constexpr std::size_t max_nodes = 4000;

		std::vector<vec3> origins;

		struct path_node
		{
			vec3 origin;
			std::vector<std::size_t> links;
			std::size_t group;
		};

		float distance_2d(const vec3& a, const vec3& b)
		{
			return std::hypot(a[0] - b[0], a[1] - b[1]);
		}

		vec3 lerp(const vec3& a, const vec3& b, const float t)
		{
			return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
		}

		class walkable_floor
		{
		public:
			explicit walkable_floor(const iw7::navmesh::walk_mesh& mesh)
				: mesh_(mesh)
			{
				for (std::size_t area = 0; area < mesh.areas.size(); area++)
				{
					const auto [mins, maxs] = this->bounds(area);
					const auto last = get_cell(maxs[0], maxs[1]);
					for (auto [x, first_y] = get_cell(mins[0], mins[1]); x <= last.first; x++)
					{
						for (auto y = first_y; y <= last.second; y++)
						{
							this->cells_[{x, y}].push_back(area);
						}
					}
				}
			}

			std::pair<vec3, vec3> bounds(const std::size_t area) const
			{
				auto mins = this->mesh_.vertices[this->mesh_.areas[area][0]];
				auto maxs = mins;
				for (const auto index : this->mesh_.areas[area])
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						mins[axis] = std::min(mins[axis], this->mesh_.vertices[index][axis]);
						maxs[axis] = std::max(maxs[axis], this->mesh_.vertices[index][axis]);
					}
				}

				return {mins, maxs};
			}

			std::vector<float> heights(const float x, const float y) const
			{
				std::vector<float> result;
				const auto entry = this->cells_.find(get_cell(x, y));
				if (entry == this->cells_.end())
				{
					return result;
				}

				for (const auto area : entry->second)
				{
					if (const auto height = this->area_height(area, x, y))
					{
						result.push_back(*height);
					}
				}

				return result;
			}

			bool can_walk(const vec3& from, const vec3& to) const
			{
				constexpr auto step = 6.0f;
				constexpr auto max_rise = 18.0f;

				const auto steps = std::max(static_cast<int>(std::ceil(distance_2d(from, to) / step)), 1);
				auto height = from[2];
				for (auto i = 1; i <= steps; i++)
				{
					const auto point = lerp(from, to, static_cast<float>(i) / static_cast<float>(steps));
					std::optional<float> next;
					for (const auto candidate : this->heights(point[0], point[1]))
					{
						if (std::abs(candidate - height) <= max_rise && (!next || std::abs(candidate - height) < std::abs(*next - height)))
						{
							next = candidate;
						}
					}

					if (!next)
					{
						return false;
					}

					height = *next;
				}

				return std::abs(height - to[2]) <= max_rise;
			}

		private:
			static cell get_cell(const float x, const float y)
			{
				constexpr auto cell_size = 128.0f;
				return {static_cast<int>(std::floor(x / cell_size)), static_cast<int>(std::floor(y / cell_size))};
			}

			std::optional<float> area_height(const std::size_t area, const float x, const float y) const
			{
				constexpr auto edge_tolerance = -0.1f; // the edges of two areas do not always meet

				const auto& loop = this->mesh_.areas[area];
				for (std::size_t i = 0; i < loop.size(); i++)
				{
					const auto& a = this->mesh_.vertices[loop[i]];
					const auto& b = this->mesh_.vertices[loop[(i + 1) % loop.size()]];
					const auto length = distance_2d(a, b);
					if (length > 0.0f && ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) / length < edge_tolerance)
					{
						return std::nullopt;
					}
				}

				vec3 normal{};
				vec3 center{};
				for (std::size_t i = 0; i < loop.size(); i++)
				{
					const auto& a = this->mesh_.vertices[loop[i]];
					const auto& b = this->mesh_.vertices[loop[(i + 1) % loop.size()]];
					normal[0] += (a[1] - b[1]) * (a[2] + b[2]);
					normal[1] += (a[2] - b[2]) * (a[0] + b[0]);
					normal[2] += (a[0] - b[0]) * (a[1] + b[1]);
					for (auto axis = 0; axis < 3; axis++)
					{
						center[axis] += a[axis] / static_cast<float>(loop.size());
					}
				}

				if (std::abs(normal[2]) < 0.01f)
				{
					return std::nullopt;
				}

				return center[2] - (normal[0] * (x - center[0]) + normal[1] * (y - center[1])) / normal[2];
			}

			const iw7::navmesh::walk_mesh& mesh_;
			std::map<cell, std::vector<std::size_t>> cells_;
		};

		class path_graph
		{
		public:
			path_graph(const walkable_floor& floor, const float spacing)
				: floor_(floor), link_distance_(spacing * 1.6f)
			{
			}

			std::vector<std::size_t> reachable(const vec3& origin) const
			{
				std::vector<std::size_t> result;
				const auto [x, y] = this->get_cell(origin);
				for (auto cell_x = x - 1; cell_x <= x + 1; cell_x++)
				{
					for (auto cell_y = y - 1; cell_y <= y + 1; cell_y++)
					{
						const auto entry = this->cells_.find({cell_x, cell_y});
						if (entry == this->cells_.end())
						{
							continue;
						}

						for (const auto index : entry->second)
						{
							const auto& other = this->nodes_[index].origin;
							if (distance_2d(origin, other) <= this->link_distance_ && this->floor_.can_walk(origin, other)
								&& this->floor_.can_walk(other, origin))
							{
								result.push_back(index);
							}
						}
					}
				}

				return result;
			}

			void add(const vec3& origin, const std::vector<std::size_t>& links)
			{
				const auto index = this->nodes_.size();
				this->nodes_.push_back({origin, links, index});
				this->cells_[this->get_cell(origin)].push_back(index);
				for (const auto link : links)
				{
					this->nodes_[link].links.push_back(index);
					this->nodes_[this->find_group(link)].group = this->find_group(index);
				}
			}

			bool joins_groups(const std::vector<std::size_t>& links)
			{
				return std::ranges::any_of(links, [&](const std::size_t link)
				{
					return this->find_group(link) != this->find_group(links.front());
				});
			}

			std::size_t size() const
			{
				return this->nodes_.size();
			}

			std::vector<path_node> largest_group()
			{
				std::map<std::size_t, std::size_t> sizes;
				for (std::size_t i = 0; i < this->nodes_.size(); i++)
				{
					sizes[this->find_group(i)]++;
				}

				const auto largest = std::ranges::max_element(sizes, {}, &std::pair<const std::size_t, std::size_t>::second)->first;
				std::vector<std::size_t> indices(this->nodes_.size());
				std::vector<path_node> result;
				for (std::size_t i = 0; i < this->nodes_.size(); i++)
				{
					if (this->find_group(i) == largest)
					{
						indices[i] = result.size();
						result.push_back(this->nodes_[i]);
					}
				}

				for (auto& node : result)
				{
					for (auto& link : node.links)
					{
						link = indices[link];
					}
				}

				return result;
			}

		private:
			cell get_cell(const vec3& origin) const
			{
				return {static_cast<int>(std::floor(origin[0] / this->link_distance_)), static_cast<int>(std::floor(origin[1] / this->link_distance_))};
			}

			std::size_t find_group(std::size_t index)
			{
				while (this->nodes_[index].group != index)
				{
					this->nodes_[index].group = this->nodes_[this->nodes_[index].group].group;
					index = this->nodes_[index].group;
				}

				return index;
			}

			const walkable_floor& floor_;
			float link_distance_;
			std::vector<path_node> nodes_;
			std::map<cell, std::vector<std::size_t>> cells_;
		};

		void add_grid(const iw7::navmesh::walk_mesh& mesh, const walkable_floor& floor, const float spacing, path_graph& graph)
		{
			constexpr auto min_floor_distance = 40.0f;

			auto mins = mesh.vertices[0];
			auto maxs = mins;
			for (const auto& vertex : mesh.vertices)
			{
				for (auto axis = 0; axis < 2; axis++)
				{
					mins[axis] = std::min(mins[axis], vertex[axis]);
					maxs[axis] = std::max(maxs[axis], vertex[axis]);
				}
			}

			for (auto x = mins[0] + spacing / 2.0f; x < maxs[0]; x += spacing)
			{
				for (auto y = mins[1] + spacing / 2.0f; y < maxs[1]; y += spacing)
				{
					auto heights = floor.heights(x, y);
					std::ranges::sort(heights);
					std::optional<float> last;
					for (const auto height : heights)
					{
						if (!last || height - *last >= min_floor_distance)
						{
							const vec3 origin{x, y, height};
							graph.add(origin, graph.reachable(origin));
							last = height;
						}
					}
				}
			}
		}

		std::vector<vec3> connecting_points(const iw7::navmesh::walk_mesh& mesh, const float spacing)
		{
			std::vector<vec3> result;
			for (std::size_t area = 0; area < mesh.areas.size(); area++)
			{
				const auto& loop = mesh.areas[area];
				vec3 center{};
				for (const auto index : loop)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						center[axis] += mesh.vertices[index][axis] / static_cast<float>(loop.size());
					}
				}

				for (std::size_t i = 0; i < loop.size(); i++)
				{
					if (mesh.adjacent[area][i] < 0)
					{
						continue;
					}

					const auto middle = lerp(mesh.vertices[loop[i]], mesh.vertices[loop[(i + 1) % loop.size()]], 0.5f);
					const auto steps = static_cast<int>(distance_2d(center, middle) / spacing) + 1;
					for (auto step = 0; step <= steps; step++)
					{
						result.push_back(lerp(center, middle, static_cast<float>(step) / static_cast<float>(steps)));
					}
				}
			}

			return result;
		}

		void connect(const std::vector<vec3>& points, path_graph& graph)
		{
			for (auto changed = true; changed;)
			{
				changed = false;
				for (const auto& point : points)
				{
					const auto links = graph.reachable(point);
					if (links.empty() || graph.joins_groups(links))
					{
						graph.add(point, links);
						changed = true;
					}
				}
			}
		}

		std::vector<path_node> build_nodes(const iw7::navmesh::walk_mesh& mesh)
		{
			const walkable_floor floor(mesh);
			for (auto spacing = 80.0f; ; spacing *= 1.2f)
			{
				path_graph graph(floor, spacing);
				add_grid(mesh, floor, spacing, graph);
				connect(connecting_points(mesh, spacing), graph);
				auto nodes = graph.largest_group();
				if (nodes.size() <= max_nodes)
				{
					ZONETOOL_INFO("aipaths: %zu of %zu path nodes are connected, spacing %g", nodes.size(), graph.size(), spacing);
					return nodes;
				}
			}
		}
	}

	const std::vector<std::array<float, 3>>& node_origins()
	{
		return origins;
	}

	void dump(const NavMeshData* asset, const std::string& map_name, const zonetool::h1::clipMap_t& clip_map,
		const std::vector<target_paths::sight_triangle>& blockers)
	{
		origins.clear();
		const auto mesh = iw7::navmesh::get_walk_mesh(asset);
		if (mesh.areas.empty())
		{
			return;
		}

		std::vector<target_paths::path_node> nodes;
		for (const auto& source : build_nodes(mesh))
		{
			auto& node = nodes.emplace_back();
			node.constant.type = zonetool::h1::NODE_PATHNODE;
			node.constant.wOverlapNode[0] = -1;
			node.constant.wOverlapNode[1] = -1;
			node.constant.___u9.yaw_orient.localForward[0] = 1.0f;
			std::ranges::copy(source.origin, node.constant.vLocalOrigin);
			origins.push_back(source.origin);
			for (const auto link : source.links)
			{
				node.links.push_back({static_cast<std::uint16_t>(link), false});
			}
		}

		utils::memory::allocator allocator;
		auto* paths = target_paths::build_path_data(allocator.duplicate_string(std::format("maps/mp/{}.d3dbsp", map_name)), nodes, clip_map, allocator, blockers);
		zonetool::h1::path_data::dump(paths);
		zonetool::iw7::converter::h1::add_csv_row("aipaths", paths->name);
	}

	void clear()
	{
		origins.clear();
	}
}
