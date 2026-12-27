#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfxworld.hpp"
#include "../map_data/vector3.hpp"
#include "../xmodel.hpp"
#include "../xsurface.hpp"
#include "world_models.hpp"

#include <ranges>

namespace zonetool::iw7::converter::h1::gfxworld
{
	namespace
	{
		using map_data::box;
		using map_data::vector3;
		using static_model_map = std::vector<std::optional<unsigned short>>; // no value: a world model

		template <typename T>
		T* copy_array(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			if (values.empty())
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		template <typename T>
		T* insert_array(const T* source, const unsigned int count, const unsigned int position, const std::vector<T>& added, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(count + added.size());
			std::copy_n(source, position, result);
			std::ranges::copy(added, result + position);
			std::copy_n(source + position, count - position, result + position + added.size());
			return result;
		}

		bool has_native_techset(const Material* material)
		{
			return xmodel::find_native_techset(material) != nullptr;
		}

		bool is_drawn_in_view(const Material* material)
		{
			return xmodel::find_material(material)->cameraRegion != CAMERA_REGION_NONE_2;
		}

		bool has_own_shadow_technique(const Material* material)
		{
			return xmodel::find_material(material)->info.gameFlags & MTL_GAMEFLAG_CASTS_SHADOW;
		}

		bool is_loaded(const XModel* model)
		{
			const auto& lod = model->lodInfo[0];
			return model->numLods && model->materialHandles && lod.numsurfs && lod.modelSurfs && lod.modelSurfs->surfs && lod.numsurfs <= lod.modelSurfs->numsurfs;
		}

		std::span<const XSurface> get_surfaces(const XModel* model)
		{
			return {model->lodInfo[0].modelSurfs->surfs, model->lodInfo[0].numsurfs};
		}

		std::span<Material* const> get_materials(const XModel* model)
		{
			return {model->materialHandles + model->lodInfo[0].surfIndex, model->lodInfo[0].numsurfs};
		}

		bool is_far_model(const GfxStaticModelDrawInst& inst, const XModel* model)
		{
			const auto lod_distance = model->lodInfo[0].dist * inst.placement.scale * get_lod_scale(inst.flags);
			return !inst.cullDist && lod_distance >= 1500.0f; // fills the H1 view lists (0x1405A60B0)
		}

		bool can_join_world(const GfxWorld* world, const GfxStaticModelDrawInst& inst, const XModel* model)
		{
			if ((inst.flags & STATIC_MODEL_FLAG_ALLOW_FXMARK) || model->numReactiveMotionParts || !is_loaded(model) || !is_far_model(inst, model))
			{
				return false;
			}

			const auto materials = get_materials(model);
			if (!std::ranges::all_of(materials, has_native_techset))
			{
				return false;
			}

			if (std::ranges::none_of(materials, is_drawn_in_view))
			{
				return std::ranges::any_of(materials, has_own_shadow_technique); // fills the H1 shadow lists (0x1405A8A70)
			}

			return inst.probeCount && inst.firstProbe + inst.probeCount <= world->lightGrid.probeData.gpuVisibleProbesCount;
		}

		std::vector<world_model> find_world_models(const GfxWorld* world)
		{
			const std::span instances(world->dpvs.smodelDrawInsts, world->dpvs.smodelCount);
			std::unordered_map<std::string_view, unsigned int> uses;
			for (const auto& inst : instances)
			{
				if (inst.model)
				{
					uses[inst.model->name]++;
				}
			}

			const auto dynamic_models = xmodel::get_dynamic_models();
			std::vector<world_model> models;
			for (auto i = 0u; i < instances.size(); i++)
			{
				if (!instances[i].model || uses[instances[i].model->name] != 1 || dynamic_models.contains(instances[i].model->name))
				{
					continue;
				}

				const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, instances[i].model->name));
				if (model && can_join_world(world, instances[i], model))
				{
					models.push_back({i, 0, model});
				}
			}

			const auto single_models = std::ranges::count(uses | std::views::values, 1u);
			ZONETOOL_INFO("GfxWorld static models: %zu of %zu models with one instance become world surfaces, %zu models have dynamic users", models.size(),
				static_cast<std::size_t>(single_models), dynamic_models.size());
			return models;
		}

