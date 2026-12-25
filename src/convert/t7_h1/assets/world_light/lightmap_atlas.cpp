#include <std_include.hpp>
#include "lightmap_atlas.hpp"

#include <t7_iw7/parallel.hpp>

namespace zonetool::t7::converter::h1::world_light
{
	namespace
	{
		constexpr auto margin = 1u;
		constexpr auto unassigned = std::numeric_limits<unsigned int>::max();

		std::uint64_t get_edge(const unsigned int a, const unsigned int b)
		{
			return static_cast<std::uint64_t>(std::min(a, b)) << 32 | std::max(a, b);
		}

		std::uint64_t get_cell(const int x, const int y)
		{
			return static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32 | static_cast<std::uint32_t>(y);
		}

		std::pair<float, float> get_range(const flat_triangle& triangle, const float x, const float y)
		{
			auto range = std::pair(std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest());
			for (const auto& corner : triangle.corners)
			{
				const auto value = corner[0] * x + corner[1] * y;
				range = {std::min(range.first, value), std::max(range.second, value)};
			}

			return range;
		}

		bool has_separating_edge(const flat_triangle& a, const flat_triangle& b)
		{
			for (auto i = 0u; i < 3; i++)
			{
				const auto& start = a.corners[i];
				const auto& end = a.corners[(i + 1) % 3];
				const auto x = start[1] - end[1];
				const auto y = end[0] - start[0];
				const auto size = std::hypot(x, y);
				if (size <= 0.0f)
				{
					continue;
				}

				const auto range_a = get_range(a, x / size, y / size);
				const auto range_b = get_range(b, x / size, y / size);
				if (std::min(range_a.second, range_b.second) - std::max(range_a.first, range_b.first) <= 0.01f)
				{
					return true;
				}
			}

			return false;
		}

		bool overlaps(const flat_triangle& a, const flat_triangle& b)
		{
			return a.maxs[0] > b.mins[0] && b.maxs[0] > a.mins[0] && a.maxs[1] > b.mins[1] && b.maxs[1] > a.mins[1]
				&& !has_separating_edge(a, b) && !has_separating_edge(b, a);
		}

		void set_projection(lightmap_chart& chart, const vector3& normal)
		{
			chart.normal = length(normal) > 0.0f ? normal : vector3{0.0f, 0.0f, 1.0f};
			const auto side = std::abs(chart.normal.z) < 0.9f ? vector3{0.0f, 0.0f, 1.0f} : vector3{1.0f, 0.0f, 0.0f};
			chart.axis_u = normalize(cross(side, chart.normal));
			chart.axis_v = cross(chart.normal, chart.axis_u);
		}

		float find_closest_point(const std::array<std::array<float, 2>, 3>& corners, const float x, const float y, std::array<float, 3>& weights)
		{
			const auto side = [&](const std::array<float, 2>& a, const std::array<float, 2>& b)
			{
				return (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);
			};

			const auto area = (corners[1][0] - corners[0][0]) * (corners[2][1] - corners[0][1])
				- (corners[2][0] - corners[0][0]) * (corners[1][1] - corners[0][1]);
			if (area != 0.0f)
			{
				weights = {side(corners[1], corners[2]) / area, side(corners[2], corners[0]) / area, side(corners[0], corners[1]) / area};
				if (weights[0] >= 0.0f && weights[1] >= 0.0f && weights[2] >= 0.0f)
				{
					return 0.0f;
				}
			}

			auto best = std::numeric_limits<float>::max();
			for (auto i = 0u; i < 3; i++)
			{
				const auto& a = corners[i];
				const auto& b = corners[(i + 1) % 3];
				const auto edge_x = b[0] - a[0];
				const auto edge_y = b[1] - a[1];
				const auto size = edge_x * edge_x + edge_y * edge_y;
				const auto step = size > 0.0f ? std::clamp(((x - a[0]) * edge_x + (y - a[1]) * edge_y) / size, 0.0f, 1.0f) : 0.0f;
				const auto offset_x = a[0] + step * edge_x - x;
				const auto offset_y = a[1] + step * edge_y - y;
				const auto distance = offset_x * offset_x + offset_y * offset_y;
				if (distance < best)
				{
					best = distance;
					weights = {};
					weights[i] = 1.0f - step;
					weights[(i + 1) % 3] = step;
				}
			}

			return best;
		}
	}

