#include <std_include.hpp>
#include "surfaces.hpp"
#include "../material.hpp"

#include <t7_iw7/assets/material_texture.hpp>
#include <t7_iw7/assets/volume_decals.hpp>
#include <t7_iw7/assets/world_material.hpp>
#include <t7_iw7/assets/world_material_bake.hpp>
#include <t7_iw7/map_entities.hpp>

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		namespace bake = zonetool::t7::converter::iw7::world_material::bake;
		namespace volume_decals = zonetool::t7::converter::iw7::volume_decals;
		namespace world_material = zonetool::t7::converter::iw7::world_material;

		constexpr auto decal_cell_size = 1024.0f;

		void unpack_unit_vector(const std::uint32_t packed, float* out)
		{
			auto length = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				out[axis] = (static_cast<float>((packed >> (axis * 10)) & 0x3FF) - 512.0f) / 511.0f;
				length += out[axis] * out[axis];
			}

			length = std::sqrt(length);
			for (auto axis = 0; axis < 3 && length > 0.0f; axis++)
			{
				out[axis] /= length;
			}
		}

		target::GfxWorldVertex convert_vertex(const world_vertex_position& position, const world_vertex_attributes& attributes)
		{
			float normal[3], tangent[3];
			unpack_unit_vector(attributes.normal, normal);
			unpack_unit_vector(attributes.tangent, tangent);
			auto vertex = make_vertex(position.xyz, attributes.uv, normal, tangent, (attributes.tangent >> 30) > 1 ? 1.0f : -1.0f);
			std::memcpy(vertex.color.array, attributes.color, sizeof(attributes.color));
			return vertex;
		}

		void convert_geometry(const GfxWorld* world, const srfTriangles_t& tris, world_surface& surface)
		{
			const auto* positions = reinterpret_cast<const world_vertex_position*>(world->draw.vd0.data + tris.vertexDataOffset0);
			const auto* attributes = reinterpret_cast<const world_vertex_attributes*>(world->draw.vd1.data + tris.vertexDataOffset1);
			const auto first_vertex = static_cast<unsigned int>(tris.vertexDataOffset0) / static_cast<unsigned int>(sizeof(world_vertex_position));
			std::unordered_map<unsigned short, unsigned short> new_index;
			surface.indices.reserve(tris.triCount * 3u);
			for (const auto index : std::span(world->draw.indices + tris.baseIndex, tris.triCount * 3u))
			{
				if (first_vertex + index >= world->draw.vertexCount)
				{
					ZONETOOL_FATAL("GfxWorld \"%s\": a surface of \"%s\" reads vertex %u of %u", world->name, surface.material.data(), first_vertex + index,
						world->draw.vertexCount);
				}

				const auto [entry, added] = new_index.try_emplace(index, static_cast<unsigned short>(surface.vertices.size()));
				if (added)
				{
					surface.vertices.emplace_back(convert_vertex(positions[index], attributes[index]));
				}

				surface.indices.emplace_back(entry->second);
			}
		}

		// BO3 draws the brush model of a wave_water volume without an entity of the game.
		std::map<int, std::array<float, 3>> find_water_models(const map_source& source)
		{
			std::map<int, std::array<float, 3>> result;
			if (!source.map_ents || !source.map_ents->entityString)
			{
				return result;
			}

			for (const auto& entity : iw7::map_entities::parse(source.map_ents->entityString))
			{
				const auto* model = entity.get("model");
				if (!entity.is("classname", "wave_water") || !model || !model->starts_with('*'))
				{
					continue;
				}

				auto& origin = result[std::atoi(model->data() + 1)];
				if (const auto* text = entity.get("origin"))
				{
					std::sscanf(text->data(), "%f %f %f", &origin[0], &origin[1], &origin[2]);
				}
			}

			return result;
		}

		void move_to_world(world_surface& surface, const std::array<float, 3>& origin)
		{
			surface.brush_model = 0;
			for (auto& vertex : surface.vertices)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					vertex.xyz[axis] += origin[axis];
				}
			}
		}

		std::string_view get_base_name(const std::string_view name)
		{
			return name.substr(name.find('/') + 1);
		}

		void add_decal(world_surface& surface, const volume_decals::projected& decal)
		{
			const auto first = static_cast<unsigned short>(surface.vertices.size());
			for (const auto& source : decal.verts)
			{
				auto vertex = make_vertex(source.xyz, source.uv, decal.normal, decal.tangent, decal.binormal_sign);
				vertex.color.array[3] = source.alpha;
				surface.vertices.emplace_back(vertex);
			}

			for (const auto index : decal.indices)
			{
				surface.indices.emplace_back(static_cast<unsigned short>(first + index));
			}
		}

		float get_uv_density(const world_surface& surface) // BO3 himipRadiusInvSq (sub_141D11A00)
		{
			auto world_area = 0.0;
			auto uv_area = 0.0;
			for (std::size_t i = 0; i + 2 < surface.indices.size(); i += 3)
			{
				const auto& a = surface.vertices[surface.indices[i]];
				const auto& b = surface.vertices[surface.indices[i + 1]];
				const auto& c = surface.vertices[surface.indices[i + 2]];
				double u[3];
				double v[3];
				for (auto axis = 0; axis < 3; axis++)
				{
					u[axis] = b.xyz[axis] - a.xyz[axis];
					v[axis] = c.xyz[axis] - a.xyz[axis];
				}

				world_area += std::hypot(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]);
				uv_area += std::abs(static_cast<double>(b.texCoord[0] - a.texCoord[0]) * (c.texCoord[1] - a.texCoord[1])
					- static_cast<double>(b.texCoord[1] - a.texCoord[1]) * (c.texCoord[0] - a.texCoord[0]));
			}

			return world_area > 0.0 ? static_cast<float>(std::sqrt(uv_area / world_area)) : 0.0f;
		}

		unsigned int get_streamed_size(const Material* material) // smallest streamed texture
		{
			constexpr auto min_streamed_size = 512u;
			auto result = std::numeric_limits<unsigned int>::max();
			for (auto i = 0; material && i < material->textureCount; i++)
			{
				const auto* image = material->textureTable[i].image;
				const auto size = image ? static_cast<unsigned int>(std::max(image->width, image->height)) : 0u;
				if (size >= min_streamed_size)
				{
					result = std::min(result, size);
				}
			}

			return result == std::numeric_limits<unsigned int>::max() ? min_streamed_size : result;
		}

		box get_box(const world_surface& surface)
		{
			const auto bounds = get_bounds(surface);
			box result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result.mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
				result.maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];
			}

			return result;
		}

		box unite(const box& a, const box& b)
		{
			box result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result.mins[axis] = std::min(a.mins[axis], b.mins[axis]);
				result.maxs[axis] = std::max(a.maxs[axis], b.maxs[axis]);
			}

			return result;
		}

		float get_size(const box& bounds)
		{
			return std::max({bounds.maxs[0] - bounds.mins[0], bounds.maxs[1] - bounds.mins[1], bounds.maxs[2] - bounds.mins[2]});
		}

		bool intersects(const box& a, const box& b)
		{
			return a.mins[0] <= b.maxs[0] && b.mins[0] <= a.maxs[0] && a.mins[1] <= b.maxs[1] && b.mins[1] <= a.maxs[1] && a.mins[2] <= b.maxs[2] && b.mins[2] <= a.maxs[2];
		}
	}

	bool casts_shadow(const Material* material)
	{
		return (material->info.gameFlags & MATERIAL_GAMEFLAG_CASTS_SHADOW) && !bake::shadow_discarded(material);
	}

	void add_surfaces(world_build& build)
	{
		const auto* world = build.source.gfx_world;
		const auto waters = find_water_models(build.source);
		auto water_surfaces = 0u;
		auto lost_surfaces = 0u;
		for (auto model = 0; model < world->modelCount; model++)
		{
			const auto& brush = world->models[model];
			for (auto i = 0u; i < brush.surfaceCount; i++)
			{
				const auto index = brush.startSurfIndex + i;
				if (index >= static_cast<unsigned int>(world->surfaceCount))
				{
					ZONETOOL_FATAL("GfxWorld \"%s\": brush model %d has surface %u of %d", world->name, model, index, world->surfaceCount);
				}

				const auto& source = world->dpvs.surfaces[index];
				if (!source.material || !source.tris.triCount)
				{
					lost_surfaces += source.tris.triCount ? 1u : 0u;
					continue;
				}

				world_surface surface{};
				surface.material = source.material->name;
				surface.source_material = source.material;
				surface.source_surface = index;
				surface.brush_model = static_cast<unsigned int>(model);
				surface.decal_layer = source.decalSort;
				surface.casts_sun_shadow = (source.flags & SURFACE_CASTS_SHADOW) && casts_shadow(source.material);
				convert_geometry(world, source.tris, surface);
				if (const auto water = waters.find(model); water != waters.end())
				{
					move_to_world(surface, water->second);
					water_surfaces++;
				}
				build.surfaces.emplace_back(std::move(surface));
			}
		}

		if (lost_surfaces)
		{
			ZONETOOL_WARNING("GfxWorld \"%s\": %u surfaces have no material and are left out", world->name, lost_surfaces);
		}

		if (!waters.empty())
		{
			ZONETOOL_INFO("GfxWorld: %u surfaces of %zu water volumes", water_surfaces, waters.size());
		}
	}

	void add_volume_decals(world_build& build)
	{
		const auto* world = build.source.gfx_world;
		std::map<std::string_view, const Material*> materials;
		for (const auto& decal : std::span(world->volumeDecals, world->volumeDecalCount))
		{
			if (decal.material)
			{
				materials.emplace(get_base_name(decal.material->name), decal.material);
			}
		}

		volume_decals::prepare(world);
		std::map<std::tuple<std::string, std::uint8_t, int, int, int>, world_surface> surfaces; // near decals of one material and layer share a surface
		const auto finish = [&](world_surface& surface)
		{
			if (!surface.indices.empty())
			{
				build.surfaces.emplace_back(std::exchange(surface, {}));
			}
		};

		for (const auto& decal : volume_decals::build(world))
		{
			const auto* material = materials.at(get_base_name(decal.material->name));
			const auto get_cell = [&](const int axis) { return static_cast<int>(std::floor(decal.origin[axis] / decal_cell_size)); };
			auto& surface = surfaces[{material->name, decal.sort, get_cell(0), get_cell(1), get_cell(2)}];
			constexpr std::size_t limit = std::numeric_limits<unsigned short>::max();
			if (surface.vertices.size() + decal.verts.size() > limit || surface.indices.size() + decal.indices.size() > limit * 3)
			{
				finish(surface);
			}

			surface.material = material->name;
			surface.source_material = material;
			surface.decal_layer = decal.sort;
			surface.is_projected = true;
			add_decal(surface, decal);
		}

		for (auto& surface : surfaces | std::views::values)
		{
			finish(surface);
		}
	}

	target::Bounds get_bounds(const world_surface& surface)
	{
		target::Bounds result{};
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto [min, max] = std::ranges::minmax(surface.vertices | std::views::transform([&](const target::GfxWorldVertex& vertex) { return vertex.xyz[axis]; }));
			result.midPoint[axis] = (min + max) * 0.5f;
			result.halfSize[axis] = (max - min) * 0.5f;
		}

		return result;
	}

	target::GfxSurfaceBounds get_surface_bounds(const world_surface& surface)
	{
		target::GfxSurfaceBounds result{};
		result.bounds = get_bounds(surface);
		auto radius = 0.0f;
		for (const auto& vertex : surface.vertices)
		{
			radius = std::max(radius, std::hypot(vertex.xyz[0] - result.bounds.midPoint[0], vertex.xyz[1] - result.bounds.midPoint[1],
				vertex.xyz[2] - result.bounds.midPoint[2]));
		}

		result.mipRadius = static_cast<unsigned short>(std::min(std::ceil(radius), 65535.0f));
		constexpr auto high_mip_texels = 1024.0f / 1.625f; // every stock map
		const auto inv_high_mip_radius = get_uv_density(surface) * static_cast<float>(get_streamed_size(surface.source_material)) / high_mip_texels;
		result.invHighMipRadius[0] = static_cast<unsigned char>(std::min(std::round(inv_high_mip_radius * 16384.0f), 255.0f)); // one per layer (0x1402C95F0)
		return result;
	}

	float get_max_edge_length(const world_surface& surface)
	{
		auto result = 0.0f;
		for (auto i = 0u; i < surface.indices.size(); i++)
		{
			const auto next = i % 3 == 2 ? i - 2 : i + 1;
			const auto& a = surface.vertices[surface.indices[i]].xyz;
			const auto& b = surface.vertices[surface.indices[next]].xyz;
			result = std::max(result, std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]));
		}

		return result;
	}

	world_surface copy_triangles(const world_surface& surface, const std::vector<unsigned int>& triangles)
	{
		auto result = surface;
		result.vertices.clear();
		result.indices.clear();
		std::unordered_map<unsigned short, unsigned short> new_index;
		for (const auto triangle : triangles)
		{
			for (auto corner = 0u; corner < 3; corner++)
			{
				const auto index = surface.indices[triangle * 3 + corner];
				const auto [entry, is_new] = new_index.try_emplace(index, static_cast<unsigned short>(result.vertices.size()));
				if (is_new)
				{
					result.vertices.push_back(surface.vertices[index]);
				}

				result.indices.push_back(entry->second);
			}
		}

		return result;
	}

	void split_large_surfaces(world_build& build)
	{
		constexpr std::size_t limit = std::numeric_limits<unsigned short>::max();
		auto added = 0u;
		for (std::size_t i = 0; i < build.surfaces.size(); i++)
		{
			while (build.surfaces[i].indices.size() / 3 > limit)
			{
				const auto surface = std::move(build.surfaces[i]);
				const auto bounds = get_bounds(surface);
				const auto axis = std::ranges::max_element(bounds.halfSize) - std::begin(bounds.halfSize);
				const auto get_center = [&](const unsigned int triangle)
				{
					const auto* corners = &surface.indices[triangle * 3];
					return surface.vertices[corners[0]].xyz[axis] + surface.vertices[corners[1]].xyz[axis] + surface.vertices[corners[2]].xyz[axis];
				};

				std::vector<unsigned int> triangles(surface.indices.size() / 3);
				std::iota(triangles.begin(), triangles.end(), 0u);
				std::ranges::stable_sort(triangles, {}, get_center);
				const auto middle = triangles.begin() + static_cast<std::ptrdiff_t>(triangles.size() / 2);
				std::sort(triangles.begin(), middle);
				std::sort(middle, triangles.end());
				build.surfaces[i] = copy_triangles(surface, {triangles.begin(), middle});
				build.surfaces.push_back(copy_triangles(surface, {middle, triangles.end()}));
				added++;
			}
		}

		if (added)
		{
			ZONETOOL_INFO("GfxWorld: %u surfaces added by the triangle limit of H1", added);
		}
	}

	void merge_surfaces(world_build& build)
	{
		constexpr std::size_t limit = std::numeric_limits<unsigned short>::max();
		constexpr auto max_size = 1024.0f;
		using cell = std::array<int, 3>;
		using surface_key = std::tuple<std::string, const Material*, std::uint8_t, bool, bool, bool, unsigned char, unsigned char, bool, std::vector<std::uint16_t>, cell>;
		std::map<surface_key, std::vector<std::size_t>> targets;
		std::map<std::pair<std::string, unsigned char>, std::vector<std::size_t>> draws; // in draw order
		std::vector<world_surface> result;
		std::vector<box> boxes;
		result.reserve(build.surfaces.size());
		for (auto& surface : build.surfaces)
		{
			const auto bounds = get_box(surface);
			auto& drawn = draws[{surface.material, surface.reflection_probe}];
			const auto can_join = !surface.brush_model && !surface.is_sky && get_size(bounds) <= max_size;
			std::vector<std::size_t>* candidates = nullptr;
			if (can_join)
			{
				auto lights = surface.lights;
				std::ranges::sort(lights);
				cell position{};
				for (auto axis = 0; axis < 3; axis++)
				{
					position[axis] = static_cast<int>(std::floor((bounds.mins[axis] + bounds.maxs[axis]) * 0.5f / max_size));
				}

				candidates = &targets[{surface.material, surface.source_material, surface.decal_layer, surface.is_projected, surface.casts_sun_shadow,
					surface.transmits_light, surface.lightmap, surface.reflection_probe, surface.sees_sun, std::move(lights), position}];
				const auto is_ordered = !surface.source_material || !world_material::receives_decals(surface.source_material);
				const auto entry = std::ranges::find_if(*candidates, [&](const std::size_t index)
				{
					const auto& merged = result[index];
					return merged.vertices.size() + surface.vertices.size() <= limit && (merged.indices.size() + surface.indices.size()) / 3 <= limit
						&& get_size(unite(boxes[index], bounds)) <= max_size && (!is_ordered || std::ranges::none_of(drawn, [&](const std::size_t other)
						{
							return other > index && intersects(boxes[other], bounds);
						}));
				});

				if (entry != candidates->end())
				{
					auto& merged = result[*entry];
					const auto offset = merged.vertices.size();
					merged.vertices.insert(merged.vertices.end(), surface.vertices.begin(), surface.vertices.end());
					std::ranges::transform(surface.indices, std::back_inserter(merged.indices), [&](const unsigned short index)
					{
						return static_cast<unsigned short>(index + offset);
					});
					boxes[*entry] = unite(boxes[*entry], bounds);
					continue;
				}

				candidates->push_back(result.size());
			}

			drawn.push_back(result.size());
			boxes.push_back(bounds);
			result.push_back(std::move(surface));
		}

		ZONETOOL_INFO("GfxWorld: %zu surfaces, %zu after the merge", build.surfaces.size(), result.size()); // H1 draws 16384 each frame (0x1405F89C0)
		build.surfaces = std::move(result);
	}
}