		std::optional<unsigned char> find_free_transient_zone(const GfxWorld* world)
		{
			for (auto i = 0u; i < std::size(world->draw.transientZones); i++)
			{
				if (!world->draw.transientZones[i])
				{
					return static_cast<unsigned char>(i);
				}
			}

			return {};
		}

		const GfxWorldTransientZone* find_tree_zone(const GfxWorld* world)
		{
			if (world->dpvsPlanes.cellCount != 1 || !world->cellTransientInfos || world->cellTransientInfos->transientZone >= std::size(world->draw.transientZones))
			{
				return nullptr;
			}

			const auto* zone = world->draw.transientZones[world->cellTransientInfos->transientZone];
			return zone && world->cellTransientInfos->aabbTreeIndex < zone->cellCount ? zone : nullptr;
		}

		vector3 rotate(const GfxPackedPlacement& placement, const vector3& value)
		{
			return map_data::to_vector(placement.axis[0]) * value.x + map_data::to_vector(placement.axis[1]) * value.y + map_data::to_vector(placement.axis[2]) * value.z;
		}

		bool is_rotated(const GfxPackedPlacement& placement)
		{
			for (auto row = 0; row < 3; row++)
			{
				for (auto column = 0; column < 3; column++)
				{
					if (placement.axis[row][column] != (row == column ? 1.0f : 0.0f))
					{
						return true;
					}
				}
			}

			return false;
		}