	bool lightmap_chart::is_single_texel() const
	{
		return this->width == 1;
	}

	std::array<float, 2> lightmap_chart::project(const vector3& position) const
	{
		return {dot(position, this->axis_u), dot(position, this->axis_v)};
	}

	std::array<float, 2> lightmap_chart::get_texel(const vector3& position) const
	{
		if (this->is_single_texel())
		{
			return {static_cast<float>(this->x) + 0.5f, static_cast<float>(this->y) + 0.5f};
		}

		const auto flat = this->project(position);
		return {static_cast<float>(this->x + margin) + (flat[0] - this->mins[0]) / this->texel_size + 0.5f,
			static_cast<float>(this->y + margin) + (flat[1] - this->mins[1]) / this->texel_size + 0.5f};
	}

	overlap_grid::overlap_grid(const float cell_size)
		: cell_size_(cell_size)
	{
	}

	bool overlap_grid::add(const flat_triangle& triangle)
	{
		const auto get_index = [&](const float value)
		{
			return static_cast<int>(std::floor(value / this->cell_size_));
		};

		const auto for_each_cell = [&](auto&& visit)
		{
			for (auto y = get_index(triangle.mins[1]); y <= get_index(triangle.maxs[1]); y++)
			{
				for (auto x = get_index(triangle.mins[0]); x <= get_index(triangle.maxs[0]); x++)
				{
					if (!visit(get_cell(x, y)))
					{
						return false;
					}
				}
			}

			return true;
		};

		const auto is_free = for_each_cell([&](const std::uint64_t cell)
		{
			const auto found = this->cells_.find(cell);
			return found == this->cells_.end() || std::ranges::none_of(found->second, [&](const unsigned int other)
			{
				return overlaps(triangle, this->triangles_[other]);
			});
		});

		if (!is_free)
		{
			return false;
		}

		const auto index = static_cast<unsigned int>(this->triangles_.size());
		this->triangles_.emplace_back(triangle);
		return for_each_cell([&](const std::uint64_t cell)
		{
			this->cells_[cell].emplace_back(index);
			return true;
		});
	}

	lightmap_atlas::lightmap_atlas(const std::vector<gfxworld::world_surface>& surfaces, const light_scene& scene)
	{
		this->add_triangles(surfaces);
		this->build_charts();
		this->measure_charts(scene);
		this->fit_charts();
	}

	unsigned int lightmap_atlas::get_height() const
	{
		return this->height_;
	}

	unsigned int lightmap_atlas::get_page_count() const
	{
		return this->page_count_;
	}

	const std::vector<lightmap_chart>& lightmap_atlas::get_charts() const
	{
		return this->charts_;
	}

	const lightmap_triangle& lightmap_atlas::get_triangle(const unsigned int index) const
	{
		return this->triangles_[index];
	}

	void lightmap_atlas::add_triangles(const std::vector<gfxworld::world_surface>& surfaces)
	{
		std::map<std::array<float, 3>, unsigned int> welded;
		for (auto s = 0u; s < surfaces.size(); s++)
		{
			const auto& surface = surfaces[s];
			if (surface.is_sky)
			{
				continue;
			}

			std::vector<unsigned int> ids(surface.vertices.size());
			for (auto i = 0u; i < ids.size(); i++)
			{
				const auto& xyz = surface.vertices[i].xyz;
				ids[i] = welded.try_emplace({xyz[0], xyz[1], xyz[2]}, static_cast<unsigned int>(welded.size())).first->second;
			}

			for (auto first = 0u; first + 2 < surface.indices.size(); first += 3)
			{
				lightmap_triangle triangle{};
				triangle.surface = s;
				triangle.first_index = first;
				vector3 vertex_normal{};
				for (auto corner = 0u; corner < 3; corner++)
				{
					const auto index = surface.indices[first + corner];
					triangle.corners[corner] = to_vector(surface.vertices[index].xyz);
					triangle.welded[corner] = ids[index];
					vertex_normal = vertex_normal + unpack_direction(surface.vertices[index].normal.packed);
				}

				const auto normal = cross(triangle.corners[1] - triangle.corners[0], triangle.corners[2] - triangle.corners[0]);
				triangle.normal = normalize(normal) * (dot(normal, vertex_normal) < 0.0f ? -1.0f : 1.0f);
				triangle.area = length(normal) * 0.5f;
				for (auto corner = 0u; corner < 3; corner++)
				{
					const auto a = triangle.welded[corner];
					const auto b = triangle.welded[(corner + 1) % 3];
					if (a != b)
					{
						this->edges_.emplace_back(get_edge(a, b), static_cast<unsigned int>(this->triangles_.size()));
					}
				}

				this->triangles_.emplace_back(triangle);
			}
		}

		std::ranges::sort(this->edges_);
	}

