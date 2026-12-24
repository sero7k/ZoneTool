#include <std_include.hpp>

#include "../../include.hpp"
#include "../material.hpp"
#include "vertex_ranges.hpp"

namespace zonetool::iw7::converter::h1::gfxworld
{
	namespace
	{
		namespace target = zonetool::h1;

		using vertex_range_map = std::unordered_map<unsigned int, vertex_range>;

		vertex_range_map get_vertex_ranges(const std::span<const target::GfxSurface> surfaces)
		{
			vertex_range_map ranges;
			for (const auto& surface : surfaces)
			{
				auto& range = ranges[surface.tris.firstVertex];
				range.surface_count++;
				range.vertex_count = std::max<unsigned int>(range.vertex_count, surface.tris.vertexCount);
			}

			return ranges;
		}

		std::vector<std::string_view> find_joined_materials(const target::GfxWorld* world, const vertex_range_map& ranges)
		{
			std::vector<std::string_view> materials(world->surfaceCount); // empty: keeps its range
			std::unordered_map<std::string_view, unsigned int> uses;
			for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
			{
				const auto& surface = world->dpvs.surfaces[i];
				if (ranges.at(surface.tris.firstVertex).surface_count == 1 && !material::find_world_vert_format(surface.material->name))
				{
					materials[i] = surface.material->name;
					uses[materials[i]]++;
				}
			}

			std::ranges::replace_if(materials, [&](const std::string_view material)
			{
				return !material.empty() && uses[material] == 1;
			}, std::string_view{});
			return materials;
		}

		std::vector<unsigned int> sort_surfaces(const std::span<const target::GfxSurface> surfaces, const std::vector<std::string_view>& materials)
		{
			std::vector<unsigned int> order(surfaces.size());
			std::iota(order.begin(), order.end(), 0u);
			std::ranges::stable_sort(order, {}, [&](const unsigned int surface)
			{
				return std::pair(materials[surface], materials[surface].empty() ? surfaces[surface].tris.firstVertex : 0u);
			});

			return order;
		}

		bool has_all_geometry(const target::GfxWorldDraw& draw, const std::span<const target::GfxSurface> surfaces)
		{
			return std::ranges::all_of(surfaces, [&](const target::GfxSurface& surface)
			{
				const auto& tris = surface.tris;
				return tris.firstVertex + tris.vertexCount <= draw.vertexCount && tris.baseIndex + tris.triCount * 3u <= draw.indexCount;
			});
		}
	}

	void join_vertex_ranges(target::GfxWorld* world, utils::memory::allocator& allocator)
	{
		auto& draw = world->draw;
		const std::span surfaces(world->dpvs.surfaces, world->surfaceCount);
		const auto ranges = get_vertex_ranges(surfaces);
		const auto materials = find_joined_materials(world, ranges);
		const auto joined_count = materials.size() - std::ranges::count(materials, std::string_view{});
		if (!joined_count || !has_all_geometry(draw, surfaces))
		{
			return;
		}

		std::vector<target::GfxWorldVertex> vertices;
		std::vector<unsigned short> indices;
		vertices.reserve(draw.vertexCount);
		indices.reserve(draw.indexCount);

		std::unordered_map<unsigned int, unsigned short> vertex_counts;
		std::optional<unsigned int> source_vertex;
		std::string_view material;
		auto first_vertex = 0u;
		auto vertex_offset = 0u;
		for (const auto surface : sort_surfaces(surfaces, materials))
		{
			auto& tris = surfaces[surface].tris;
			if (source_vertex != tris.firstVertex)
			{
				source_vertex = tris.firstVertex;
				const std::span source(draw.vd.vertices + tris.firstVertex, ranges.at(tris.firstVertex).vertex_count);
				const auto position = static_cast<unsigned int>(vertices.size());
				const auto fits = position + source.size() - first_vertex <= std::numeric_limits<unsigned short>::max();
				if (materials[surface].empty() || materials[surface] != material || !fits)
				{
					first_vertex = position;
				}

				material = materials[surface];
				vertex_offset = position - first_vertex;
				vertices.insert(vertices.end(), source.begin(), source.end());
				vertex_counts[first_vertex] = static_cast<unsigned short>(vertices.size() - first_vertex);
			}

			const std::span source_indices(draw.indices + tris.baseIndex, tris.triCount * 3u);
			tris.firstVertex = first_vertex; // shared, joins draws (0x14059DAA0)
			tris.baseIndex = static_cast<unsigned int>(indices.size());
			std::ranges::transform(source_indices, std::back_inserter(indices), [&](const unsigned short vertex)
			{
				return static_cast<unsigned short>(vertex + vertex_offset);
			});
		}

		for (auto& surface : surfaces)
		{
			surface.tris.vertexCount = vertex_counts[surface.tris.firstVertex];
		}

		draw.vertexCount = static_cast<unsigned int>(vertices.size());
		draw.vd.vertices = allocator.allocate_array<target::GfxWorldVertex>(vertices.size());
		std::ranges::copy(vertices, draw.vd.vertices);
		draw.indexCount = static_cast<unsigned int>(indices.size());
		draw.indices = allocator.allocate_array<unsigned short>(indices.size());
		std::ranges::copy(indices, draw.indices);
		ZONETOOL_INFO("GfxWorld vertex ranges: %zu surfaces join the range of their material, %zu ranges before, %zu now", joined_count, ranges.size(),
			vertex_counts.size());
	}
}