		std::uint32_t rotate_unit_vector(const GfxPackedPlacement& placement, const std::uint32_t packed)
		{
			const auto unpack = [&](const unsigned int component)
			{
				return static_cast<float>((packed >> (component * 10)) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
			};

			const auto direction = map_data::normalize(rotate(placement, {unpack(0), unpack(1), unpack(2)}));
			float values[3]{direction.x, direction.y, direction.z};
			return (packed & 0xC0000000) | (PackedVec::Vec3PackUnitVec_H1(values) & 0x3FFFFFFF);
		}

		vector3 fold_octahedron(const vector3& value)
		{
			return value.z < 0.0f ? vector3{std::copysign(1.0f - std::abs(value.y), value.x), std::copysign(1.0f - std::abs(value.x), value.y), value.z} : value;
		}

		std::uint32_t rotate_self_visibility(const GfxPackedPlacement& placement, const std::uint32_t packed)
		{
			const auto unpack = [&](const unsigned int shift)
			{
				return static_cast<float>((packed >> shift) & 511) / 511.0f * 2.0f - 1.0f;
			};

			const auto pack = [](const float value)
			{
				return static_cast<std::uint32_t>(std::lround((std::clamp(value, -1.0f, 1.0f) * 0.5f + 0.5f) * 511.0f));
			};

			const auto x = unpack(0);
			const auto y = unpack(9);
			const auto direction = rotate(placement, fold_octahedron({x, y, 1.0f - std::abs(x) - std::abs(y)}));
			const auto encoded = fold_octahedron(direction * (1.0f / (std::abs(direction.x) + std::abs(direction.y) + std::abs(direction.z))));
			return (packed & 0xFFFC0000) | pack(encoded.x) | (pack(encoded.y) << 9);
		}

		void convert_vertices(const XSurface& surface, const GfxStaticModelDrawInst& inst, const bool reads_probe_tuple, GfxWorldVertex* vertices)
		{
			const auto& placement = inst.placement;
			const auto rotated = is_rotated(placement);
			for (auto i = 0; i < surface.vertCount; i++)
			{
				const auto& source = surface.verts0.packedVerts0[i];
				auto& vertex = vertices[i];
				const auto position = map_data::to_vector(placement.origin) + rotate(placement, map_data::to_vector(source.xyz)) * placement.scale;
				vertex.xyz[0] = position.x;
				vertex.xyz[1] = position.y;
				vertex.xyz[2] = position.z;

				const auto self_visibility = rotated ? rotate_self_visibility(placement, source.selfVisibility.packed) : source.selfVisibility.packed;
				std::memcpy(&vertex.binormalSign, &self_visibility, sizeof(self_visibility));
				vertex.color = source.color;
				vertex.texCoord[0] = half_float::half_to_float(static_cast<std::uint16_t>(source.texCoord.packed));
				vertex.texCoord[1] = half_float::half_to_float(static_cast<std::uint16_t>(source.texCoord.packed >> 16));
				vertex.lmapCoord[0] = static_cast<float>(reads_probe_tuple ? xsurface::add_vertex_probe_tuple(surface, i) : inst.probeCount);
				vertex.lmapCoord[1] = static_cast<float>(inst.firstProbe);
				vertex.normal.packed = rotated ? rotate_unit_vector(placement, source.normal.packed) : source.normal.packed;
				vertex.tangent.packed = rotated ? rotate_unit_vector(placement, source.tangent.packed) : source.tangent.packed;
			}
		}

		GfxSurfaceBounds make_bounds(const std::span<const GfxWorldVertex> vertices, const float inv_high_mip_radius)
		{
			box bounds;
			for (const auto& vertex : vertices)
			{
				bounds.add(map_data::to_vector(vertex.xyz));
			}

			const auto center = bounds.center();
			const auto half_size = bounds.half_size();
			auto radius = 0.0f;
			for (const auto& vertex : vertices)
			{
				radius = std::max(radius, map_data::length(map_data::to_vector(vertex.xyz) - center));
			}

			GfxSurfaceBounds result{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				result.bounds.midPoint[axis] = map_data::get_axis(center, axis);
				result.bounds.halfSize[axis] = map_data::get_axis(half_size, axis);
			}

			result.mipRadius = static_cast<unsigned short>(std::min(std::ceil(radius), 65535.0f));
			std::ranges::fill(result.invHighMipRadius, static_cast<unsigned char>(std::clamp(std::round(inv_high_mip_radius * 16384.0f), 0.0f, 255.0f))); // 0x140811168
			return result;
		}

		unsigned char get_surface_flags(const GfxWorld* world, const GfxStaticModelDrawInst& inst, const XModel* model)
		{
			if ((inst.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW) || (model->flags & XMODEL_FLAG_NO_CAST_SHADOW) || !model->shadowCutoffLod)
			{
				return 0;
			}

			const auto in_partition = !world->dpvs.sunShadowOptCount || inst.sunShadowFlags;
			return static_cast<unsigned char>(GFX_SURFACE_CASTS_SUN_SHADOW | (in_partition ? GFX_SURFACE_SUN_SHADOW_OPT_MASK : 0));
		}

		float get_inv_high_mip_radius(const GfxStaticModelDrawInst& inst, const XModel* model, const unsigned int surface)
		{
			const auto value = model->invHighMipRadius ? half_float::half_to_float(model->invHighMipRadius[model->lodInfo[0].surfIndex + surface]) : 1.0f / std::max(model->radius, 1.0f);
			return value / inst.placement.scale;
		}

		GfxWorldTransientZone* allocate_zone(GfxWorld* world, const std::vector<world_model>& models, const unsigned char zone_index, utils::memory::allocator& allocator)
		{
			auto vertex_count = 3u; // scene copy request
			auto index_count = world->draw.indexCount + 3;
			for (const auto& model : models)
			{
				for (const auto& surface : get_surfaces(model.model))
				{
					vertex_count += surface.vertCount;
					index_count += surface.triCount * 3u;
				}
			}

			auto* indices = allocator.allocate_array<unsigned short>(index_count);
			std::copy_n(world->draw.indices, world->draw.indexCount, indices);
			world->draw.indices = indices;

			auto* zone = allocator.allocate<GfxWorldTransientZone>();
			zone->name = world->name;
			zone->transientZoneIndex = zone_index;
			zone->vd.vertices = allocator.allocate_array<GfxWorldVertex>(vertex_count);
			world->draw.transientZones[zone_index] = zone;
			world->draw.transientZoneCount = std::max(world->draw.transientZoneCount, zone_index + 1u);
			return zone;
		}

		void add_scene_copy_request(GfxWorld* world, Material* material, GfxWorldTransientZone* zone, model_geometry& geometry)
		{
			auto& draw = world->draw;
			auto* vertices = zone->vd.vertices + zone->vertexCount;
			for (auto i = 0; i < 3; i++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					vertices[i].xyz[axis] = world->bounds.midPoint[axis] + (i ? world->bounds.halfSize[axis] : -world->bounds.halfSize[axis]); // no area
				}

				draw.indices[draw.indexCount + i] = static_cast<unsigned short>(i);
			}

			GfxSurface surface{};
			surface.tris.firstVertex = zone->vertexCount;
			surface.tris.vertexCount = 3;
			surface.tris.triCount = 1;
			surface.tris.baseIndex = draw.indexCount;
			surface.material = material;
			surface.lightmapIndex = 31;
			surface.transientZone = static_cast<unsigned char>(zone->transientZoneIndex);
			geometry.surfaces.emplace_back(surface);
			geometry.bounds.emplace_back(make_bounds({vertices, 3}, 0.0f));
			geometry.group_sizes.emplace_back(1);

			zone->vertexCount += 3;
			draw.indexCount += 3;
		}