	flat_triangle lightmap_atlas::flatten(const lightmap_chart& chart, const unsigned int triangle) const
	{
		flat_triangle result{};
		for (auto corner = 0u; corner < 3; corner++)
		{
			result.corners[corner] = chart.project(this->triangles_[triangle].corners[corner]);
		}

		for (auto axis = 0u; axis < 2; axis++)
		{
			result.mins[axis] = std::min({result.corners[0][axis], result.corners[1][axis], result.corners[2][axis]});
			result.maxs[axis] = std::max({result.corners[0][axis], result.corners[1][axis], result.corners[2][axis]});
		}

		return result;
	}

	void lightmap_atlas::grow_chart(const unsigned int seed, const unsigned int index, overlap_grid* grid)
	{
		auto& chart = this->charts_[index];
		set_projection(chart, this->triangles_[seed].normal);
		if (grid)
		{
			grid->add(this->flatten(chart, seed));
		}

		this->chart_of_[seed] = index;
		std::vector<unsigned int> pending{seed};
		while (!pending.empty())
		{
			const auto current = pending.back();
			pending.pop_back();
			chart.triangles.emplace_back(current);
			const auto& welded = this->triangles_[current].welded;
			for (auto corner = 0u; corner < 3; corner++)
			{
				const auto edge = get_edge(welded[corner], welded[(corner + 1) % 3]);
				for (auto itr = std::ranges::lower_bound(this->edges_, std::pair(edge, 0u)); itr != this->edges_.end() && itr->first == edge; ++itr)
				{
					const auto next = itr->second;
					const auto& triangle = this->triangles_[next];
					if (this->chart_of_[next] != unassigned || (triangle.area > 0.0f && dot(triangle.normal, chart.normal) < 0.5f)
						|| (grid && !grid->add(this->flatten(chart, next))))
					{
						continue;
					}

					this->chart_of_[next] = index;
					pending.emplace_back(next);
				}
			}
		}
	}

	bool lightmap_atlas::is_folded(const lightmap_chart& chart, const float cell_size) const
	{
		overlap_grid grid(cell_size);
		return !std::ranges::all_of(chart.triangles, [&](const unsigned int triangle)
		{
			return grid.add(this->flatten(chart, triangle));
		});
	}

	void lightmap_atlas::split_chart(const unsigned int index, const float cell_size)
	{
		const auto triangles = std::exchange(this->charts_[index].triangles, {});
		for (const auto triangle : triangles)
		{
			this->chart_of_[triangle] = unassigned;
		}

		auto target_index = index;
		for (const auto seed : triangles)
		{
			if (this->chart_of_[seed] == unassigned)
			{
				overlap_grid grid(cell_size);
				this->grow_chart(seed, target_index, &grid);
				target_index = static_cast<unsigned int>(this->charts_.size());
				this->charts_.emplace_back();
			}
		}

		this->charts_.pop_back();
	}

