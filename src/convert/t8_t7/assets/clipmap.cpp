#include <std_include.hpp>
#include "clipmap.hpp"

namespace zonetool::t8::converter::t7::clipmap
{
	namespace
	{
		namespace builder = zonetool::t9::converter::t7::clipmap;

		builder::vec3 to_vec3(const float* values)
		{
			return {values[0], values[1], values[2]};
		}

		std::uint32_t get_surface_flags(const ClipMap* asset, const std::uint32_t material)
		{
			return material < asset->info.materialCount ? asset->info.materials[material].surfaceFlags : 0;
		}

		builder::mesh_brush convert_brush(const ClipMap* asset, const cbrush_t& source)
		{
			builder::mesh_brush brush{};
			brush.contents = source.contents;
			brush.bounds.min = to_vec3(source.mins);
			brush.bounds.max = to_vec3(source.maxs);
			for (auto i = 0u; i < source.vertCount; i++)
			{
				brush.points.push_back(to_vec3(source.verts[i]));
			}

			for (auto side = 0; side < 2; side++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					builder::hull_plane plane{};
					plane.normal[axis] = side ? 1.0 : -1.0;
					plane.distance = side ? source.maxs[axis] : -source.mins[axis];
					brush.planes.push_back(plane);
					builder::vec3 normal{};
					normal[axis] = side ? 1.0f : -1.0f;
					brush.sides.push_back({normal, get_surface_flags(asset, source.axialMaterials[side][axis])});
				}
			}

			for (auto i = 0u; i < source.planeCount; i++)
			{
				const auto& plane = source.planes[i];
				brush.planes.push_back({{plane.normal[0], plane.normal[1], plane.normal[2]}, plane.dist});
				brush.sides.push_back({to_vec3(plane.normal), get_surface_flags(asset, plane.material)});
			}

			return brush;
		}

		builder::mesh_brush place_brush(const XModelCollision& collision, const XModelCollisionGeometry& source, const cStaticModel_s& placement)
		{
			const auto& inverse = placement.invScaledAxis;
			builder::vec3 axis[3]{};
			for (auto i = 0; i < 3; i++)
			{
				const auto* a = inverse[(i + 1) % 3];
				const auto* b = inverse[(i + 2) % 3];
				axis[i] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			}

			const auto determinant = inverse[0][0] * axis[0][0] + inverse[0][1] * axis[0][1] + inverse[0][2] * axis[0][2];
			builder::mesh_brush brush{};
			brush.contents = source.contents;
			for (auto i = 0u; i < source.vertexCount; i++)
			{
				auto& point = brush.points.emplace_back();
				for (auto k = 0; k < 3; k++)
				{
					point[k] = placement.origin[k];
					for (auto s = 0; s < 3; s++)
					{
						point[k] += source.vertices[i][s] * axis[k][s] / determinant;
					}
				}

				brush.bounds.include(point);
			}

			const auto add_side = [&](const float* normal, const float distance, const std::uint32_t material)
			{
				double turned[3]{};
				auto offset = static_cast<double>(distance);
				for (auto k = 0; k < 3; k++)
				{
					turned[k] = static_cast<double>(inverse[k][0]) * normal[0] + static_cast<double>(inverse[k][1]) * normal[1] + static_cast<double>(inverse[k][2]) * normal[2];
					offset += turned[k] * placement.origin[k];
				}

				const auto length = std::sqrt(turned[0] * turned[0] + turned[1] * turned[1] + turned[2] * turned[2]);
				builder::hull_plane plane{};
				builder::vec3 direction{};
				for (auto k = 0; k < 3; k++)
				{
					plane.normal[k] = turned[k] / length;
					direction[k] = static_cast<float>(plane.normal[k]);
				}

				plane.distance = offset / length;
				brush.planes.push_back(plane);
				brush.sides.push_back({direction, material < collision.materialCount ? collision.materials[material].surfaceFlags : 0});
			};

			for (auto side = 0; side < 2; side++)
			{
				for (auto k = 0; k < 3; k++)
				{
					float normal[3]{};
					normal[k] = side ? 1.0f : -1.0f;
					add_side(normal, side ? source.maxs[k] : -source.mins[k], source.axialMaterials[side][k]);
				}
			}

			for (auto i = 0u; i < source.planeCount; i++)
			{
				add_side(source.planes[i].normal, source.planes[i].dist, source.planes[i].material);
			}

			return brush;
		}