		model_geometry add_geometry(GfxWorld* world, std::vector<world_model>& models, Material* scene_copy_request, const unsigned char zone_index,
			utils::memory::allocator& allocator)
		{
			auto& draw = world->draw;
			auto* zone = allocate_zone(world, models, zone_index, allocator);
			model_geometry geometry;
			for (auto& model : models)
			{
				model.first_surface = world->dpvs.staticSurfaceCount + static_cast<unsigned int>(geometry.surfaces.size());
				const auto& inst = world->dpvs.smodelDrawInsts[model.static_model];
				const auto surfaces = get_surfaces(model.model);
				const auto materials = get_materials(model.model);
				for (auto i = 0u; i < surfaces.size(); i++)
				{
					auto* vertices = zone->vd.vertices + zone->vertexCount;
					const auto reads_probe_tuple = is_drawn_in_view(materials[i]) && techset::native::reads_probe_tuple(xmodel::find_native_techset(materials[i]));
					convert_vertices(surfaces[i], inst, reads_probe_tuple, vertices);
					std::memcpy(draw.indices + draw.indexCount, surfaces[i].triIndices, surfaces[i].triCount * sizeof(Face));

					GfxSurface surface{};
					surface.tris.firstVertex = zone->vertexCount;
					surface.tris.vertexCount = surfaces[i].vertCount;
					surface.tris.triCount = surfaces[i].triCount;
					surface.tris.baseIndex = draw.indexCount;
					surface.material = materials[i];
					surface.lightmapIndex = 31;
					surface.flags = get_surface_flags(world, inst, model.model);
					surface.transientZone = zone_index;
					geometry.surfaces.emplace_back(surface);
					geometry.bounds.emplace_back(make_bounds({vertices, surfaces[i].vertCount}, get_inv_high_mip_radius(inst, model.model, i)));

					zone->vertexCount += surfaces[i].vertCount;
					draw.indexCount += surfaces[i].triCount * 3u;
				}

				geometry.group_sizes.emplace_back(static_cast<unsigned int>(surfaces.size()));
			}

			if (scene_copy_request)
			{
				add_scene_copy_request(world, scene_copy_request, zone, geometry);
			}

			return geometry;
		}

		void add_surfaces(GfxWorld* world, const model_geometry& geometry, utils::memory::allocator& allocator)
		{
			auto& dpvs = world->dpvs;
			const auto first = dpvs.staticSurfaceCount;
			const auto count = static_cast<unsigned int>(geometry.surfaces.size());
			std::vector<unsigned int> sorted(count);
			std::iota(sorted.begin(), sorted.end(), first);

			dpvs.surfaces = insert_array(dpvs.surfaces, world->surfaceCount, first, geometry.surfaces, allocator);
			dpvs.surfacesBounds = insert_array(dpvs.surfacesBounds, world->surfaceCount, first, geometry.bounds, allocator);
			dpvs.sortedSurfIndex = insert_array(dpvs.sortedSurfIndex, first, first, sorted, allocator);
			dpvs.staticSurfaceCount += count;
			dpvs.surfaceVisDataCount = (dpvs.staticSurfaceCount + 31) >> 5;
			world->surfaceCount += count;

			auto* brush_models = allocator.allocate_array<GfxBrushModel>(world->modelCount);
			std::copy_n(world->models, world->modelCount, brush_models);
			brush_models[0].surfaceCount = static_cast<unsigned short>(brush_models[0].surfaceCount + count);
			for (auto i = 1; i < world->modelCount; i++)
			{
				brush_models[i].startSurfIndex += brush_models[i].surfaceCount ? count : 0;
			}

			world->models = brush_models;
		}