	void lightmap_atlas::build_charts()
	{
		this->chart_of_.assign(this->triangles_.size(), unassigned);
		std::vector<unsigned int> order(this->triangles_.size());
		std::iota(order.begin(), order.end(), 0u);
		std::ranges::stable_sort(order, std::greater{}, [&](const unsigned int triangle)
		{
			return this->triangles_[triangle].area;
		});

		for (const auto seed : order)
		{
			if (this->chart_of_[seed] == unassigned)
			{
				this->charts_.emplace_back();
				this->grow_chart(seed, static_cast<unsigned int>(this->charts_.size() - 1), nullptr);
			}
		}

		std::vector<float> folded_cells(this->charts_.size());
		iw7::parallel_for(static_cast<std::uint32_t>(this->charts_.size()), [&](const std::uint32_t index, std::uint32_t)
		{
			const auto& chart = this->charts_[index];
			auto area = 0.0f;
			for (const auto triangle : chart.triangles)
			{
				area += this->triangles_[triangle].area;
			}

			const auto cell_size = std::max(2.0f * std::sqrt(area / static_cast<float>(chart.triangles.size())), 0.25f);
			if (chart.triangles.size() > 1 && this->is_folded(chart, cell_size))
			{
				folded_cells[index] = cell_size;
			}
		});

		for (auto i = 0u; i < folded_cells.size(); i++)
		{
			if (folded_cells[i] > 0.0f)
			{
				this->split_chart(i, folded_cells[i]);
			}
		}
	}

	void lightmap_atlas::measure_charts(const light_scene& scene)
	{
		iw7::parallel_for(static_cast<std::uint32_t>(this->charts_.size()), [&](const std::uint32_t index, std::uint32_t)
		{
			auto& chart = this->charts_[index];
			chart.mins.fill(std::numeric_limits<float>::max());
			chart.maxs.fill(std::numeric_limits<float>::lowest());
			chart.probe_spacing = std::numeric_limits<float>::max();
			for (const auto triangle : chart.triangles)
			{
				const auto flat = this->flatten(chart, triangle);
				for (auto axis = 0u; axis < 2; axis++)
				{
					chart.mins[axis] = std::min(chart.mins[axis], flat.mins[axis]);
					chart.maxs[axis] = std::max(chart.maxs[axis], flat.maxs[axis]);
				}

				const auto& corners = this->triangles_[triangle].corners;
				chart.probe_spacing = std::min(chart.probe_spacing, scene.get_probe_spacing((corners[0] + corners[1] + corners[2]) * (1.0f / 3.0f)));
			}
		});
	}

	float lightmap_atlas::size_charts(const float scale)
	{
		std::uint64_t area{};
		for (auto& chart : this->charts_)
		{
			const std::array size{chart.maxs[0] - chart.mins[0], chart.maxs[1] - chart.mins[1]};
			const auto extent = std::max(size[0], size[1]);
			const auto texel_size = chart.probe_spacing < 65536.0f ? chart.probe_spacing * 0.25f * scale : extent;
			chart.texel_size = std::max({texel_size, 4.0f * scale, extent / 1024.0f});
			chart.width = static_cast<unsigned int>(std::ceil(size[0] / chart.texel_size)) + 1 + 2 * margin;
			chart.height = static_cast<unsigned int>(std::ceil(size[1] / chart.texel_size)) + 1 + 2 * margin;
			if (extent < chart.texel_size)
			{
				chart.width = 1;
				chart.height = 1;
			}

			area += static_cast<std::uint64_t>(chart.width) * chart.height;
		}

		return static_cast<float>(static_cast<double>(area) / (static_cast<double>(width) * max_height));
	}

	void lightmap_atlas::fit_charts()
	{
		constexpr auto coarsest_scale = 4.0f / 0.9f; // texels per probe
		if (this->charts_.empty())
		{
			return;
		}

		for (auto page_count = 1u; page_count <= max_pages; page_count++)
		{
			for (auto scale = 1.0f; page_count == max_pages || scale <= coarsest_scale; scale *= 1.05f)
			{
				const auto needed_pages = this->size_charts(scale);
				if (scale > 65536.0f)
				{
					ZONETOOL_FATAL("lightmap: %zu charts do not fit %u pages of %ux%u texels", this->charts_.size(), max_pages, width, max_height);
				}

				if (needed_pages <= static_cast<float>(page_count) && this->pack_charts(page_count))
				{
					ZONETOOL_INFO("lightmap: %zu triangles in %zu charts, %u pages of %ux%u, %.2f texels per probe", this->triangles_.size(),
						this->charts_.size(), page_count, width, this->height_, 4.0f / scale);
					return;
				}
			}
		}
	}

