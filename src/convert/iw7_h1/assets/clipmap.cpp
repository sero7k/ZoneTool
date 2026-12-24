#include <std_include.hpp>

#include "../include.hpp"
#include "aipaths.hpp"
#include "clipmap.hpp"
#include "client_triggers.hpp"
#include "collision_brushes.hpp"
#include "collision_models.hpp"
#include "collision_shapes.hpp"
#include "dynents.hpp"
#include "fxworld.hpp"
#include "game_modes.hpp"
#include "scriptfile.hpp"
#include "sound.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <h1/assets/clipmap.hpp>
#include <h1/assets/mapents.hpp>
#include <h1/assets/physworld.hpp>

#include <xsk/gsc/engine/iw7.hpp>
#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::iw7::converter::h1::clipmap
{
	namespace
	{
		namespace target = zonetool::h1;

		clipMap_t* pending_clipmap = nullptr;
		MapEnts* pending_map_ents = nullptr;
		std::set<std::string> animations;

		bool is_mantle_solid(const int contents) // IW7 mantle trace mask (0x1406E3760)
		{
			return (contents & (PHYSICS_CONTENTS_SOLID | PHYSICS_CONTENTS_GLASS | PHYSICS_CONTENTS_PLAYERCLIP | PHYSICS_CONTENTS_VEHICLE)) != 0;
		}

		bool is_shot_only(const int contents)
		{
			return contents && !(contents & ~(PHYSICS_CONTENTS_FOLIAGE | PHYSICS_CONTENTS_MISSILECLIP | PHYSICS_CONTENTS_AINOSIGHT | PHYSICS_CONTENTS_CLIPSHOT));
		}

		class collision_builder
		{
		public:
			std::vector<collision_material> materials;
			unsigned int complex_hulls{};
			unsigned int flat_hulls{};

			std::uint16_t get_material(const collision_material& material)
			{
				const auto [itr, inserted] = this->material_lookup.try_emplace(material, static_cast<std::uint16_t>(this->materials.size()));
				if (inserted)
				{
					this->materials.push_back(material);
				}

				return itr->second;
			}

			std::uint16_t get_material(const HavokPhysicsShapeList* list, const std::uint16_t tag, const std::uint32_t shape_flags)
			{
				if (tag >= static_cast<std::uint32_t>(list->shapeTagData.size))
				{
					return this->get_material(static_cast<int>(target::CONTENTS_SOLID), shape_flags);
				}

				const auto& data = list->shapeTagData.data[tag];
				const auto surface_flags = static_cast<std::uint32_t>(data.userData);
				return this->get_material(static_cast<int>(data.collisionFilterInfo), surface_flags ? surface_flags : shape_flags); // 0x14059B480
			}

			std::uint16_t get_material(const int contents, const std::uint32_t surface_flags)
			{
				return this->get_material(collision_material{contents, static_cast<int>(convert_surface_flags(surface_flags))});
			}

			collision_shape make_shape(shape_geometry geometry)
			{
				collision_shape shape{.triangles = std::move(geometry.triangles)};
				for (const auto& hull : geometry.hulls)
				{
					this->add_hull(shape, hull);
				}

				return shape;
			}

			void add_mantle_flags(std::vector<collision_triangle>& triangles)
			{
				for (auto& triangle : triangles)
				{
					auto material = this->materials[triangle.material];
					const auto normal = cross(triangle.verts[1] - triangle.verts[0], triangle.verts[2] - triangle.verts[0]);
					if (is_mantle_solid(material.contents) && std::abs(normal[2]) < 0.7f * length(normal))
					{
						material.contents |= static_cast<int>(target::CONTENTS_MANTLE);
						material.surface_flags |= static_cast<int>(target::SURF_FLAG_MANTLEON);
						triangle.material = this->get_material(material);
					}
				}
			}

		private:
			std::map<collision_material, std::uint16_t> material_lookup;

			void add_hull(collision_shape& shape, const collision_hull& hull)
			{
				const auto contents = this->materials[hull.material].contents;
				if (!is_mantle_solid(contents)) // the H1 mantle trace fails inside a brush (0x1401D7220)
				{
					if (auto brush = make_brush(hull.points))
					{
						brush->contents = contents;
						brush->material = hull.material;
						shape.brushes.push_back(std::move(*brush));
						return;
					}

					this->complex_hulls++;
				}

				const auto triangles = triangulate_hull(hull.points);
				if (triangles.empty())
				{
					this->flat_hulls++;
				}

				for (const auto& verts : triangles)
				{
					shape.triangles.push_back({verts, hull.material});
				}
			}
		};

		void set_node_bounds(target::CollisionAabbTree& node, const box& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				node.midPoint[axis] = (bounds.min[axis] + bounds.max[axis]) * 0.5f;
				node.halfSize[axis] = (bounds.max[axis] - bounds.min[axis]) * 0.5f + 0.01f;
			}
		}

		std::uint32_t add_vertex(collision_output& output, const vec3& vert, const std::uint32_t base)
		{
			if (const auto itr = output.vert_lookup.find(vert); itr != output.vert_lookup.end() && itr->second >= base)
			{
				return itr->second - base;
			}

			const auto index = static_cast<std::uint32_t>(output.verts.size());
			output.verts.push_back(vert);
			output.vert_lookup[vert] = index;
			return index - base;
		}

		int add_partition(collision_output& output, const std::vector<collision_triangle>& triangles, const std::span<const std::uint32_t> items)
		{
			target::CollisionPartition partition{};
			partition.triCount = static_cast<unsigned char>(items.size());
			partition.firstTri = static_cast<int>(output.tri_verts.size());
			for (const auto item : items)
			{
				const auto& source = triangles[item].verts;
				output.tri_verts.push_back({source[0], source[2], source[1]}); // front face order (0x4CEB40)
			}

			output.partitions.push_back(partition);
			return static_cast<int>(output.partitions.size() - 1);
		}

		std::span<const std::array<vec3, 3>> partition_verts(const collision_output& output, const target::CollisionPartition& partition)
		{
			return std::span(output.tri_verts).subspan(partition.firstTri, partition.triCount);
		}

		std::vector<std::uint32_t> order_partitions(const collision_output& output)
		{
			box centers;
			std::vector<vec3> partition_centers;
			for (const auto& partition : output.partitions)
			{
				box bounds;
				for (const auto& vert : partition_verts(output, partition) | std::views::join)
				{
					bounds.include(vert);
				}

				centers.include(partition_centers.emplace_back(bounds.center()));
			}

			std::vector<std::uint64_t> codes;
			for (const auto& center : partition_centers)
			{
				auto code = 0ull;
				for (auto bit = 15; bit >= 0; bit--)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto size = std::max(centers.max[axis] - centers.min[axis], 1.0f);
						const auto cell = static_cast<std::uint32_t>((center[axis] - centers.min[axis]) / size * 65535.0f);
						code = code << 1 | (cell >> bit & 1);
					}
				}

				codes.push_back(code);
			}

			std::vector<std::uint32_t> order(output.partitions.size());
			std::iota(order.begin(), order.end(), 0u);
			std::ranges::stable_sort(order, {}, [&](const std::uint32_t index)
			{
				return codes[index];
			});

			return order;
		}

		void add_partition_verts(collision_output& output) // neighbours share verts only inside of one 16 bit window
		{
			output.tri_indices.resize(output.tri_verts.size() * 3);
			for (const auto index : order_partitions(output))
			{
				auto& partition = output.partitions[index];
				const auto segment = static_cast<std::uint32_t>(output.verts.size() > 60000 ? std::min<std::size_t>((output.verts.size() - 60000) / 1024, 0xFF) : 0);
				partition.firstVertSegment = static_cast<unsigned char>(segment);
				auto tri_index = static_cast<std::size_t>(partition.firstTri) * 3;
				for (const auto& vert : partition_verts(output, partition) | std::views::join)
				{
					output.tri_indices[tri_index++] = static_cast<std::uint16_t>(add_vertex(output, vert, segment * 1024));
				}
			}
		}

		void build_node(collision_output& output, const std::size_t slot, const std::vector<collision_triangle>& triangles,
			const std::vector<box>& bounds, std::span<std::uint32_t> items, const std::uint16_t material)
		{
			box node_bounds;
			box centers;
			for (const auto item : items)
			{
				node_bounds.include(bounds[item]);
				centers.include(vec3{(bounds[item].min[0] + bounds[item].max[0]) * 0.5f, (bounds[item].min[1] + bounds[item].max[1]) * 0.5f,
					(bounds[item].min[2] + bounds[item].max[2]) * 0.5f});
			}

			set_node_bounds(output.aabb_trees[slot], node_bounds);
			output.aabb_trees[slot].materialIndex = material;
			if (items.size() <= 16)
			{
				output.aabb_trees[slot].childCount = 0;
				output.aabb_trees[slot].u.partitionIndex = add_partition(output, triangles, items);
				return;
			}

			auto axis = 0;
			for (auto a = 1; a < 3; a++)
			{
				if (centers.max[a] - centers.min[a] > centers.max[axis] - centers.min[axis])
				{
					axis = a;
				}
			}

			const auto middle = items.begin() + items.size() / 2;
			std::ranges::nth_element(items, middle, [&](const std::uint32_t a, const std::uint32_t b)
			{
				return bounds[a].min[axis] + bounds[a].max[axis] < bounds[b].min[axis] + bounds[b].max[axis];
			});

			const auto first_child = output.aabb_trees.size();
			output.aabb_trees.resize(first_child + 2);
			output.aabb_trees[slot].childCount = 2;
			output.aabb_trees[slot].u.firstChildIndex = static_cast<int>(first_child);
			const auto half = static_cast<std::size_t>(middle - items.begin());
			build_node(output, first_child, triangles, bounds, items.subspan(0, half), material);
			build_node(output, first_child + 1, triangles, bounds, items.subspan(half), material);
		}

		collision_roots add_collision(collision_output& output, const collision_builder& builder, const std::vector<collision_triangle>& triangles)
		{
			std::map<std::uint16_t, std::vector<std::uint32_t>> by_material;
			std::vector<box> bounds(triangles.size());
			collision_roots roots{.first = static_cast<unsigned int>(output.aabb_trees.size())};
			for (auto i = 0u; i < triangles.size(); i++)
			{
				bounds[i] = triangle_bounds(triangles[i]);
				roots.bounds.include(bounds[i]);
				by_material[triangles[i].material].push_back(i);
				roots.contents |= builder.materials[triangles[i].material].contents;
			}

			roots.count = static_cast<unsigned int>(by_material.size());
			output.aabb_trees.resize(output.aabb_trees.size() + by_material.size());
			auto slot = roots.first;
			for (auto& [material, items] : by_material)
			{
				build_node(output, slot++, triangles, bounds, items, material);
			}

			return roots;
		}

		collision_set build_collision(const collision_builder& builder, const collision_shape& world, const std::vector<collision_shape>& models)
		{
			collision_set set;
			set.world = add_collision(set.output, builder, world.triangles);
			for (const auto& model : models)
			{
				set.models.push_back(add_collision(set.output, builder, model.triangles));
			}

			add_partition_verts(set.output);
			return set;
		}

		bool has_addressable_verts(const collision_output& output)
		{
			return output.verts.size() <= 0xFF * 1024 + 0x10000;
		}

		std::vector<collision_triangle> extract_shot_triangles(const collision_builder& builder, std::vector<collision_triangle>& triangles)
		{
			const auto shot = std::ranges::stable_partition(triangles, [&](const collision_triangle& triangle)
			{
				return !is_shot_only(builder.materials[triangle.material].contents);
			});

			std::vector<collision_triangle> result(shot.begin(), shot.end());
			triangles.erase(shot.begin(), shot.end());
			return result;
		}

		std::uint8_t* make_walkable_edges(const collision_output& output, utils::memory::allocator& allocator)
		{
			const auto tri_count = output.tri_verts.size();
			const auto size = ((tri_count + 2 * tri_count + 31) >> 3) & 0x1FFFFFFC;
			auto* bits = allocator.allocate_array<std::uint8_t>(size);
			for (auto t = 0u; t < tri_count; t++)
			{
				const auto& verts = output.tri_verts[t];
				const auto normal = cross(verts[0] - verts[2], verts[0] - verts[1]);
				const auto normal_length = length(normal);
				if (normal_length <= 0.0f || normal[2] < 0.7f * normal_length)
				{
					continue;
				}

				for (auto e = 0u; e < 3; e++)
				{
					const auto bit = t * 3 + e;
					bits[bit >> 3] |= static_cast<std::uint8_t>(1 << (bit & 7));
				}
			}

			return bits;
		}

		std::array<std::array<float, 3>, 3> invert(const float (&m)[3][3])
		{
			const auto det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
				- m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
				+ m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
			const auto inv = det != 0.0f ? 1.0f / det : 0.0f;
			std::array<std::array<float, 3>, 3> result{};
			result[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * inv;
			result[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * inv;
			result[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * inv;
			result[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) * inv;
			result[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * inv;
			result[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * inv;
			result[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * inv;
			result[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * inv;
			result[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * inv;
			return result;
		}

		placement get_placement(const cStaticModel_s& model)
		{
			return {.axis = invert(model.invScaledAxis), .origin{model.origin[0], model.origin[1], model.origin[2]}};
		}

		template <typename T>
		const T* find_loaded(const XAssetType type, const T* asset)
		{
			const auto* loaded = static_cast<const T*>(db_find_asset(type, asset->name));
			return loaded ? loaded : asset;
		}

		box get_world_bounds(const XModel* model, const placement& place)
		{
			box result;
			for (auto corner = 0; corner < 8; corner++)
			{
				vec3 point{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto half_size = model->bounds.halfSize[axis];
					point[axis] = model->bounds.midPoint[axis] + (corner >> axis & 1 ? half_size : -half_size);
				}

				result.include(place.apply(point));
			}

			return result;
		}

		void build_smodel_node(std::vector<target::SModelAabbNode>& nodes, const std::size_t slot, const std::vector<box>& bounds,
			std::span<std::uint16_t> items, const unsigned short model_count, std::vector<std::uint16_t>& order)
		{
			box node_bounds;
			for (const auto item : items)
			{
				node_bounds.include(bounds[item]);
			}

			set_bounds(nodes[slot].bounds, node_bounds);
			if (items.size() <= 4)
			{
				nodes[slot].firstChild = static_cast<unsigned short>(order.size());
				nodes[slot].childCount = static_cast<unsigned short>(items.size());
				order.insert(order.end(), items.begin(), items.end());
				return;
			}

			auto axis = 0;
			for (auto a = 1; a < 3; a++)
			{
				if (node_bounds.max[a] - node_bounds.min[a] > node_bounds.max[axis] - node_bounds.min[axis])
				{
					axis = a;
				}
			}

			const auto middle = items.begin() + items.size() / 2;
			std::ranges::nth_element(items, middle, [&](const std::uint16_t a, const std::uint16_t b)
			{
				return bounds[a].min[axis] + bounds[a].max[axis] < bounds[b].min[axis] + bounds[b].max[axis];
			});

			const auto first_child = nodes.size();
			nodes.resize(first_child + 2);
			nodes[slot].firstChild = static_cast<unsigned short>(model_count + first_child);
			nodes[slot].childCount = 2;
			const auto half = static_cast<std::size_t>(middle - items.begin());
			build_smodel_node(nodes, first_child, bounds, items.subspan(0, half), model_count, order);
			build_smodel_node(nodes, first_child + 1, bounds, items.subspan(half), model_count, order);
		}

		void convert_static_models(const clipMap_t* asset, const std::vector<collision_model>& shot_models, target::ClipInfo& info,
			utils::memory::allocator& allocator)
		{
			std::vector<target::cStaticModel_s> models;
			std::vector<box> bounds;
			std::unordered_map<const XModel*, target::XModel*> used_models;
			auto missing_collision = 0u;
			for (auto i = 0u; i < asset->numStaticModels; i++)
			{
				const auto& model = asset->staticModelList[i];
				if (!model.xmodel)
				{
					continue;
				}

				const auto* source = find_loaded(ASSET_TYPE_XMODEL, model.xmodel);
				if (!source->numCollSurfs)
				{
					missing_collision++;
					continue;
				}

				auto& used_model = used_models[source];
				if (!used_model)
				{
					used_model = allocator.allocate<target::XModel>();
					used_model->name = allocator.duplicate_string(xmodel::dump_static(source).value_or(source->name));
				}

				auto& new_model = models.emplace_back();
				new_model.xmodel = used_model;
				std::memcpy(new_model.origin, model.origin, sizeof(new_model.origin));
				std::memcpy(new_model.invScaledAxis, model.invScaledAxis, sizeof(new_model.invScaledAxis));
				bounds.push_back(get_world_bounds(source, get_placement(model)));
			}

			for (const auto& model : shot_models)
			{
				auto& new_model = models.emplace_back();
				new_model.xmodel = allocator.allocate<target::XModel>();
				new_model.xmodel->name = allocator.duplicate_string(model.name);
				std::ranges::copy(model.origin, new_model.origin);
				for (auto axis = 0; axis < 3; axis++)
				{
					new_model.invScaledAxis[axis][axis] = 1.0f;
				}

				bounds.push_back(model.bounds);
			}

			std::vector<std::uint16_t> items;
			for (auto i = 0u; i < models.size(); i++)
			{
				set_bounds(models[i].absBounds, bounds[i]);
				items.push_back(static_cast<std::uint16_t>(i));
			}

			std::vector<target::SModelAabbNode> nodes(1);
			std::vector<std::uint16_t> order;
			if (!items.empty())
			{
				build_smodel_node(nodes, 0, bounds, items, static_cast<unsigned short>(items.size()), order);
			}

			if (models.size() + nodes.size() > 0xFFFF)
			{
				throw std::runtime_error("clipmap: too many static models for the H1 static model tree");
			}

			info.sCollisionData.numStaticModels = static_cast<unsigned int>(order.size());
			info.sCollisionData.staticModelList = allocator.allocate_array<target::cStaticModel_s>(order.size());
			std::ranges::transform(order, info.sCollisionData.staticModelList, [&](const std::uint16_t index)
			{
				return models[index];
			});

			info.sCollisionTree.numStaticModels = static_cast<unsigned short>(order.size());
			info.sCollisionTree.smodelNodeCount = static_cast<unsigned short>(nodes.size());
			info.sCollisionTree.smodelNodes = copy_vector(nodes, allocator);
			ZONETOOL_INFO("clipmap: %zu collision static models, %zu nodes, %u without collision surfaces", order.size(), nodes.size(),
				missing_collision);
		}

		const HavokPhysicsShapeList* read_shape_list(const havok::binary::packfile_reader& reader)
		{
			if (reader.root_class_name() != "HavokPhysicsShapeList")
			{
				throw std::runtime_error(std::format("clipmap: the havok root is {}", reader.root_class_name()));
			}

			return reader.root<HavokPhysicsShapeList>();
		}

		shape_geometry read_world_shape(collision_builder& builder, const clipMap_t* asset)
		{
			shape_geometry world;
			if (!asset->havokWorldShapeData || !asset->havokWorldShapeDataSize)
			{
				ZONETOOL_WARNING("clipmap \"%s\" has no havok world shape", asset->name);
				return world;
			}

			const havok::binary::packfile_reader reader({asset->havokWorldShapeData, asset->havokWorldShapeDataSize});
			const auto* list = read_shape_list(reader);
			for (auto i = 0; i < list->shapes.size; i++)
			{
				const auto complete = read_shape(world, reader, list->shapes.data[i], [&](const std::uint16_t tag, const std::uint32_t surface_flags)
				{
					return builder.get_material(list, tag, surface_flags);
				});
				if (!complete)
				{
					ZONETOOL_WARNING("clipmap: world shape %d is not converted", i);
				}
			}

			return to_game_units(std::move(world));
		}

		std::vector<collision_shape> read_entity_shapes(collision_builder& builder, const MapEnts* ents)
		{
			std::vector<collision_shape> models(ents ? ents->numSubModels : 0);
			if (!ents || !ents->havokEntsShapeData || !ents->havokEntsShapeDataSize)
			{
				return models;
			}

			const havok::binary::packfile_reader reader({ents->havokEntsShapeData, ents->havokEntsShapeDataSize});
			const auto* list = read_shape_list(reader);
			for (auto i = 1u; i < ents->numSubModels; i++)
			{
				const auto index = ents->cmodels[i].physicsShapeOverrideIdx;
				if (index >= static_cast<std::uint32_t>(list->shapes.size))
				{
					continue;
				}

				shape_geometry geometry;
				const auto complete = read_shape(geometry, reader, list->shapes.data[index], [&](const std::uint16_t tag, const std::uint32_t surface_flags)
				{
					return builder.get_material(list, tag, surface_flags);
				});
				if (!complete)
				{
					ZONETOOL_WARNING("clipmap: the shape of brush model %u is not converted", i);
				}

				models[i] = builder.make_shape(to_game_units(std::move(geometry)));
			}

			return models;
		}

		int get_movement_contents(const int contents)
		{
			const auto clip = static_cast<int>(target::CONTENTS_VEHICLECLIP | target::CONTENTS_ITEMCLIP | target::CONTENTS_PLAYERCLIP
				| target::CONTENTS_MONSTERCLIP);
			return contents & (PHYSICS_CONTENTS_SOLID | PHYSICS_CONTENTS_GLASS | PHYSICS_CONTENTS_VEHICLE) ? clip : contents & clip;
		}

		shape_geometry read_physics_asset(collision_builder& builder, const PhysicsAsset* asset, const bool stops_shots)
		{
			shape_geometry geometry;
			if (!asset->havokData || !asset->havokDataSize)
			{
				ZONETOOL_WARNING("clipmap: physics asset \"%s\" is not loaded", asset->name);
				return geometry;
			}

			const havok::binary::packfile_reader reader({asset->havokData, asset->havokDataSize});
			if (reader.root_class_name() != "HavokPhysicsAsset")
			{
				throw std::runtime_error(std::format("clipmap: the havok root of \"{}\" is {}", asset->name, reader.root_class_name()));
			}

			const auto* system = reader.root<HavokPhysicsAsset>()->physicsSystemData;
			if (!system)
			{
				return geometry;
			}

			for (const auto& body : std::span(system->bodyCinfos.data, system->bodyCinfos.size))
			{
				const auto body_contents = static_cast<int>(body.collisionFilterInfo);
				const auto contents = stops_shots ? body_contents : get_movement_contents(body_contents);
				if (!contents || !body.shape)
				{
					continue;
				}

				const auto complete = read_body(geometry, reader, body, [&](std::uint16_t, const std::uint32_t surface_flags)
				{
					return builder.get_material(contents, surface_flags);
				});
				if (!complete)
				{
					ZONETOOL_WARNING("clipmap: the shape of physics asset \"%s\" is not converted", asset->name);
				}
			}

			return to_game_units(std::move(geometry));
		}

		void add_static_model_shapes(shape_geometry& world, collision_builder& builder, const clipMap_t* asset)
		{
			std::unordered_map<const XModel*, shape_geometry> shapes;
			const auto& list = asset->staticModelCollisionModelList;
			const auto hull_count = world.hulls.size();
			const auto triangle_count = world.triangles.size();
			for (const auto index : std::span(list.staticModelIndex, list.numModels))
			{
				const auto& model = asset->staticModelList[index];
				if (!model.xmodel || model.unk1) // no physics body (0x140574CF0)
				{
					continue;
				}

				const auto* source = find_loaded(ASSET_TYPE_XMODEL, model.xmodel);
				if (!source->physicsAsset)
				{
					continue;
				}

				const auto [itr, inserted] = shapes.try_emplace(source);
				if (inserted) // shots hit the collision surfaces of the model
				{
					itr->second = read_physics_asset(builder, find_loaded(ASSET_TYPE_PHYSICSASSET, source->physicsAsset), !source->numCollSurfs);
				}

				append(world, itr->second, get_placement(model));
			}

			ZONETOOL_INFO("clipmap: %u static models, %zu physics assets add %zu hulls and %zu triangles", list.numModels, shapes.size(),
				world.hulls.size() - hull_count, world.triangles.size() - triangle_count);
		}

		void set_leaf(target::cLeaf_t& leaf, const collision_roots& roots, const brush_tree& brushes)
		{
			leaf.firstCollAabbIndex = roots.first;
			leaf.collAabbCount = roots.count;
			leaf.brushContents = brushes.contents;
			leaf.terrainContents = roots.contents;
			leaf.leafBrushNode = brushes.root;

			auto bounds = brushes.bounds;
			if (!roots.bounds.empty())
			{
				bounds.include(roots.bounds);
			}

			if (!bounds.empty())
			{
				set_bounds(leaf.bounds, bounds);
			}
		}

		bool inside_glass_piece(const collision_triangle& tri, const std::vector<fxworld::glass_piece_bounds>& pieces)
		{
			constexpr auto margin = 4.0f;
			const vec3 centroid
			{
				(tri.verts[0][0] + tri.verts[1][0] + tri.verts[2][0]) / 3.0f,
				(tri.verts[0][1] + tri.verts[1][1] + tri.verts[2][1]) / 3.0f,
				(tri.verts[0][2] + tri.verts[1][2] + tri.verts[2][2]) / 3.0f,
			};

			for (const auto& piece : pieces)
			{
				if (std::abs(centroid[0] - piece.mid_point[0]) <= piece.half_size[0] + margin
					&& std::abs(centroid[1] - piece.mid_point[1]) <= piece.half_size[1] + margin
					&& std::abs(centroid[2] - piece.mid_point[2]) <= piece.half_size[2] + margin)
				{
					return true;
				}
			}

			return false;
		}

		void add_glass_brushes(collision_shape& world, collision_builder& builder, const std::vector<fxworld::glass_piece_bounds>& pieces)
		{
			std::erase_if(world.triangles, [&](const collision_triangle& tri)
			{
				return (builder.materials[tri.material].contents & target::CONTENTS_GLASS) != 0 && inside_glass_piece(tri, pieces);
			});

			const auto material = builder.get_material(collision_material
			{
				.contents = static_cast<int>(target::CONTENTS_GLASS),
				.surface_flags = static_cast<int>(target::SURF_TYPE_GLASS << 20),
			});

			for (const auto& piece : pieces)
			{
				box bounds;
				for (auto axis = 0; axis < 3; axis++)
				{
					bounds.min[axis] = piece.mid_point[axis] - piece.half_size[axis];
					bounds.max[axis] = piece.mid_point[axis] + piece.half_size[axis];
				}

				auto& brush = world.brushes.emplace_back(make_brush(piece.points).value_or(make_box_brush(bounds)));
				brush.contents = static_cast<int>(target::CONTENTS_GLASS);
				brush.material = material;
				brush.glass_piece = static_cast<std::uint16_t>(piece.piece_index + 1);
			}

			ZONETOOL_INFO("clipmap: generated %zu breakable glass brushes", pieces.size());
		}

		box get_spawn_bounds(const MapEnts* ents)
		{
			box bounds;
			if (ents)
			{
				for (const auto& spawn : std::span(ents->spawnList.spawns, ents->spawnList.spawnsCount))
				{
					bounds.include(vec3{spawn.origin[0], spawn.origin[1], spawn.origin[2]});
				}
			}

			return bounds;
		}

		void remove_unreachable_clip(const collision_builder& builder, collision_shape& world, const MapEnts* ents) // vista trees and rocks
		{
			auto reachable = get_spawn_bounds(ents);
			if (reachable.empty())
			{
				return;
			}

			reachable.expand(8192.0f);
			const auto removed = std::erase_if(world.triangles, [&](const collision_triangle& triangle)
			{
				const auto bounds = triangle_bounds(triangle);
				const auto stops_shots = (builder.materials[triangle.material].contents & (PHYSICS_CONTENTS_SOLID | PHYSICS_CONTENTS_GLASS | PHYSICS_CONTENTS_VEHICLE)) != 0;
				return !stops_shots && (bounds.min[0] > reachable.max[0] || bounds.max[0] < reachable.min[0]
					|| bounds.min[1] > reachable.max[1] || bounds.max[1] < reachable.min[1]);
			});
			ZONETOOL_INFO("clipmap: %zu player clip triangles are more than 8192 units away from every spawn point and left out", removed);
		}

		target::clipMap_t* convert(clipMap_t* asset, MapEnts* ents, std::vector<target::world_triangle>& physics_triangles,
			utils::memory::allocator& allocator)
		{
			auto* new_asset = allocator.allocate<target::clipMap_t>();
			new_asset->name = allocator.duplicate_string(convert_map_name(asset->name));
			new_asset->isInUse = 1;

			collision_builder builder;
			auto geometry = read_world_shape(builder, asset);
			add_static_model_shapes(geometry, builder, asset);
			auto world = builder.make_shape(std::move(geometry));
			const auto& glass_pieces = fxworld::glass_pieces();
			if (!glass_pieces.empty())
			{
				add_glass_brushes(world, builder, glass_pieces);
			}

			auto models = read_entity_shapes(builder, ents);
			builder.add_mantle_flags(world.triangles);
			for (auto& model : models)
			{
				builder.add_mantle_flags(model.triangles);
			}

			std::vector<collision_model> shot_models;
			auto collision = build_collision(builder, world, models);
			if (!has_addressable_verts(collision.output))
			{
				const auto vert_count = collision.output.verts.size();
				const auto shot_triangles = extract_shot_triangles(builder, world.triangles);
				shot_models = dump_collision_models(std::filesystem::path(asset->name).stem().string() + "_collision", shot_triangles, builder.materials);
				for (const auto& triangle : shot_triangles)
				{
					physics_triangles.push_back({triangle.verts, triangle.material});
				}

				collision = build_collision(builder, world, models);
				ZONETOOL_INFO("clipmap: moved %zu shot triangles to %zu models, %zu of %zu verts are left", shot_triangles.size(), shot_models.size(),
					collision.output.verts.size(), vert_count);
			}

			if (!has_addressable_verts(collision.output))
			{
				remove_unreachable_clip(builder, world, ents);
				collision = build_collision(builder, world, models);
			}

			if (!has_addressable_verts(collision.output))
			{
				throw std::runtime_error("clipmap: collision vertices exceed the H1 vertex segment range");
			}

			brush_writer brushes;
			const auto world_brushes = brushes.add(world.brushes);
			std::vector<brush_tree> model_brushes;
			for (const auto& model : models)
			{
				model_brushes.push_back(brushes.add(model.brushes));
			}

			auto& info = new_asset->info;
			brushes.write(info, allocator);

			info.numMaterials = static_cast<unsigned int>(builder.materials.size());
			info.materials = allocator.allocate_array<target::ClipMaterial>(builder.materials.size());
			for (auto i = 0u; i < builder.materials.size(); i++)
			{
				info.materials[i].name = allocator.duplicate_string(std::format("iw7_collision_{}", i));
				info.materials[i].contents = builder.materials[i].contents;
				info.materials[i].surfaceFlags = builder.materials[i].surface_flags;
			}

			const auto& output = collision.output;
			info.pCollisionTree.aabbTreeCount = static_cast<int>(output.aabb_trees.size());
			info.pCollisionTree.aabbTrees = copy_vector(output.aabb_trees, allocator);

			info.pCollisionData.vertCount = static_cast<unsigned int>(output.verts.size());
			info.pCollisionData.verts = reinterpret_cast<target::vec3_t*>(copy_vector(output.verts, allocator));
			info.pCollisionData.triCount = static_cast<int>(output.tri_verts.size());
			info.pCollisionData.triIndices = copy_vector(output.tri_indices, allocator);
			info.pCollisionData.triEdgeIsWalkable = make_walkable_edges(output, allocator);
			info.pCollisionData.partitionCount = static_cast<int>(output.partitions.size());
			info.pCollisionData.partitions = copy_vector(output.partitions, allocator);

			convert_static_models(asset, shot_models, info, allocator);
			new_asset->pInfo = &new_asset->info;

			new_asset->numNodes = 1;
			new_asset->nodes = allocator.allocate_array<target::cNode_t>(1);
			new_asset->nodes[0].plane = &info.planes[0];
			new_asset->nodes[0].children[0] = -2;
			new_asset->nodes[0].children[1] = -2;

			new_asset->numLeafs = 2;
			new_asset->leafs = allocator.allocate_array<target::cLeaf_t>(2);
			set_leaf(new_asset->leafs[1], collision.world, world_brushes);

			auto matching_models = 0u;
			auto shaped_models = 0u;
			new_asset->numSubModels = std::max(1u, ents ? ents->numSubModels : 1u);
			new_asset->cmodels = allocator.allocate_array<target::cmodel_t>(new_asset->numSubModels);
			for (auto i = 0u; i < models.size(); i++)
			{
				auto& cmodel = new_asset->cmodels[i];
				const auto& bounds = ents->cmodels[i].bounds;
				std::memcpy(&cmodel.bounds, &bounds, sizeof(cmodel.bounds));
				cmodel.radius = ents->cmodels[i].radius;
				if (!i || (models[i].triangles.empty() && models[i].brushes.empty()))
				{
					continue;
				}

				set_leaf(cmodel.leaf, collision.models[i], model_brushes[i]);
				shaped_models++;
				matching_models += std::abs(cmodel.leaf.bounds.midPoint[0] - bounds.midPoint[0]) < 2.0f
					&& std::abs(cmodel.leaf.bounds.midPoint[2] - bounds.midPoint[2]) < 2.0f;
			}

			ZONETOOL_INFO("clipmap: %u of %u brush model shapes match their cmodel bounds", matching_models, shaped_models);

			new_asset->mapEnts = allocator.allocate<target::MapEnts>();
			new_asset->mapEnts->name = ents ? ents->name : asset->name;

			new_asset->stageCount = asset->stageCount;
			new_asset->stages = allocator.allocate_array<target::Stage>(asset->stageCount);
			for (auto i = 0u; i < asset->stageCount; i++)
			{
				new_asset->stages[i].name = asset->stages[i].name;
				std::memcpy(new_asset->stages[i].origin, asset->stages[i].origin, sizeof(new_asset->stages[i].origin));
				new_asset->stages[i].triggerIndex = asset->stages[i].triggerIndex;
				new_asset->stages[i].sunPrimaryLightIndex = asset->stages[i].sunPrimaryLightIndex;
				new_asset->stages[i].radiometricScale = get_radiometric_scale(asset, i);
			}

			new_asset->checksum = asset->checksum;

			const auto& world_bounds = new_asset->leafs[1].bounds;
			ZONETOOL_INFO("clipmap \"%s\": %zu world triangles, %zu brush models, %zu materials, %zu aabb nodes, %zu partitions, %zu verts",
				asset->name, world.triangles.size(), models.size(), builder.materials.size(), output.aabb_trees.size(),
				output.partitions.size(), output.verts.size());
			ZONETOOL_INFO("clipmap: %u brushes with %u sides and %u edges, %u brush nodes, %d planes, %u hulls are too complex for a brush",
				info.bCollisionData.numBrushes, info.bCollisionData.numBrushSides, info.bCollisionData.numBrushEdges,
				info.bCollisionTree.leafbrushNodesCount, info.planeCount, builder.complex_hulls);
			if (builder.flat_hulls)
			{
				ZONETOOL_WARNING("clipmap: %u flat hulls have no collision", builder.flat_hulls);
			}

			ZONETOOL_INFO("clipmap: world collision center (%g %g %g), half size (%g %g %g)", world_bounds.midPoint[0], world_bounds.midPoint[1],
				world_bounds.midPoint[2], world_bounds.halfSize[0], world_bounds.halfSize[1], world_bounds.halfSize[2]);
			return new_asset;
		}

		xsk::gsc::iw7::context& source_tokens()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::iw7::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		xsk::gsc::h1::context& target_tokens()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::string_view next_token(const std::string_view source, std::size_t& pos)
		{
			while (pos < source.size() && std::isspace(static_cast<unsigned char>(source[pos])))
			{
				pos++;
			}

			if (pos >= source.size())
			{
				return {};
			}

			const auto begin = pos;
			if (source[pos] == '"')
			{
				const auto end = source.find('"', pos + 1);
				pos = end == std::string_view::npos ? source.size() : end + 1;
				return source.substr(begin, pos - begin);
			}

			if (source[pos] == '{' || source[pos] == '}')
			{
				return source.substr(pos++, 1);
			}

			while (pos < source.size() && !std::isspace(static_cast<unsigned char>(source[pos])) && source[pos] != '"')
			{
				pos++;
			}

			return source.substr(begin, pos - begin);
		}

		std::string_view unquote(const std::string_view token)
		{
			return token.size() >= 2 && token.front() == '"' ? token.substr(1, token.size() - 2) : token;
		}

		using game_modes::entity;

		std::vector<entity> read_entities(const MapEnts* asset)
		{
			std::vector<entity> entities;
			const std::string_view source(asset->entityString, std::strlen(asset->entityString));
			auto unknown_keys = 0u;
			std::size_t pos{};
			for (auto token = next_token(source, pos); !token.empty(); token = next_token(source, pos))
			{
				if (token != "{")
				{
					continue;
				}

				auto& values = entities.emplace_back();
				while (true)
				{
					auto peek = pos;
					const auto next = next_token(source, peek);
					if (next.empty() || next == "}")
					{
						pos = peek;
						break;
					}

					auto key = std::string(unquote(next_token(source, pos)));
					if (std::all_of(key.begin(), key.end(), [](const char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
					{
						const auto id = static_cast<std::uint32_t>(std::stoul(key));
						key = id ? source_tokens().token_name(id) : std::string(unquote(next_token(source, pos)));
					}

					const auto value = std::string(unquote(next_token(source, pos)));
					if (key.starts_with("_id_"))
					{
						unknown_keys++;
						continue;
					}

					values.emplace_back(std::move(key), value);
				}
			}

			if (unknown_keys)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u keys have no IW7 name", asset->name, unknown_keys);
			}

			return entities;
		}

		std::string write_token_entities(const std::vector<entity>& entities)
		{
			std::string result;
			for (const auto& values : entities)
			{
				result.append("{\n");
				for (const auto& [key, value] : values)
				{
					const auto id = target_tokens().token_id(key);
					result.append(id ? std::format("{} \"{}\"\n", id, value) : std::format("0 \"{}\" \"{}\"\n", key, value));
				}
				result.append("}\n");
			}

			return result;
		}

		std::string write_named_entities(const std::vector<entity>& entities)
		{
			std::string result;
			for (const auto& values : entities)
			{
				result.append("{\n");
				for (const auto& [key, value] : values)
				{
					result.append(std::format("\"{}\" \"{}\"\n", key, value));
				}
				result.append("}\n");
			}

			return result;
		}

		void convert_triggers(const MapTriggers& source, target::MapTriggers& converted, utils::memory::allocator& allocator)
		{
			converted.count = source.count;
			converted.models = allocator.allocate_array<target::TriggerModel>(source.count);
			auto winding_models = 0u;
			for (auto i = 0u; i < source.count; i++)
			{
				converted.models[i].contents = source.models[i].contents;
				converted.models[i].hullCount = source.models[i].hullCount;
				converted.models[i].firstHull = source.models[i].firstHull;
				winding_models += source.models[i].windingCount && !source.models[i].hullCount;
			}

			converted.hullCount = source.hullCount;
			converted.hulls = allocator.allocate_array<target::TriggerHull>(source.hullCount);
			for (auto i = 0u; i < source.hullCount; i++)
			{
				std::memcpy(&converted.hulls[i].bounds, &source.hulls[i].bounds, sizeof(converted.hulls[i].bounds));
				converted.hulls[i].contents = source.hulls[i].contents;
				converted.hulls[i].slabCount = source.hulls[i].slabCount;
				converted.hulls[i].firstSlab = source.hulls[i].firstSlab;
			}

			converted.slabCount = source.slabCount;
			converted.slabs = allocator.allocate_array<target::TriggerSlab>(source.slabCount);
			for (auto i = 0u; i < source.slabCount; i++)
			{
				std::memcpy(converted.slabs[i].dir, source.slabs[i].dir, sizeof(converted.slabs[i].dir));
				converted.slabs[i].midPoint = source.slabs[i].midPoint;
				converted.slabs[i].halfSize = source.slabs[i].halfSize;
			}

			if (winding_models)
			{
				ZONETOOL_WARNING("mapents: %u trigger models use only windings, H1 has no windings", winding_models);
			}
		}

		void convert_spawns(const SpawnPointRecordList& source, target::SpawnPointRecordList& converted, utils::memory::allocator& allocator)
		{
			converted.spawnsCount = source.spawnsCount;
			converted.spawns = allocator.allocate_array<target::SpawnPointEntityRecord>(source.spawnsCount);
			for (auto i = 0u; i < source.spawnsCount; i++)
			{
				const auto& spawn = source.spawns[i];
				auto& new_spawn = converted.spawns[i];
				new_spawn.index = spawn.index;
				const std::string name(game_modes::find_spawn_class(SL_ConvertToString(spawn.name)));
				new_spawn.name = static_cast<target::scr_string_t>(SL_GetString(name.data()));
				new_spawn.target = static_cast<target::scr_string_t>(spawn.target);
				new_spawn.script_noteworthy = static_cast<target::scr_string_t>(spawn.script_noteworthy);
				new_spawn.targetname = static_cast<target::scr_string_t>(SL_GetString(""));
				std::memcpy(new_spawn.origin, spawn.origin, sizeof(new_spawn.origin));
				std::memcpy(new_spawn.angles, spawn.angles, sizeof(new_spawn.angles));
			}
		}

		target::MapEnts* convert_map_ents(const MapEnts* asset, const std::vector<entity>& entities, utils::memory::allocator& allocator)
		{
			auto* new_asset = allocator.allocate<target::MapEnts>();
			new_asset->name = allocator.duplicate_string(convert_map_name(asset->name));

			const auto entity_string = write_token_entities(entities);
			new_asset->entityString = allocator.duplicate_string(entity_string);
			new_asset->numEntityChars = static_cast<int>(entity_string.size());

			convert_triggers(asset->trigger, new_asset->trigger, allocator);
			convert_spawns(asset->spawnList, new_asset->spawnList, allocator);

			client_triggers::convert(asset, new_asset, allocator);
			if (asset->splineList.splineCount)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u splines are not converted", asset->name, asset->splineList.splineCount);
			}

			ZONETOOL_INFO("mapents \"%s\": %zu entities, %u triggers, %u spawns", asset->name, entities.size(), asset->trigger.count,
				asset->spawnList.spawnsCount);
			return new_asset;
		}
	}

	void dump(clipMap_t* asset)
	{
		pending_clipmap = asset;
	}

	void dump_map_ents(MapEnts* asset)
	{
		pending_map_ents = asset;
	}

	namespace
	{
		constexpr const char* level_net_const_string_tags[target::NETCONSTSTRINGTYPE_ASSET_COUNT]
		{
			"mdl", "mat", "rmb", "veh", "vfx", "loc", "snd", "sbx", "snl", "shk", "mnu", "tag",
			"hic", "nps", "mic", "sel", "wep", "att", "hnt", "anm", "fxt", "acl", "lui", "lsr",
		};

		constexpr const char* gametype_models[]
		{
			"com_bomb_objective",
			"com_bomb_objective_d",
			"com_cellphone_on",
			"com_plasticcase_beige_big",
			"h1_flag_mp_ctf_arab_blue",
			"h1_flag_mp_ctf_arab_red",
			"laptop_toughbook_01_open",
		};

		struct scriptable_visual
		{
			XModel* model;
			XAnimParts* animation;
			const char* sound;
		};

		scriptable_visual find_scriptable_visual(const ScriptableDef* def)
		{
			scriptable_visual result{};
			for (auto p = 0u; def && def->parts && p < def->numParts; p++)
			{
				const auto& part = def->parts[p];
				if (!part.states || !part.numStates)
				{
					continue;
				}

				const auto& state = part.states[0].base;
				for (auto e = 0u; state.events && e < state.numEvents; e++)
				{
					const auto& event = state.events[e];
					if (event.type == Scriptable_EventType_Model && !result.model)
					{
						result.model = event.data.model.model;
					}
					else if (event.type == Scriptable_EventType_Animation && !result.animation)
					{
						result.animation = event.data.animation.animation;
					}
					else if (event.type == Scriptable_EventType_Sound && !result.sound && event.data.sound.soundAlias && *event.data.sound.soundAlias)
					{
						result.sound = event.data.sound.soundAlias;
					}
				}
			}

			return result;
		}

		std::string format_vec3(const float* value)
		{
			return std::format("{} {} {}", value[0], value[1], value[2]);
		}

		std::unordered_set<unsigned int> append_scriptable_models(const MapEnts* ents, std::vector<entity>& entities)
		{
			const auto& scriptables = ents->scriptableMapEnts;
			std::unordered_set<unsigned int> converted_instances;
			auto converted = 0u;
			auto animated = 0u;
			for (auto i = 0u; scriptables.instances && i < scriptables.totalInstanceCount; i++)
			{
				const auto& context = scriptables.instances[i].contextHeader.context;
				const auto visual = find_scriptable_visual(context.def);
				if (!visual.model || !visual.model->name)
				{
					continue;
				}

				xmodel::dump_used(visual.model->name);
				entity model_entity = {
					{"classname", "script_model"},
					{"model", visual.model->name},
					{"origin", format_vec3(context.initialOrigin)},
					{"angles", format_vec3(context.initialAngles)},
				};

				if (visual.animation && visual.animation->name && xanim::dump_used(visual.animation->name))
				{
					model_entity.emplace_back("targetname", "iw7_scriptable_anim");
					model_entity.emplace_back("script_noteworthy", visual.animation->name);
					if (visual.sound && sound::dump_used(visual.sound))
					{
						model_entity.emplace_back("script_sound", visual.sound);
					}
					animations.insert(visual.animation->name);
					animated++;
				}

				entities.push_back(std::move(model_entity));
				converted_instances.insert(i);
				converted++;
			}

			ZONETOOL_INFO("mapents: %u of %u scriptable instances converted to script_model, %u animated", converted, scriptables.totalInstanceCount, animated);
			return converted_instances;
		}

		std::string quat_to_angles(const vec4_t& quat)
		{
			const auto x = quat[0];
			const auto y = quat[1];
			const auto z = quat[2];
			const auto w = quat[3];

			float axis[3][3];
			axis[0][0] = 1.0f - 2.0f * (y * y + z * z);
			axis[0][1] = 2.0f * (x * y + z * w);
			axis[0][2] = 2.0f * (x * z - y * w);
			axis[1][0] = 2.0f * (x * y - z * w);
			axis[1][1] = 1.0f - 2.0f * (x * x + z * z);
			axis[1][2] = 2.0f * (y * z + x * w);
			axis[2][0] = 2.0f * (x * z + y * w);
			axis[2][1] = 2.0f * (y * z - x * w);
			axis[2][2] = 1.0f - 2.0f * (x * x + y * y);

			vec3_t angles{};
			AxisToAngles(axis, angles);
			return format_vec3(angles);
		}

		void append_dynent_models(const MapEnts* ents, const std::unordered_set<unsigned int>& converted_instances, std::vector<entity>& entities)
		{
			std::map<int, unsigned int> converted;
			for (auto list = 0; list < 2; list++)
			{
				for (auto i = 0; ents->dynEntDefList[list] && i < ents->dynEntCount[list]; i++)
				{
					const auto& def = ents->dynEntDefList[list][i];
					if (!def.baseModel || !def.baseModel->name)
					{
						continue;
					}

					if (!list && dynents::is_prop(i))
					{
						continue;
					}

					if (def.type == DYNENT_TYPE_SCRIPTABLEINST && def.instanceIndex >= 0 && converted_instances.contains(def.instanceIndex))
					{
						continue;
					}

					xmodel::dump_used(def.baseModel->name);
					entities.push_back({
						{"classname", "script_model"},
						{"model", def.baseModel->name},
						{"origin", format_vec3(def.initialPose.origin)},
						{"angles", quat_to_angles(def.initialPose.quat)},
					});
					converted[def.type]++;
				}
			}

			for (const auto& [type, count] : converted)
			{
				ZONETOOL_WARNING("mapents: %u dynents of type %d converted to static script_model, IW7 has no H1 physics preset for them", count, type);
			}
		}

		void dump_level_net_const_strings(const std::vector<entity>& entities)
		{
			auto models = scriptfile::script_models();
			models.insert(std::begin(gametype_models), std::end(gametype_models));
			for (const auto& ent : entities)
			{
				for (const auto& [key, value] : ent)
				{
					if (key == "model" && !value.empty() && !value.starts_with('*'))
					{
						models.insert(value);
					}
				}
			}

			std::vector<const char*> model_list;
			for (const auto& model : models)
			{
				model_list.push_back(model.data());
			}

			for (auto type = 0; type < target::NETCONSTSTRINGTYPE_ASSET_COUNT; type++)
			{
				const auto name = std::format("ncs_{}_level", level_net_const_string_tags[type]);

				target::NetConstStrings asset{};
				asset.name = name.data();
				asset.stringType = static_cast<target::NetConstStringType>(type);
				asset.sourceType = target::NETCONSTSTRINGSOURCE_MAP;
				if (type == target::NETCONSTSTRINGTYPE_XMODEL)
				{
					asset.entryCount = static_cast<unsigned int>(model_list.size());
					asset.stringList = model_list.data();
				}

				target::net_const_strings::dump(&asset);
				add_csv_row("netconststrings", name);
			}
		}
	}

	float get_radiometric_scale(const clipMap_t* asset, const std::uint32_t stage)
	{
		const auto scale = asset && stage < asset->stageCount ? asset->stages[stage].luminanceScale : 0.0f;
		return scale > 0.0f ? scale : 0.001f;
	}

	std::vector<std::string> scriptable_animations()
	{
		return {animations.begin(), animations.end()};
	}

	void finish()
	{
		animations.clear();
		auto* ents = pending_map_ents ? pending_map_ents : pending_clipmap ? pending_clipmap->mapEnts : nullptr;
		utils::memory::allocator allocator;

		std::vector<target::world_triangle> physics_triangles;
		auto* converted = pending_clipmap ? convert(pending_clipmap, ents, physics_triangles, allocator) : nullptr;
		const auto path_nodes = aipaths::finish(converted);
		if (converted && ents)
		{
			dynents::convert(ents, converted, allocator);
		}

		std::vector<entity> entities;
		if (ents && ents->entityString)
		{
			entities = read_entities(ents);
			const auto converted_instances = append_scriptable_models(ents, entities);
			append_dynent_models(ents, converted_instances, entities);
			game_modes::convert_entities(entities, ents->trigger);
			for (const auto& origin : path_nodes)
			{
				entities.push_back({{"classname", "node_pathnode"}, {"origin", format_vec3(origin.data())}, {"angles", "0 0 0"}});
			}

			auto* converted_ents = convert_map_ents(ents, entities, allocator);
			target::map_ents::dump(converted_ents);
			add_csv_row("map_ents", converted_ents->name);
			dump_level_net_const_strings(entities);
		}

		if (converted)
		{
			target::clip_map::dump(converted);
			add_csv_row("col_map_mp", converted->name);

			const auto named_entities = write_named_entities(entities);
			auto* physworld = target::phys_world::generate(converted, named_entities.data(), allocator, physics_triangles);
			target::phys_world::dump(physworld);
			add_csv_row("phys_worldmap", physworld->name);
		}

		pending_clipmap = nullptr;
		pending_map_ents = nullptr;
	}
}
