#include <std_include.hpp>
#include "dynents.hpp"
#include "gfxworld.hpp"
#include "layer_data.hpp"
#include "material.hpp"
#include "sun.hpp"
#include "target_world.hpp"
#include "xmodel.hpp"
#include "world_settings.hpp"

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

		struct hidden_material
		{
			double near_area; // inside the cells of the map
			double area;
			std::uint32_t surface_count;
		};

		struct lost_surfaces
		{
			std::uint32_t hidden;
			std::uint32_t invalid;
			std::map<std::string, hidden_material> materials;
		};

		void add_hidden(const GfxWorld* source, const std::uint32_t index, const geometry::box& cells, lost_surfaces& lost)
		{
			const auto& surface = source->dpvs.surfaces[index];
			auto& entry = lost.materials[surface.material && surface.material->name ? surface.material->name : "none"];
			entry.surface_count++;
			lost.hidden++;
			const auto* vertices = source->draw.vd.vertices + surface.tris.firstVertex;
			const auto* indices = source->draw.indices + surface.tris.baseIndex;
			for (auto i = 0u; i < surface.tris.triCount; i++)
			{
				std::array<vec3, 3> corners;
				std::ranges::transform(std::span(indices + i * 3, 3), corners.begin(), [vertices](const std::uint16_t vertex) { return geometry::to_vec3(vertices[vertex].xyz); });
				const auto area = geometry::triangle_area(corners[0], corners[1], corners[2]);
				const auto is_near = std::ranges::all_of(std::array{0, 1, 2}, [&](const int axis) { return corners[0][axis] >= cells.min[axis] && corners[0][axis] <= cells.max[axis]; });
				entry.area += area;
				entry.near_area += is_near ? area : 0.0;
			}
		}

		void log_hidden(const lost_surfaces& lost)
		{
			std::vector<std::pair<std::string, hidden_material>> sorted(lost.materials.begin(), lost.materials.end());
			std::ranges::stable_sort(sorted, std::ranges::greater(), [](const auto& entry) { return std::pair(entry.second.near_area, entry.second.area); });
			for (const auto& [name, entry] : sorted | std::views::take(40))
			{
				ZONETOOL_WARNING("hidden: %.0f square units in the map, %.0f in all, %u surfaces, material \"%s\"", entry.near_area, entry.area, entry.surface_count, name.data());
			}
		}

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
			const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, material->name + (material->name[0] == ',' ? 1 : 0)));
			const auto* techset = loaded ? loaded->techniqueSet : material->techniqueSet;
			return !techset || std::string_view(techset->name).contains("_t0");
		}

		struct vertex_group // the vertices of one range that one material uses
		{
			std::uint32_t first_vertex;
			std::vector<std::uint16_t> new_index; // plus one, 0 is not used
			std::uint32_t vertex_count;
		};

		class surface_converter
		{
		public:
			surface_converter(const GfxWorld* source, utils::memory::allocator& allocator) : source_(source), allocator_(allocator)
			{
				for (auto i = 0u; i < source->surfaceCount; i++)
				{
					if (this->is_valid(i))
					{
						this->add_used_indices(i);
					}
				}
			}

			std::optional<target::GfxSurface> convert(const std::uint32_t index, const world_list list)
			{
				if (!this->is_valid(index))
				{
					return {};
				}

				const auto& surface = this->source_->dpvs.surfaces[index];
				const auto indices = this->get_indices(index);
				const auto& group = this->get_group(index);
				geometry::box bounds;
				auto world_area = 0.0;
				auto uv_area = 0.0;
				const auto* vertices = this->source_->draw.vd.vertices + surface.tris.firstVertex;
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
				converted.tris.vertexDataOffset0 = static_cast<int>(group.first_vertex * sizeof(vec3));
				converted.tris.vertexDataOffset1 = static_cast<int>(group.first_vertex * sizeof(world_vertex));
				converted.tris.firstVertex = static_cast<int>(group.first_vertex);
				converted.tris.vertexCount = static_cast<std::uint16_t>(group.vertex_count);
				converted.tris.triCount = surface.tris.triCount;
				converted.tris.baseIndex = static_cast<int>(this->indices_.size());
				converted.tris.himipRadiusInvSq = world_area > 0.0 ? static_cast<float>(uv_area / world_area) : 0.0f;
				std::ranges::transform(indices, std::back_inserter(this->indices_), [&](const std::uint16_t vertex) { return static_cast<std::uint16_t>(group.new_index[vertex] - 1); });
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

			void write(target::GfxWorldDraw& draw)
			{
				draw.vertexCount = static_cast<std::uint32_t>(this->positions_.size());
				draw.vertexDataSize0 = static_cast<std::uint32_t>(this->positions_.size() * sizeof(vec3));
				draw.vd0.data = reinterpret_cast<target::byte*>(geometry::copy_array(this->positions_, this->allocator_));
				draw.vertexDataSize1 = static_cast<std::uint32_t>(this->vertices_.size() * sizeof(world_vertex));
				draw.vd1.data = reinterpret_cast<target::byte*>(geometry::copy_array(this->vertices_, this->allocator_));
				draw.indexCount = static_cast<int>(this->indices_.size());
				draw.indices = geometry::copy_array(this->indices_, this->allocator_);
			}

		private:
			using group_key = std::tuple<std::uint32_t, std::uint32_t, const Material*>; // first vertex, layer data, material

			const GfxWorld* source_;
			utils::memory::allocator& allocator_;
			std::unordered_map<const Material*, target::Material*> materials_;
			std::map<group_key, std::set<std::uint16_t>> used_indices_;
			std::map<group_key, vertex_group> groups_;
			std::vector<vec3> positions_;
			std::vector<world_vertex> vertices_;
			std::vector<std::uint16_t> indices_;

			group_key get_key(const std::uint32_t index) const
			{
				const auto& surface = this->source_->dpvs.surfaces[index];
				return {surface.tris.firstVertex, surface.tris.vertexLayerData, surface.material};
			}

			std::span<const std::uint16_t> get_indices(const std::uint32_t index) const
			{
				const auto& tris = this->source_->dpvs.surfaces[index].tris;
				return {this->source_->draw.indices + tris.baseIndex, tris.triCount * 3u};
			}

			bool is_valid(const std::uint32_t index) const
			{
				const auto& draw = this->source_->draw;
				const auto& surface = this->source_->dpvs.surfaces[index];
				return surface.material && surface.tris.triCount && surface.tris.baseIndex + surface.tris.triCount * 3u <= draw.indexCount
					&& surface.tris.firstVertex + *std::ranges::max_element(this->get_indices(index)) < draw.vertexCount;
			}

			void add_used_indices(const std::uint32_t index)
			{
				const auto indices = this->get_indices(index);
				this->used_indices_[this->get_key(index)].insert(indices.begin(), indices.end());
			}

			std::optional<std::uint32_t> add_layer_data(const group_key& key, const std::set<std::uint16_t>& used) const // number of the first vertex in the layer picture
			{
				const auto& [first_vertex, layer_offset, material] = key;
				const auto& draw = this->source_->draw;
				const auto stride = layer_data::get_stride(material);
				if (!stride || layer_offset + (*used.rbegin() + 1ull) * stride > draw.vertexLayerDataSize)
				{
					return {};
				}

				std::vector<std::uint8_t> bytes;
				std::vector<std::array<float, 2>> uvs;
				for (const auto vertex : used)
				{
					const auto* data = draw.vld.data + layer_offset + vertex * static_cast<std::size_t>(stride);
					const auto& uv = draw.vd.vertices[first_vertex + vertex].texCoord;
					bytes.insert(bytes.end(), data, data + stride);
					uvs.push_back({uv[0], uv[1]});
				}

				return layer_data::add(material, bytes, uvs);
			}

			const vertex_group& get_group(const std::uint32_t index)
			{
				const auto key = this->get_key(index);
				const auto [entry, added] = this->groups_.try_emplace(key);
				auto& group = entry->second;
				if (!added)
				{
					return group;
				}

				const auto& used = this->used_indices_.at(key);
				const auto first_layer_vertex = this->add_layer_data(key, used);
				group.first_vertex = static_cast<std::uint32_t>(this->positions_.size());
				group.new_index.resize(*used.rbegin() + 1ull);
				for (const auto vertex : used)
				{
					const auto& source = this->source_->draw.vd.vertices[std::get<0>(key) + vertex];
					auto& converted = this->vertices_.emplace_back();
					converted.color = source.color.packed;
					converted.tex_coord[0] = first_layer_vertex ? static_cast<float>(*first_layer_vertex + group.vertex_count) : source.texCoord[0];
					converted.tex_coord[1] = first_layer_vertex ? 0.0f : source.texCoord[1];
					converted.normal = geometry::convert_normal(source.normal);
					converted.tangent = geometry::convert_tangent(source.tangent, source.binormalSign);
					this->positions_.push_back(geometry::to_vec3(source.xyz));
					group.new_index[vertex] = static_cast<std::uint16_t>(++group.vertex_count);
				}

				return group;
			}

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

			const auto cells = get_view_volume(source);
			std::erase_if(listed, [&](const listed_surface& surface)
			{
				if (surface.list == world_list::hidden)
				{
					add_hidden(source, surface.index, cells, lost);
				}

				return surface.list == world_list::hidden;
			});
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
				geometry.albedos.push_back(list == world_list::opaque ? material::get_mean_albedo(source->dpvs.surfaces[index].material) : 0.0f);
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
	}

	void dump(const map_source& map, const std::uint32_t light_count)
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
		converter.write(world->draw);
		target_world::build(geometry, dynents::count(map.clip_map), *world, allocator);
		sun::build(map, geometry, light_count, *world, allocator);
		world_settings::build(map, *world, allocator);
		target_world::build_umbra_tome(geometry, get_view_volume(source), *world, allocator);

		ZONETOOL_INFO("gfxworld \"%s\": %zu surfaces (opaque %u, decal %u, forward %u, trans %u), %zu surfaces of %zu brush models, %u vertices, %d indices", world->name, geometry.surfaces.size(),
			geometry.list_end[0], geometry.list_end[1] - geometry.list_end[0], geometry.list_end[2] - geometry.list_end[1], geometry.list_end[3] - geometry.list_end[2],
			geometry.brush_surfaces.size(), geometry.brush_models.size(), world->draw.vertexCount, world->draw.indexCount);
		if (lost.hidden || lost.invalid)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": %u surfaces are hidden, %u are out of bounds", world->name, lost.hidden, lost.invalid);
			log_hidden(lost);
		}

		write_asset(target::ASSET_TYPE_GFXWORLD, world, world->name);
	}
}