		std::size_t add_model_brushes(const ClipMap* asset, builder::collision_source& output) // clip and floors that are part of a placed model
		{
			const auto count = output.world_brushes.size();
			for (auto i = 0u; i < asset->numStaticModels; i++)
			{
				const auto& placement = asset->staticModelList[i];
				const auto* model = t9::resolve(ASSET_TYPE_XMODEL, placement.xmodel);
				for (auto c = 0u; model && model->collisions && !model->collisionSurfaceCount && c < model->collisionCount; c++)
				{
					const auto& collision = model->collisions[c];
					for (auto e = 0u; collision.list && e < collision.list->entryCount; e++)
					{
						const auto* geometry = collision.list->entries[e].geometry;
						if (geometry && geometry->contents && geometry->vertexCount)
						{
							output.world_brushes.push_back(place_brush(collision, *geometry, placement));
						}
					}
				}
			}

			return output.world_brushes.size() - count;
		}

		void find_node_brushes(const ClipInfo& info, const std::uint32_t index, std::set<std::uint32_t>& brushes)
		{
			if (index >= info.leafbrushNodesCount)
			{
				return;
			}

			const auto& node = info.leafbrushNodes[index];
			if (node.leafBrushCount > 0)
			{
				brushes.insert(node.data.brushes, node.data.brushes + node.leafBrushCount);
				return;
			}

			if (node.leafBrushCount < 0)
			{
				find_node_brushes(info, index + 1, brushes);
			}

			for (const auto offset : node.data.children.childOffset)
			{
				if (offset)
				{
					find_node_brushes(info, index + offset, brushes);
				}
			}
		}

		void add_brushes(const ClipMap* asset, builder::collision_source& output)
		{
			std::vector<bool> used(asset->info.numBrushes);
			for (auto i = 1u; i < asset->numSubModels; i++)
			{
				std::set<std::uint32_t> brushes;
				find_node_brushes(asset->info, asset->cmodels[i].leaf.leafBrushNode, brushes);
				auto& submodel = output.submodels.emplace_back();
				for (const auto index : brushes)
				{
					if (index < asset->info.numBrushes)
					{
						used[index] = true;
						submodel.push_back(convert_brush(asset, asset->info.brushes[index]));
					}
				}
			}

			for (auto i = 0u; i < asset->info.numBrushes; i++)
			{
				if (!used[i] && asset->info.brushes[i].contents)
				{
					output.world_brushes.push_back(convert_brush(asset, asset->info.brushes[i]));
				}
			}
		}

		void add_triangles(const ClipMap* asset, builder::collision_source& output)
		{
			for (auto i = 0u; i < asset->info.materialCount; i++)
			{
				output.materials.push_back({asset->info.materials[i].surfaceFlags, asset->info.materials[i].contents});
			}

			for (auto i = 0u; i < asset->aabbTreeCount; i++)
			{
				const auto& tree = asset->aabbTrees[i];
				if (tree.material >= output.materials.size() || !output.materials[tree.material].contents)
				{
					continue;
				}

				for (auto t = tree.firstTriangle; t < tree.firstTriangle + tree.triangleCount && t < asset->triCount; t++)
				{
					builder::collision_triangle triangle{};
					triangle.material = tree.material;
					for (auto corner = 0; corner < 3; corner++)
					{
						triangle.verts[corner] = to_vec3(asset->verts[asset->triIndices[t][corner]]);
					}

					output.triangles.push_back(triangle);
				}
			}
		}

