#include <std_include.hpp>

#include "../../include.hpp"
#include "nav_surface.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	namespace
	{
		template <typename T>
		T read_at(const std::uint8_t* data)
		{
			T value{};
			std::memcpy(&value, data, sizeof(T));
			return value;
		}

		const nav_edge& get_next_edge(const nav_area& area, const std::size_t edge)
		{
			return area.edges[(edge + 1) % area.edges.size()];
		}

		float get_signed_size(const nav_area& area)
		{
			auto size = 0.0f;
			for (auto i = 0ull; i < area.edges.size(); i++)
			{
				const auto& a = area.edges[i].vertex;
				const auto& b = get_next_edge(area, i).vertex;
				size += (a[0] * b[1] - b[0] * a[1]) * 0.5f;
			}

			return size;
		}
	}

	nav_surface::nav_surface(const NavMeshData& navmesh)
	{
		for (auto i = 0; i < navmesh.numNavResources; i++)
		{
			const auto& resource = navmesh.navResources[i];
			if (!resource.pGraphBuffer || resource.bIsVolume)
			{
				continue;
			}

			const auto* data = reinterpret_cast<const std::uint8_t*>(resource.pGraphBuffer);
			const auto* end = data + resource.graphSize;
			data += sizeof(bfx_resource_header);
			while (data + sizeof(bfx_section_header) + sizeof(bfx_graph_header) <= end)
			{
				const auto section = read_at<bfx_section_header>(data);
				data += sizeof(bfx_section_header);
				if (section.type == BFX_SECTION_GRAPH_2D)
				{
					const auto graph = read_at<bfx_graph_header>(data);
					const auto* layer = data + sizeof(bfx_graph_header);
					for (auto j = 0u; j < graph.layer_count; j++)
					{
						this->add_layer(layer);
						layer += read_at<bfx_layer_header>(layer).layer_bytes;
					}
				}

				data += section.size;
			}
		}

		this->find_islands();
	}

	void nav_surface::add_layer(const std::uint8_t* layer)
	{
		const auto header = read_at<bfx_layer_header>(layer);
		std::unordered_map<std::uint64_t, int> indices;
		std::vector<std::pair<int, std::uint64_t>> neighbors;

		auto offset = sizeof(bfx_layer_header);
		const auto end = offset + header.area_bytes;
		while (offset < end)
		{
			const auto source = read_at<bfx_area>(layer + offset);
			indices[offset] = static_cast<int>(this->areas_.size());
			offset += sizeof(bfx_area);

			nav_area area{};
			std::ranges::copy(source.center, area.center.begin());
			const auto edge_count = source.edge_info & 0x7F;
			for (auto i = 0u; i < edge_count; i++)
			{
				const auto edge = read_at<bfx_area_edge>(layer + offset);
				area.edges.push_back({{edge.vertex[0], edge.vertex[1], edge.vertex[2]}, -1});
				neighbors.emplace_back(static_cast<int>(this->areas_.size()), edge.neighbor);
				offset += sizeof(bfx_area_edge);
			}

			const auto size = get_signed_size(area);
			area.size = std::abs(size);
			area.winding = size < 0.0f ? -1.0f : 1.0f;
			this->areas_.push_back(std::move(area));
		}

		auto edge = 0ull;
		for (auto i = 0ull; i < neighbors.size(); i++)
		{
			edge = i && neighbors[i].first == neighbors[i - 1].first ? edge + 1 : 0;
			if (const auto iter = indices.find(neighbors[i].second); iter != indices.end())
			{
				this->areas_[neighbors[i].first].edges[edge].neighbor = iter->second;
			}
		}
	}

	void nav_surface::find_islands()
	{
		std::vector<bool> visited(this->areas_.size());
		for (auto i = 0ull; i < this->areas_.size(); i++)
		{
			if (visited[i])
			{
				continue;
			}

			std::vector queue{static_cast<int>(i)};
			visited[i] = true;
			for (auto next = 0ull; next < queue.size(); next++)
			{
				auto& area = this->areas_[queue[next]];
				area.island = static_cast<int>(i);
				for (const auto& edge : area.edges)
				{
					if (edge.neighbor >= 0 && !visited[edge.neighbor])
					{
						visited[edge.neighbor] = true;
						queue.push_back(edge.neighbor);
					}
				}
			}
		}
	}

	const std::vector<nav_area>& nav_surface::areas() const
	{
		return this->areas_;
	}

	bool nav_surface::contains(const int area, const float x, const float y) const
	{
		const auto& polygon = this->areas_[area];
		for (auto i = 0ull; i < polygon.edges.size(); i++)
		{
			const auto& a = polygon.edges[i].vertex;
			const auto& b = get_next_edge(polygon, i).vertex;
			const auto side = polygon.winding * ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]));
			if (side < -0.01f * std::hypot(b[0] - a[0], b[1] - a[1]))
			{
				return false;
			}
		}

		return true;
	}

	float nav_surface::get_height(const int area, const float x, const float y) const
	{
		const auto& edges = this->areas_[area].edges;
		for (auto i = 1ull; i + 1 < edges.size(); i++)
		{
			const auto& a = edges[0].vertex;
			const auto& b = edges[i].vertex;
			const auto& c = edges[i + 1].vertex;
			const auto size = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1]);
			if (std::abs(size) < 1e-4f)
			{
				continue;
			}

			const auto u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / size;
			const auto v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / size;
			if (u > -0.01f && v > -0.01f && u + v < 1.01f)
			{
				return u * a[2] + v * b[2] + (1.0f - u - v) * c[2];
			}
		}

		return this->areas_[area].center[2];
	}

	surface_point nav_surface::find_point(const vec3& position) const
	{
		surface_point result{position, -1};
		auto nearest = 72.0f;
		for (auto i = 0; i < static_cast<int>(this->areas_.size()); i++)
		{
			if (this->contains(i, position[0], position[1]))
			{
				const auto distance = std::abs(this->get_height(i, position[0], position[1]) - position[2]);
				if (distance < nearest)
				{
					nearest = distance;
					result.area = i;
				}
			}
		}

		return result;
	}

	int nav_surface::find_exit(const nav_area& area, const vec3& from, const vec3& to) const
	{
		const auto x = to[0] - from[0];
		const auto y = to[1] - from[1];
		auto nearest = 1.0f;
		auto neighbor = -1;
		for (auto i = 0ull; i < area.edges.size(); i++)
		{
			const auto& a = area.edges[i].vertex;
			const auto& b = get_next_edge(area, i).vertex;
			const auto edge_x = b[0] - a[0];
			const auto edge_y = b[1] - a[1];
			const auto speed = area.winding * (edge_x * y - edge_y * x);
			if (speed >= 0.0f)
			{
				continue;
			}

			const auto distance = area.winding * (edge_x * (from[1] - a[1]) - edge_y * (from[0] - a[0])) / -speed;
			if (distance < nearest)
			{
				nearest = distance;
				neighbor = area.edges[i].neighbor;
			}
		}

		return neighbor;
	}

	bool nav_surface::can_walk(const surface_point& from, const surface_point& to) const
	{
		auto area = from.area;
		for (auto step = 0; step < 256 && area >= 0; step++)
		{
			if (area == to.area)
			{
				return true;
			}

			area = this->find_exit(this->areas_[area], from.position, to.position);
		}

		return false;
	}
}