	void lightmap_atlas::assign_pages(const unsigned int page_count)
	{
		std::vector<unsigned int> order(this->charts_.size());
		std::iota(order.begin(), order.end(), 0u);
		std::ranges::stable_sort(order, std::less{}, [&](const unsigned int index)
		{
			return this->triangles_[this->charts_[index].triangles.front()].surface;
		});

		const auto get_area = [&](const unsigned int index)
		{
			return static_cast<std::uint64_t>(this->charts_[index].width) * this->charts_[index].height;
		};

		const auto total = std::accumulate(order.begin(), order.end(), std::uint64_t{}, [&](const std::uint64_t sum, const unsigned int index)
		{
			return sum + get_area(index);
		});

		std::uint64_t used{};
		for (const auto index : order)
		{
			this->charts_[index].page = static_cast<unsigned int>(used * page_count / total);
			used += get_area(index);
		}
	}

	bool lightmap_atlas::pack_charts(const unsigned int page_count)
	{
		this->assign_pages(page_count);
		std::vector<unsigned int> heights(page_count);
		iw7::parallel_for(page_count, [&](const std::uint32_t page, std::uint32_t)
		{
			heights[page] = this->pack_page(page);
		});

		if (std::ranges::contains(heights, 0u))
		{
			return false;
		}

		this->height_ = (std::ranges::max(heights) + 3) & ~3u;
		this->page_count_ = page_count;
		return true;
	}

	unsigned int lightmap_atlas::pack_page(const unsigned int page)
	{
		std::vector<unsigned int> order;
		for (auto i = 0u; i < this->charts_.size(); i++)
		{
			if (this->charts_[i].page == page)
			{
				order.emplace_back(i);
			}
		}

		std::ranges::stable_sort(order, std::greater{}, [&](const unsigned int index)
		{
			return std::pair(this->charts_[index].height, this->charts_[index].width);
		});

		auto used_height = 1u;
		std::vector<unsigned int> skyline(width);
		std::vector<unsigned int> window(width); // sliding maximum
		for (const auto index : order)
		{
			auto& chart = this->charts_[index];
			auto first = 0u;
			auto last = 0u;
			chart.y = max_height;
			for (auto x = 0u; x < width; x++)
			{
				while (last > first && skyline[window[last - 1]] <= skyline[x])
				{
					last--;
				}

				window[last++] = x;
				if (window[first] + chart.width <= x)
				{
					first++;
				}

				if (x + 1 >= chart.width && skyline[window[first]] < chart.y)
				{
					chart.x = x + 1 - chart.width;
					chart.y = skyline[window[first]];
				}
			}

			if (chart.y + chart.height > max_height)
			{
				return 0;
			}

			std::fill_n(skyline.begin() + chart.x, chart.width, chart.y + chart.height);
			used_height = std::max(used_height, chart.y + chart.height);
		}

		return used_height;
	}