		static_model_map remove_static_models(GfxWorld* world, const std::vector<world_model>& models, utils::memory::allocator& allocator)
		{
			std::unordered_set<unsigned int> removed;
			for (const auto& model : models)
			{
				removed.insert(model.static_model);
			}

			auto& dpvs = world->dpvs;
			auto* insts = allocator.allocate_array<GfxStaticModelInst>(dpvs.smodelCount);
			auto* draw_insts = allocator.allocate_array<GfxStaticModelDrawInst>(dpvs.smodelCount);
			static_model_map new_index(dpvs.smodelCount);
			auto count = 0u;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				if (!removed.contains(i))
				{
					insts[count] = dpvs.smodelInsts[i];
					draw_insts[count] = dpvs.smodelDrawInsts[i];
					new_index[i] = static_cast<unsigned short>(count++);
				}
			}

			dpvs.smodelInsts = insts;
			dpvs.smodelDrawInsts = draw_insts;
			dpvs.smodelCount = count;
			dpvs.smodelVisDataCount = (count + 31) >> 5;
			return new_index;
		}

		void convert_shadow_geometry(GfxWorld* world, const std::vector<world_model>& models, const unsigned int surface_count, const static_model_map& new_index,
			utils::memory::allocator& allocator)
		{
			if (!world->shadowGeomOptimized)
			{
				return;
			}

			std::unordered_map<unsigned int, std::vector<unsigned int>> casters;
			for (const auto& model : models)
			{
				const auto materials = get_materials(model.model);
				for (auto i = 0u; i < materials.size(); i++)
				{
					if (xmodel::find_material(materials[i])->info.gameFlags & MTL_GAMEFLAG_CASTS_SHADOW_MASK)
					{
						casters[model.static_model].emplace_back(model.first_surface + i);
					}
				}
			}

			const auto first_added_surface = world->dpvs.staticSurfaceCount - surface_count;
			auto* lights = allocator.allocate_array<GfxShadowGeometry>(world->primaryLightCount);
			for (auto light = 0u; light < world->primaryLightCount; light++)
			{
				const auto& source = world->shadowGeomOptimized[light];
				std::vector<unsigned int> surfaces;
				for (const auto surface : std::span(source.sortedSurfIndex, source.surfaceCount))
				{
					surfaces.emplace_back(surface < first_added_surface ? surface : surface + surface_count);
				}

				std::vector<unsigned short> static_models;
				for (const auto model_index : std::span(source.smodelIndex, source.smodelCount))
				{
					if (new_index[model_index])
					{
						static_models.emplace_back(*new_index[model_index]);
					}
					else
					{
						std::ranges::copy(casters[model_index], std::back_inserter(surfaces));
					}
				}

				lights[light].surfaceCount = static_cast<unsigned short>(surfaces.size());
				lights[light].smodelCount = static_cast<unsigned short>(static_models.size());
				lights[light].sortedSurfIndex = copy_array(surfaces, allocator);
				lights[light].smodelIndex = copy_array(static_models, allocator);
			}

			world->shadowGeomOptimized = lights;
		}

		box to_box(const Bounds& bounds)
		{
			const auto center = map_data::to_vector(bounds.midPoint);
			const auto half_size = map_data::to_vector(bounds.halfSize);
			return {center - half_size, center + half_size};
		}

		GfxAabbTree make_node(const box& bounds, const unsigned int first_surface, const unsigned int surface_count)
		{
			const auto center = bounds.center();
			const auto half_size = bounds.half_size();
			GfxAabbTree node{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				node.bounds.midPoint[axis] = map_data::get_axis(center, axis);
				node.bounds.halfSize[axis] = map_data::get_axis(half_size, axis);
			}

			node.startSurfIndex = first_surface;
			node.surfaceCount = static_cast<unsigned short>(surface_count);
			return node;
		}

		void set_children(std::vector<GfxAabbTree>& nodes, const std::size_t node, const std::size_t first_child, const std::size_t count)
		{
			nodes[node].childCount = static_cast<unsigned short>(count);
			nodes[node].childrenOffset = static_cast<int>((first_child - node) * sizeof(GfxAabbTree));
		}

		void convert_static_model_indexes(GfxAabbTree& node, const static_model_map& new_index, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> indexes;
			for (const auto model_index : std::span(node.smodelIndexes, node.smodelIndexCount))
			{
				if (new_index[model_index])
				{
					indexes.emplace_back(*new_index[model_index]);
				}
			}

			node.smodelIndexCount = static_cast<unsigned short>(indexes.size());
			node.smodelIndexes = copy_array(indexes, allocator);
		}

		void convert_tree(GfxWorld* world, const model_geometry& geometry, const static_model_map& new_index, const GfxWorldTransientZone* source,
			GfxWorldTransientZone* zone, utils::memory::allocator& allocator)
		{
			const auto surface_count = static_cast<unsigned int>(geometry.surfaces.size());
			const auto first_added_surface = world->dpvs.staticSurfaceCount - surface_count;
			const auto tree_index = world->cellTransientInfos->aabbTreeIndex;
			const std::span tree(source->aabbTrees[tree_index].aabbTree, source->aabbTreeCounts[tree_index].aabbTreeCount);

			box added_bounds;
			auto first = 0u;
			std::vector<GfxAabbTree> leaves;
			for (const auto size : geometry.group_sizes)
			{
				box bounds;
				for (const auto& surface : std::span(geometry.bounds).subspan(first, size))
				{
					bounds.add(to_box(surface.bounds));
				}

				added_bounds.add(bounds);
				leaves.emplace_back(make_node(bounds, first_added_surface + first, size));
				first += size;
			}

			std::vector<GfxAabbTree> nodes(2); // root, added surfaces, source tree, leaves of the added surfaces
			nodes.insert(nodes.end(), tree.begin(), tree.end());
			for (auto& node : nodes | std::views::drop(2))
			{
				convert_static_model_indexes(node, new_index, allocator);
			}

			auto root_bounds = to_box(nodes[2].bounds);
			root_bounds.add(added_bounds);
			nodes[0] = make_node(root_bounds, 0, world->dpvs.staticSurfaceCount);
			nodes[0].smodelIndexCount = nodes[2].smodelIndexCount;
			nodes[0].smodelIndexes = nodes[2].smodelIndexes;
			set_children(nodes, 0, 1, 2);
			nodes[1] = make_node(added_bounds, first_added_surface, surface_count);
			set_children(nodes, 1, nodes.size(), leaves.size());
			nodes.insert(nodes.end(), leaves.begin(), leaves.end());

			zone->cellCount = 1;
			zone->aabbTreeCounts = allocator.allocate<GfxCellTreeCount>();
			zone->aabbTreeCounts->aabbTreeCount = static_cast<int>(nodes.size());
			zone->aabbTrees = allocator.allocate<GfxCellTree>();
			zone->aabbTrees->aabbTree = copy_array(nodes, allocator);
			world->cellTransientInfos = allocator.allocate<GfxCellTransientInfo>();
			world->cellTransientInfos->transientZone = static_cast<unsigned short>(zone->transientZoneIndex);
		}
	}

	merged_world merge_static_models(GfxWorld* asset, Material* scene_copy_request, utils::memory::allocator& allocator)
	{
		auto models = find_world_models(asset);
		if (models.empty() && !scene_copy_request)
		{
			return {asset};
		}

		const auto zone_index = find_free_transient_zone(asset);
		const auto* tree_zone = find_tree_zone(asset);
		if (!zone_index || !tree_zone)
		{
			ZONETOOL_WARNING("GfxWorld \"%s\" with %d cells keeps all static models", asset->name, asset->dpvsPlanes.cellCount);
			return {asset};
		}

		auto* world = allocator.allocate<GfxWorld>();
		*world = *asset;
		const auto geometry = add_geometry(world, models, scene_copy_request, *zone_index, allocator);
		if (asset->dpvs.staticSurfaceCount + geometry.surfaces.size() > std::numeric_limits<unsigned short>::max())
		{
			ZONETOOL_WARNING("GfxWorld \"%s\" keeps all static models, it has %u surfaces", asset->name, asset->dpvs.staticSurfaceCount);
			return {asset};
		}

		add_surfaces(world, geometry, allocator);
		const auto surface_count = static_cast<unsigned int>(geometry.surfaces.size());
		const auto new_index = remove_static_models(world, models, allocator);
		convert_shadow_geometry(world, models, surface_count, new_index, allocator);
		auto* zone = world->draw.transientZones[*zone_index];
		convert_tree(world, geometry, new_index, tree_zone, zone, allocator);
		for (const auto& model : models)
		{
			xmodel::use_in_world(model.model);
		}

		ZONETOOL_INFO("GfxWorld world models: %zu models, %u surfaces, %u vertices, %u triangles", models.size(), surface_count, zone->vertexCount,
			(world->draw.indexCount - asset->draw.indexCount) / 3);
		return {world, asset->dpvs.staticSurfaceCount, surface_count};
	}
}
