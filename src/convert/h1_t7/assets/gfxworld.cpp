#include <std_include.hpp>
#include "clipmap.hpp"
#include "gfxworld.hpp"
#include "material.hpp"
#include "target_world.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::gfxworld
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::vec3;
		using material::world_list;

		constexpr auto streak_camera_range = 8192.0f;
		constexpr std::uint8_t casts_shadow_flag = 0x1;
		constexpr std::uint16_t static_model_flags = 4; // stock

		struct world_vertex
		{
			std::uint32_t color;
			float tex_coord[2];
			std::uint32_t normal;
			std::uint32_t tangent;
		};

		static_assert(sizeof(world_vertex) == 20);

		struct listed_surface
		{
			std::uint32_t index;
			world_list list;
		};

		struct lost_surfaces
		{
			std::uint32_t hidden;
			std::uint32_t invalid;
		};

		std::uint8_t get_surface_flags(const world_list list) // stock
		{
			switch (list)
			{
			case world_list::decal: return 0x11;
			case world_list::forward: return 0x89;
			case world_list::trans: return 0x41;
			case world_list::water: return 0x3;
			default: return 0x99;
			}
		}

		std::size_t get_list_order(const world_list list)
		{
			switch (list)
			{
			case world_list::decal: return 1;
			case world_list::forward:
			case world_list::water: return 2; // the end of the forward list
			case world_list::trans: return 3;
			default: return 0;
			}
		}

		bool has_holes(const Material* material) // alpha test of the first layer
		{
			return !material->techniqueSet || std::string_view(material->techniqueSet->name).contains("_t0");
		}

		class surface_converter
		{
		public:
			surface_converter(const GfxWorld* source, utils::memory::allocator& allocator) : source_(source), allocator_(allocator)
			{
			}

			std::optional<target::GfxSurface> convert(const std::uint32_t index, const world_list list)
			{
				const auto& draw = this->source_->draw;
				const auto& surface = this->source_->dpvs.surfaces[index];
				const auto& tris = surface.tris;
				if (!tris.triCount || tris.baseIndex + tris.triCount * 3u > draw.indexCount)
				{
					return {};
				}

				const std::span indices(draw.indices + tris.baseIndex, tris.triCount * 3u);
				const auto vertex_count = *std::ranges::max_element(indices) + 1u;
				if (tris.firstVertex + vertex_count > draw.vertexCount || vertex_count > 0xFFFF)
				{
					return {};
				}

				geometry::box bounds;
				auto world_area = 0.0;
				auto uv_area = 0.0;
				const auto* vertices = draw.vd.vertices + tris.firstVertex;
				for (auto i = 0u; i < indices.size(); i += 3)
				{
					std::array<vec3, 3> positions;
					std::array<std::array<float, 2>, 3> uvs;
					for (auto corner = 0u; corner < 3; corner++)
					{
						const auto& vertex = vertices[indices[i + corner]];
						positions[corner] = geometry::to_vec3(vertex.xyz);
						uvs[corner] = {vertex.texCoord[0], vertex.texCoord[1]};
						bounds.include(positions[corner]);
					}

					world_area += geometry::triangle_area(positions[0], positions[1], positions[2]);
					uv_area += geometry::uv_area(uvs[0], uvs[1], uvs[2]);
				}

				target::GfxSurface converted{};
				converted.tris.vertexDataOffset0 = static_cast<int>(tris.firstVertex * sizeof(vec3));
				converted.tris.vertexDataOffset1 = static_cast<int>(tris.firstVertex * sizeof(world_vertex));
				converted.tris.firstVertex = static_cast<int>(tris.firstVertex);
				converted.tris.vertexCount = static_cast<std::uint16_t>(vertex_count);
				converted.tris.triCount = tris.triCount;
				converted.tris.baseIndex = static_cast<int>(tris.baseIndex);
				converted.tris.himipRadiusInvSq = world_area > 0.0 ? static_cast<float>(uv_area / world_area) : 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					converted.tris.mins[axis] = converted.bounds[0][axis] = bounds.min[axis];
					converted.tris.maxs[axis] = converted.bounds[1][axis] = bounds.max[axis];
				}

				converted.material = this->get_material(surface.material);
				converted.flags = get_surface_flags(list);
				converted.decalSort = material::get_decal_sort(surface.material);
				if (list == world_list::opaque && !(surface.laf.fields.flags & GFX_SURFACE_CASTS_SUN_SHADOW))
				{
					converted.flags &= ~casts_shadow_flag;
				}

				return converted;
			}

		private:
			const GfxWorld* source_;
			utils::memory::allocator& allocator_;
			std::unordered_map<const Material*, target::Material*> materials_;

			target::Material* get_material(const Material* source)
			{
				auto& converted = this->materials_[source];
				if (!converted)
				{
					converted = this->allocator_.allocate<target::Material>();
					converted->info.name = this->allocator_.duplicate_string(material::dump_world(source));
				}

				return converted;
			}
		};

		world_list get_list(const GfxWorld* source, const std::uint32_t index)
		{
			const auto* material = source->dpvs.surfaces[index].material;
			return material ? material::get_world_list(material) : world_list::hidden;
		}

		void build_surfaces(const GfxWorld* source, surface_converter& converter, target_world::world_geometry& geometry, lost_surfaces& lost)
		{
			std::vector<listed_surface> listed;
			for (auto i = 0u; i < source->dpvs.staticSurfaceCount; i++)
			{
				listed.push_back({i, get_list(source, i)});
			}

			lost.hidden += static_cast<std::uint32_t>(std::erase_if(listed, [](const listed_surface& surface) { return surface.list == world_list::hidden; }));
			std::ranges::stable_sort(listed, {}, [](const listed_surface& surface) { return std::pair(get_list_order(surface.list), surface.list == world_list::water); });
			for (const auto& [index, list] : listed)
			{
				const auto converted = converter.convert(index, list);
				if (!converted)
				{
					lost.invalid++;
					continue;
				}

				geometry.surfaces.push_back(*converted);
				geometry.are_occluders.push_back(list == world_list::opaque && !has_holes(source->dpvs.surfaces[index].material));
				geometry.bounds.include(geometry::to_vec3(converted->tris.mins));
				geometry.bounds.include(geometry::to_vec3(converted->tris.maxs));
				for (auto order = get_list_order(list); order < geometry.list_end.size(); order++)
				{
					geometry.list_end[order] = static_cast<std::uint32_t>(geometry.surfaces.size());
				}
			}
		}

		void build_brush_models(const GfxWorld* source, surface_converter& converter, target_world::world_geometry& geometry, lost_surfaces& lost)
		{
			for (const auto& model : std::span(source->models, source->modelCount) | std::views::drop(1)) // the entities name them by their index
			{
				auto& converted = geometry.brush_models.emplace_back();
				const auto bounds = geometry::to_box(model.bounds);
				std::ranges::copy(bounds.min, converted.bounds[0]);
				std::ranges::copy(bounds.max, converted.bounds[1]);
				converted.startSurfIndex = static_cast<std::uint32_t>(geometry.brush_surfaces.size());
				for (auto i = 0u; i < model.surfaceCount; i++)
				{
					const auto list = get_list(source, model.startSurfIndex + i);
					const auto surface = list != world_list::hidden ? converter.convert(model.startSurfIndex + i, list) : std::nullopt;
					if (!surface)
					{
						(list == world_list::hidden ? lost.hidden : lost.invalid)++;
						continue;
					}

					geometry.brush_surfaces.push_back(*surface);
					converted.surfaceCount++;
				}
			}
		}

		void build_static_models(const GfxWorld* source, target_world::world_geometry& geometry, utils::memory::allocator& allocator)
		{
			std::unordered_map<const XModel*, target::XModel*> models;
			std::map<std::string, std::uint32_t> missing;
			for (auto i = 0u; i < source->dpvs.smodelCount; i++)
			{
				const auto& instance = source->dpvs.smodelDrawInsts[i];
				const auto [entry, added] = models.try_emplace(instance.model, nullptr);
				if (const auto name = added ? xmodel::dump(instance.model) : std::string{}; !name.empty())
				{
					entry->second = allocator.allocate<target::XModel>();
					entry->second->name = allocator.duplicate_string(name);
				}

				if (!entry->second)
				{
					missing[instance.model->name]++;
					continue;
				}

				const auto bounds = geometry::to_box(source->dpvs.smodelInsts[i].bounds);
				auto& converted = geometry.static_models.emplace_back();
				std::copy_n(instance.placement.origin, 3, converted.placement.origin);
				std::copy_n(&instance.placement.axis[0][0], 9, &converted.placement.axis[0][0]);
				converted.placement.scale = instance.placement.scale;
				for (auto axis = 0; axis < 3; axis++)
				{
					converted.mins[axis] = bounds.min[axis];
					converted.maxs[axis] = bounds.max[axis];
					converted.center[axis] = (bounds.min[axis] + bounds.max[axis]) * 0.5f;
				}

				converted.model = entry->second;
				converted.flags = static_model_flags | (instance.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW ? target::STATIC_MODEL_NO_SHADOW : 0);
				converted.umbraGateId = -1;
				converted.smid = static_cast<std::uint32_t>(geometry.static_models.size() - 1);
				converted.scaledRadius = geometry::length(geometry::subtract(bounds.max, bounds.min)) * 0.5f;
				geometry.bounds.include(bounds);
			}

			for (const auto& [name, count] : missing)
			{
				ZONETOOL_WARNING("gfxworld: %u static models \"%s\" are left out, the model is not converted", count, name.data());
			}

			ZONETOOL_INFO("gfxworld: %zu of %u static models of %zu xmodels", geometry.static_models.size(), source->dpvs.smodelCount, models.size());
		}

		void build_draw(const GfxWorldDraw& source, target::GfxWorldDraw& draw, utils::memory::allocator& allocator)
		{
			auto* positions = allocator.allocate_array<vec3>(source.vertexCount);
			auto* vertices = allocator.allocate_array<world_vertex>(source.vertexCount);
			for (auto i = 0u; i < source.vertexCount; i++)
			{
				const auto& vertex = source.vd.vertices[i];
				positions[i] = geometry::to_vec3(vertex.xyz);
				vertices[i] = {vertex.color.packed, {vertex.texCoord[0], vertex.texCoord[1]}, geometry::convert_normal(vertex.normal), geometry::convert_tangent(vertex.tangent, vertex.binormalSign)};
			}

			draw.vertexCount = source.vertexCount;
			draw.vertexDataSize0 = static_cast<std::uint32_t>(source.vertexCount * sizeof(vec3));
			draw.vd0.data = reinterpret_cast<target::byte*>(positions);
			draw.vertexDataSize1 = static_cast<std::uint32_t>(source.vertexCount * sizeof(world_vertex));
			draw.vd1.data = reinterpret_cast<target::byte*>(vertices);
			draw.indexCount = static_cast<int>(source.indexCount);
			draw.indices = allocator.allocate_array<target::r_index_t>(source.indexCount);
			std::copy_n(source.indices, source.indexCount, draw.indices);
		}

		geometry::box get_view_volume(const GfxWorld* source) // the cells of the play area, MWR has one more for the vista
		{
			std::vector<geometry::box> cells;
			std::ranges::transform(std::span(source->cells, source->dpvsPlanes.cellCount), std::back_inserter(cells), [](const GfxCell& cell) { return geometry::to_box(cell.bounds); });
			if (cells.size() > 1)
			{
				cells.erase(std::ranges::max_element(cells, {}, [](const geometry::box& cell) { return geometry::length(geometry::subtract(cell.max, cell.min)); }));
			}

			geometry::box volume;
			std::ranges::for_each(cells, [&](const geometry::box& cell) { volume.include(cell); });
			for (auto axis = 0; axis < 3; axis++)
			{
				volume.min[axis] -= axis == 2 ? 256.0f : streak_camera_range;
				volume.max[axis] += streak_camera_range;
			}

			return volume;
		}
	}

	void dump(const map_source& map, std::uint32_t)
	{
		const auto* source = map.gfx_world;
		utils::memory::allocator allocator;
		auto* world = allocator.allocate<target::GfxWorld>();
		world->name = allocator.duplicate_string(std::format("maps/mp/{}.d3dbsp", map.name));
		world->baseName = allocator.duplicate_string(map.name);

		target_world::world_geometry geometry{};
		lost_surfaces lost{};
		surface_converter converter(source, allocator);
		build_surfaces(source, converter, geometry, lost);
		build_brush_models(source, converter, geometry, lost);
		build_static_models(source, geometry, allocator);
		build_draw(source->draw, world->draw, allocator);
		target_world::build(geometry, clipmap::free_dynent_count, *world, allocator);
		target_world::build_umbra_tome(geometry, get_view_volume(source), *world, allocator);

		ZONETOOL_INFO("gfxworld \"%s\": %zu surfaces (opaque %u, decal %u, forward %u, trans %u), %zu of %zu brush models, %u vertices, %d indices", world->name, geometry.surfaces.size(),
			geometry.list_end[0], geometry.list_end[1] - geometry.list_end[0], geometry.list_end[2] - geometry.list_end[1], geometry.list_end[3] - geometry.list_end[2],
			geometry.brush_surfaces.size(), geometry.brush_models.size(), world->draw.vertexCount, world->draw.indexCount);
		if (lost.hidden || lost.invalid)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": %u surfaces are hidden, %u are out of bounds", world->name, lost.hidden, lost.invalid);
		}

		write_asset(target::ASSET_TYPE_GFXWORLD, world, world->name);
	}
}