	std::vector<chart_sample> lightmap_atlas::rasterize(const lightmap_chart& chart, const unsigned int resolution) const
	{
		const auto chart_width = chart.width * resolution;
		const auto chart_height = chart.height * resolution;
		std::vector<float> distances(static_cast<std::size_t>(chart_width) * chart_height, std::numeric_limits<float>::max());
		std::vector<chart_sample> samples(distances.size());
		if (chart.is_single_texel())
		{
			for (auto i = 0u; i < samples.size(); i++)
			{
				const auto triangle = chart.triangles[i * chart.triangles.size() / samples.size()];
				samples[i] = {chart.x * resolution + i % resolution, chart.y * resolution + i / resolution, triangle, {1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f}};
			}

			return samples;
		}

		for (const auto triangle : chart.triangles)
		{
			std::array<std::array<float, 2>, 3> corners;
			for (auto corner = 0u; corner < 3; corner++)
			{
				const auto texel = chart.get_texel(this->triangles_[triangle].corners[corner]);
				corners[corner] = {(texel[0] - static_cast<float>(chart.x)) * static_cast<float>(resolution),
					(texel[1] - static_cast<float>(chart.y)) * static_cast<float>(resolution)};
			}

			const auto get_reach = [&](const unsigned int axis, const unsigned int size)
			{
				const auto low = std::min({corners[0][axis], corners[1][axis], corners[2][axis]}) - 1.5f;
				const auto high = std::max({corners[0][axis], corners[1][axis], corners[2][axis]}) + 2.5f;
				return std::pair(static_cast<unsigned int>(std::max(0.0f, low)), std::min(size, static_cast<unsigned int>(std::max(0.0f, high))));
			};

			const auto columns = get_reach(0, chart_width);
			const auto rows = get_reach(1, chart_height);
			for (auto y = rows.first; y < rows.second; y++)
			{
				for (auto x = columns.first; x < columns.second; x++)
				{
					std::array<float, 3> weights{};
					const auto distance = find_closest_point(corners, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, weights);
					const auto index = static_cast<std::size_t>(y) * chart_width + x;
					if (distance <= 2.0f && distance < distances[index]) // bilinear reach
					{
						distances[index] = distance;
						samples[index] = {chart.x * resolution + x, chart.y * resolution + y, triangle, weights};
					}
				}
			}
		}

		auto count = std::size_t{};
		for (auto i = std::size_t{}; i < samples.size(); i++)
		{
			if (distances[i] <= 2.0f)
			{
				samples[count++] = samples[i];
			}
		}

		samples.resize(count);
		return samples;
	}

	void lightmap_atlas::write_coordinates(std::vector<gfxworld::world_surface>& surfaces) const
	{
		for (auto first = std::size_t{}; first < this->triangles_.size();)
		{
			const auto surface_index = this->triangles_[first].surface;
			auto part = surfaces[surface_index];
			const auto source = std::exchange(part.vertices, {});
			const auto indices = std::exchange(part.indices, {});
			auto is_first = true;
			std::unordered_map<std::uint64_t, unsigned short> remap;
			const auto finish_part = [&]
			{
				if (std::exchange(is_first, false))
				{
					surfaces[surface_index] = part;
				}
				else
				{
					surfaces.emplace_back(part);
				}

				part.vertices.clear();
				part.indices.clear();
				remap.clear();
			};

			std::vector<unsigned int> order;
			for (; first < this->triangles_.size() && this->triangles_[first].surface == surface_index; first++)
			{
				order.emplace_back(static_cast<unsigned int>(first));
			}

			const auto get_page = [&](const unsigned int triangle)
			{
				return this->charts_[this->chart_of_[triangle]].page;
			};

			std::ranges::stable_sort(order, std::less{}, get_page);
			part.lightmap = static_cast<unsigned char>(get_page(order.front()));
			for (const auto triangle : order)
			{
				if (get_page(triangle) != part.lightmap)
				{
					finish_part();
					part.lightmap = static_cast<unsigned char>(get_page(triangle));
				}

				if (part.vertices.size() + 3 > std::numeric_limits<unsigned short>::max())
				{
					finish_part();
				}

				const auto& chart = this->charts_[this->chart_of_[triangle]];
				for (auto corner = 0u; corner < 3; corner++)
				{
					const auto index = indices[this->triangles_[triangle].first_index + corner];
					const auto [itr, is_new] = remap.try_emplace(static_cast<std::uint64_t>(this->chart_of_[triangle]) << 32 | index,
						static_cast<unsigned short>(part.vertices.size()));
					if (is_new)
					{
						auto& vertex = part.vertices.emplace_back(source[index]);
						const auto texel = chart.get_texel(to_vector(vertex.xyz));
						vertex.lmapCoord[0] = texel[0] / static_cast<float>(width);
						vertex.lmapCoord[1] = texel[1] / static_cast<float>(this->height_);
					}

					part.indices.emplace_back(itr->second);
				}
			}

			finish_part();
		}
	}
}