		void add_static_models(const ClipMap* asset, builder::collision_source& output, t9::converted_assets& assets)
		{
			std::unordered_map<const XModel*, zonetool::t7::XModel*> references;
			for (auto i = 0u; i < asset->numStaticModels && output.static_models.size() < builder::max_static_models; i++)
			{
				const auto& source = asset->staticModelList[i];
				const auto* model = t9::resolve(ASSET_TYPE_XMODEL, source.xmodel);
				if (!model || !model->collisionSurfaceCount)
				{
					continue;
				}

				const auto [reference, is_new] = references.try_emplace(model);
				if (is_new && zonetool::t9::converter::t7::xmodel::dump(t9::xmodel::convert(model, assets)))
				{
					reference->second = assets.allocator.allocate<zonetool::t7::XModel>();
					reference->second->name = assets.allocator.duplicate_string(xhash_name(model->name));
				}

				if (!reference->second)
				{
					continue;
				}

				auto& converted = output.static_models.emplace_back();
				converted = {};
				converted.xmodel = reference->second;
				for (auto surface = 0u; surface < model->collisionSurfaceCount; surface++)
				{
					converted.contents = static_cast<zonetool::t7::contents_t>(converted.contents | model->collisionSurfaces[surface].contents);
				}

				std::ranges::copy(source.origin, converted.origin);
				for (auto axis = 0; axis < 3; axis++)
				{
					std::ranges::copy(source.invScaledAxis[axis], converted.invScaledAxis[axis]);
				}

				std::ranges::copy(source.absmin, converted.absmin);
				std::ranges::copy(source.absmax, converted.absmax);
			}
		}

		std::vector<zonetool::t9::converter::t7::mapents::brush_entity> find_brush_entities(const ClipMap* asset, const EntityList* entities,
			const std::vector<zonetool::t9::ClipMapMesh>& models)
		{
			std::vector<zonetool::t9::converter::t7::mapents::brush_entity> result;
			for (auto i = 0ull; entities && i < entities->groupCount; i++)
			{
				const auto index = entities->groups[i].clipModel;
				if (index > 0 && static_cast<std::uint32_t>(index) < asset->numSubModels)
				{
					result.push_back({i, &models[index - 1], static_cast<std::uint32_t>(index)});
				}
			}

			return result;
		}
	}

	void add_model_collision(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator)
	{
		if (!source || !source->collisionSurfaceCount)
		{
			return;
		}

		converted.numCollSurfs = static_cast<int>(source->collisionSurfaceCount);
		converted.collSurfs = allocator.allocate_array<zonetool::t7::XModelCollSurf>(source->collisionSurfaceCount);
		for (auto i = 0u; i < source->collisionSurfaceCount; i++)
		{
			const auto& surface = source->collisionSurfaces[i];
			auto& target = converted.collSurfs[i];
			static_assert(sizeof(*target.collTris) == sizeof(*surface.triangles));
			target.numCollTris = static_cast<int>(surface.triangleCount);
			target.collTris = reinterpret_cast<zonetool::t7::XModelCollTri*>(surface.triangles);
			std::ranges::copy(surface.mins, target.mins);
			std::ranges::copy(surface.maxs, target.maxs);
			target.boneIdx = {}; // static models keep the root bone only
			target.contents = static_cast<zonetool::t7::contents_t>(surface.contents);
			target.surfFlags = static_cast<int>(surface.surfaceFlags);
			converted.contents = static_cast<zonetool::t7::contents_t>(converted.contents | surface.contents);
		}

		converted.collLod = converted.meshes[converted.numLods - 1];
	}

	zonetool::t9::converter::t7::native_collision convert(const ClipMap* asset, const EntityList* entities, const zonetool::t9::ClipMap* props,
		t9::converted_assets& assets)
	{
		zonetool::t9::converter::t7::native_collision result;
		for (auto i = 1u; i < asset->numSubModels; i++)
		{
			auto& model = result.brush_models.emplace_back();
			std::ranges::copy(asset->cmodels[i].mins, model.mins);
			std::ranges::copy(asset->cmodels[i].maxs, model.maxs);
		}

		builder::collision_source brushes;
		add_brushes(asset, brushes);
		add_model_brushes(asset, brushes);
		for (const auto& brush : brushes.world_brushes)
		{
			builder::add_ladders(result.ladders, brush.points, brush.sides);
		}

		result.brush_entities = find_brush_entities(asset, entities, result.brush_models);
		result.build = [asset, props, &assets](const std::string& map_name)
		{
			builder::collision_source source;
			source.props = props;
			add_triangles(asset, source);
			add_brushes(asset, source);
			const auto model_brushes = add_model_brushes(asset, source);
			add_static_models(asset, source, assets);
			ZONETOOL_INFO("clipmap \"%s\": %zu triangles, %zu world brushes (%zu of placed models), %zu brush models, %zu of %u static models stop bullets", map_name.data(), source.triangles.size(),
				source.world_brushes.size(), model_brushes, source.submodels.size(), source.static_models.size(), asset->numStaticModels);
			return builder::build(source, map_name);
		};

		return result;
	}
}
