#include <std_include.hpp>
#include "clipmap.hpp"
#include "aipaths.hpp"
#include "glass.hpp"
#include "clipmap/clip_source.hpp"
#include "clipmap/collision_tree.hpp"
#include "clipmap/dynents.hpp"
#include "clipmap/script_clips.hpp"
#include "clipmap/static_models.hpp"
#include "clipmap/surface_flags.hpp"

#include <h1/assets/clipmap.hpp>
#include <h1/assets/physworld.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		namespace shared_paths = zonetool::iw7::converter::h1::aipaths;

		constexpr std::uint32_t mantle_contents = target::CONTENTS_SOLID | target::CONTENTS_GLASS | target::CONTENTS_PLAYERCLIP;
		constexpr std::uint32_t mantle_flags = target::SURF_FLAG_MANTLEON | target::SURF_FLAG_MANTLEOVER;

		struct brush_face
		{
			vec3 normal;
			std::uint16_t material;
		};

		using brush_faces = std::vector<brush_face>;

		struct shape_build
		{
			shared::collision_shape shape;
			std::vector<brush_faces> faces; // one for each brush
		};

		bool is_steep(const vec3& normal)
		{
			return std::abs(normal[2]) < 0.7f;
		}

		vec3 triangle_normal(const std::array<vec3, 3>& verts)
		{
			const auto normal = shared::cross(shared::operator-(verts[1], verts[0]), shared::operator-(verts[2], verts[0]));
			const auto size = shared::length(normal);
			return size > 0.0f ? shared::scale_point(normal, 1.0f / size) : vec3{0.0f, 0.0f, 1.0f};
		}

		std::uint32_t get_mantle_flags(const std::uint32_t flags)
		{
			return flags & mantle_flags ? flags & mantle_flags : static_cast<std::uint32_t>(target::SURF_FLAG_MANTLEON);
		}

		bool can_mantle(const std::uint32_t contents, const std::uint32_t flags, const vec3& normal)
		{
			return (contents & mantle_contents) && !(flags & target::SURF_FLAG_LADDER) && is_steep(normal);
		}

		void add_face(std::vector<shared::collision_triangle>& output, const source_solid& solid, const iw7::convex::face& face, const std::uint16_t material)
		{
			for (auto i = 1u; i + 1 < face.indices.size(); i++)
			{
				std::array verts{solid.hull.vertices[face.indices[0]], solid.hull.vertices[face.indices[i]], solid.hull.vertices[face.indices[i + 1]]};
				if (shared::dot(triangle_normal(verts), {face.p[0], face.p[1], face.p[2]}) < 0.0f)
				{
					std::swap(verts[1], verts[2]);
				}

				output.push_back({verts, material});
			}
		}

		void add_solid(shape_build& build, material_table& materials, const source_solid& solid)
		{
			const auto contents = convert_contents(solid.contents);
			if (!contents)
			{
				return;
			}

			auto brush = shared::make_brush(solid.hull.vertices);
			brush_faces faces;
			brush_faces mantle_faces;
			auto has_mantle = false;
			for (auto i = 0u; i < solid.hull.faces.size(); i++)
			{
				const auto& face = solid.hull.faces[i];
				const vec3 normal{face.p[0], face.p[1], face.p[2]};
				const auto flags = convert_surface_flags(solid.face_flags[i]);
				const auto mantle = can_mantle(contents, flags, normal);
				if (brush)
				{
					faces.push_back({normal, materials.get({static_cast<int>(contents), static_cast<int>(flags)})});
					mantle_faces.push_back({normal, materials.get({static_cast<int>(target::CONTENTS_MANTLE),
						static_cast<int>(mantle ? get_mantle_flags(flags) : 0u)})});
					has_mantle |= mantle;
					continue;
				}

				const auto face_contents = contents | (mantle ? target::CONTENTS_MANTLE : 0u);
				const auto face_flags = flags | (mantle ? get_mantle_flags(flags) : 0u);
				add_face(build.shape.triangles, solid, face, materials.get({static_cast<int>(face_contents), static_cast<int>(face_flags)}));
			}

			if (!brush)
			{
				return;
			}

			if (has_mantle) // a second volume, as in stock maps
			{
				auto volume = *brush;
				volume.contents = static_cast<int>(target::CONTENTS_MANTLE);
				volume.material = mantle_faces.front().material;
				build.shape.brushes.push_back(std::move(volume));
				build.faces.push_back(std::move(mantle_faces));
			}

			brush->contents = static_cast<int>(contents);
			brush->material = faces.front().material;
			build.shape.brushes.push_back(std::move(*brush));
			build.faces.push_back(std::move(faces));
		}

		shape_build make_shape(const source_shape& source, material_table& materials)
		{
			shape_build build;
			for (const auto& solid : source.solids)
			{
				add_solid(build, materials, solid);
			}

			for (const auto& triangle : source.triangles)
			{
				auto contents = convert_contents(triangle.contents);
				auto flags = convert_surface_flags(triangle.flags);
				if (!contents)
				{
					continue;
				}

				if (can_mantle(contents, flags, triangle_normal(triangle.verts)))
				{
					contents |= target::CONTENTS_MANTLE;
					flags |= get_mantle_flags(flags);
				}

				build.shape.triangles.push_back({triangle.verts, materials.get({static_cast<int>(contents), static_cast<int>(flags)})});
			}

			return build;
		}

		shared::box points_bounds(const std::vector<vec3>& points)
		{
			shared::box bounds;
			for (const auto& point : points)
			{
				bounds.include(point);
			}

			return bounds;
		}

		bool is_inside(const shared::box& bounds, const vec3& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (point[axis] < bounds.min[axis] || point[axis] > bounds.max[axis])
				{
					return false;
				}
			}

			return true;
		}

		void remove_pane_shapes(source_shape& world, const std::vector<glass::piece_bounds>& pieces)
		{
			std::vector<shared::box> panes;
			for (const auto& piece : pieces)
			{
				panes.push_back(points_bounds(piece.points));
				panes.back().expand(4.0f);
			}

			const auto in_pane = [&](const std::uint32_t contents, const vec3& center)
			{
				return (contents & target::CONTENTS_GLASS) && std::ranges::any_of(panes, [&](const auto& pane) { return is_inside(pane, center); });
			};

			const auto solids = std::erase_if(world.solids, [&](const source_solid& solid)
			{
				return in_pane(solid.contents, points_bounds(solid.hull.vertices).center());
			});
			const auto triangles = std::erase_if(world.triangles, [&](const source_triangle& triangle)
			{
				return in_pane(triangle.contents, shared::triangle_bounds({triangle.verts, 0}).center());
			});
			ZONETOOL_INFO("clipmap: %zu glass panes replace %zu brushes and %zu triangles", pieces.size(), solids, triangles);
		}

		void add_pane_brushes(shape_build& world, material_table& materials, const std::vector<glass::piece_bounds>& pieces)
		{
			const auto material = materials.get({target::CONTENTS_GLASS, target::SURF_FLAG_GLASS});
			for (const auto& piece : pieces)
			{
				auto brush = shared::make_brush(piece.points).value_or(shared::make_box_brush(points_bounds(piece.points)));
				brush.contents = target::CONTENTS_GLASS;
				brush.material = material;
				brush.glass_piece = static_cast<std::uint16_t>(piece.piece_index + 1);
				world.shape.brushes.push_back(std::move(brush));
				world.faces.emplace_back();
			}
		}

		std::uint16_t find_material(const brush_faces& faces, const vec3& normal)
		{
			return std::ranges::max_element(faces, {}, [&](const brush_face& face) { return shared::dot(face.normal, normal); })->material;
		}

		void set_side_materials(target::ClipInfo& info, const std::vector<brush_faces>& faces)
		{
			for (auto i = 0u; i < faces.size(); i++)
			{
				if (faces[i].empty())
				{
					continue;
				}

				auto& brush = info.bCollisionData.brushes[i];
				for (auto axial = 0; axial < 6; axial++)
				{
					vec3 normal{};
					normal[axial >> 1] = axial & 1 ? 1.0f : -1.0f;
					brush.axialMaterialNum[axial & 1][axial >> 1] = static_cast<short>(find_material(faces[i], normal));
				}

				for (auto& side : std::span(brush.sides, brush.numsides))
				{
					const auto& normal = info.planes[side.planeIndex].normal;
					side.materialNum = find_material(faces[i], {normal[0], normal[1], normal[2]});
				}
			}
		}

		void set_leaf(target::cLeaf_t& leaf, const shared::collision_roots& roots, const shared::brush_tree& brushes)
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
				shared::set_bounds(leaf.bounds, bounds);
			}
		}

		std::size_t count_verts(const std::vector<shared::collision_triangle>& triangles)
		{
			std::set<vec3> verts;
			for (const auto& triangle : triangles)
			{
				verts.insert(triangle.verts.begin(), triangle.verts.end());
			}

			return verts.size();
		}

		class clipmap_builder
		{
		public:
			clipmap_builder(const map_source& source, utils::memory::allocator& allocator)
				: source_(source), allocator_(allocator)
			{
				this->read_world();
				this->read_brush_models();
				this->read_static_models();
			}

			target::clipMap_t* build()
			{
				auto* asset = this->allocator_.allocate<target::clipMap_t>();
				asset->name = this->allocator_.duplicate_string(bsp_name(this->source_));
				asset->isInUse = 1;
				asset->pInfo = &asset->info;
				asset->checksum = this->source_.clip_map->checksum;
				asset->mapEnts = this->allocator_.allocate<target::MapEnts>();
				asset->mapEnts->name = asset->name;

				auto& info = asset->info;
				this->write_materials(info);
				write_static_models(this->placed_models_, info, this->allocator_);

				triangle_tree tree(this->materials_.materials());
				shared::brush_writer brushes;
				std::vector<brush_faces> faces;
				std::vector<std::pair<shared::collision_roots, shared::brush_tree>> roots;
				for (const auto& model : this->models_)
				{
					roots.emplace_back(tree.add(model.shape.triangles), brushes.add(model.shape.brushes));
					faces.insert(faces.end(), model.faces.begin(), model.faces.end());
				}

				if (!tree.has_addressable_verts())
				{
					throw std::runtime_error(std::format("clipmap: {} collision vertices exceed the H1 vertex segment range", tree.vert_count()));
				}

				if (faces.size() > std::numeric_limits<std::uint16_t>::max())
				{
					throw std::runtime_error(std::format("clipmap: {} brushes, H1 has 16 bits for their index", faces.size()));
				}

				tree.write(info, this->allocator_);
				brushes.write(info, this->allocator_);
				set_side_materials(info, faces);

				asset->numNodes = 1;
				asset->nodes = this->allocator_.allocate<target::cNode_t>();
				asset->nodes->plane = info.planes;
				std::ranges::fill(asset->nodes->children, static_cast<short>(-2)); // leaf 1
				asset->numLeafs = 2;
				asset->leafs = this->allocator_.allocate_array<target::cLeaf_t>(asset->numLeafs);
				set_leaf(asset->leafs[1], roots[0].first, roots[0].second);
				this->write_brush_models(asset, roots);

				write_dynents(this->source_, asset, this->allocator_);

				asset->stageCount = 1;
				asset->stages = this->allocator_.allocate<target::Stage>();
				asset->stages->name = "stage 0";
				asset->stages->triggerIndex = 1024;
				asset->stages->sunPrimaryLightIndex = 1;
				asset->stages->radiometricScale = 0.001f;

				ZONETOOL_INFO("clipmap \"%s\": %u brushes, %d triangles, %zu verts, %u brush models, %u materials, %u static models", asset->name,
					info.bCollisionData.numBrushes, info.pCollisionData.triCount, tree.vert_count(), asset->numSubModels, info.numMaterials,
					info.sCollisionData.numStaticModels);
				return asset;
			}

			std::vector<shared_paths::sight_triangle> sight_blockers() const // solids that are not in the triangle tree
			{
				std::vector<shared_paths::sight_triangle> result;
				const auto add = [&](const vec3& a, const vec3& b, const vec3& c)
				{
					result.push_back({a, shared::operator-(b, a), shared::operator-(c, a)});
				};

				for (const auto& solid : this->world_solids_)
				{
					for (const auto& face : solid.hull.faces)
					{
						for (std::size_t i = 2; i < face.indices.size(); i++)
						{
							add(solid.hull.vertices[face.indices[0]], solid.hull.vertices[face.indices[i - 1]], solid.hull.vertices[face.indices[i]]);
						}
					}
				}

				for (const auto& triangle : this->placed_triangles_)
				{
					if (this->materials_.materials()[triangle.material].contents & target::CONTENTS_SOLID)
					{
						add(triangle.verts[0], triangle.verts[1], triangle.verts[2]);
					}
				}

				return result;
			}

			target::PhysWorld* build_physics(target::clipMap_t* asset)
			{
				std::vector<target::world_triangle> triangles;
				for (const auto& triangle : this->placed_triangles_)
				{
					triangles.push_back({triangle.verts, triangle.material});
				}

				return target::phys_world::generate(asset, iw7::map_entities::write(this->entities_).data(), this->allocator_, triangles);
			}

		private:
			const map_source& source_;
			utils::memory::allocator& allocator_;
			std::vector<iw7::map_entities::entity> entities_;
			material_table materials_;
			std::vector<shape_build> models_; // 0 is the world
			std::vector<shared::box> model_bounds_;
			std::vector<placed_collision_model> placed_models_;
			std::vector<shared::collision_triangle> placed_triangles_;
			std::vector<source_solid> world_solids_;

			void read_world()
			{
				auto shape = read_world_shape(this->source_.clip_map);
				add_script_clips(this->source_, shape);
				const auto pieces = glass::pieces(this->source_);
				remove_pane_shapes(shape, pieces);
				std::ranges::copy_if(shape.solids, std::back_inserter(this->world_solids_), [](const source_solid& solid)
				{
					return convert_contents(solid.contents) & target::CONTENTS_SOLID;
				});
				this->models_.push_back(make_shape(shape, this->materials_));
				add_pane_brushes(this->models_[0], this->materials_, pieces);
			}

			void read_brush_models()
			{
				const auto* clip_map = this->source_.clip_map;
				const auto classes = brush_model_classes(this->source_);
				std::vector<source_shape> shapes(clip_map->numSubModels);
				for (auto i = 0u; i < clip_map->numSubModels; i++)
				{
					const auto& model = clip_map->cmodels[i];
					auto& bounds = this->model_bounds_.emplace_back();
					bounds.include(vec3{model.mins[0], model.mins[1], model.mins[2]});
					bounds.include(vec3{model.maxs[0], model.maxs[1], model.maxs[2]});
					if (i && classes[i] == "script_brushmodel")
					{
						shapes[i] = read_model_shape(clip_map, i);
					}
				}

				this->entities_ = read_entities(this->source_);
				for (const auto& [model, part, offset] : iw7::map_entities::join_bomb_clips(this->entities_))
				{
					append_moved(shapes[model], shapes[part], offset);
					auto moved = this->model_bounds_[part];
					for (auto axis = 0; axis < 3; axis++)
					{
						moved.min[axis] += offset[axis];
						moved.max[axis] += offset[axis];
					}

					this->model_bounds_[model].include(moved);
				}

				for (auto i = 1u; i < shapes.size(); i++)
				{
					this->models_.push_back(make_shape(shapes[i], this->materials_));
				}
			}

			void read_static_models()
			{
				auto& world = this->models_[0].shape.triangles;
				if (!this->has_addressable_verts())
				{
					this->remove_unreachable_clip();
				}

				const auto world_count = world.size();
				const auto used = count_verts(world);
				for (std::size_t max_verts = 310000;; max_verts -= 20000) // of 326656, some partitions repeat their verts
				{
					const auto budget = used < max_verts ? max_verts - used : 0;
					auto models = make_static_models(this->source_, this->materials_, budget);
					world.resize(world_count);
					world.insert(world.end(), models.world.begin(), models.world.end());
					if (!budget || this->has_addressable_verts())
					{
						this->placed_models_ = std::move(models.models);
						this->placed_triangles_ = std::move(models.instanced);
						return;
					}
				}
			}

			bool has_addressable_verts() const
			{
				triangle_tree tree(this->materials_.materials());
				for (const auto& model : this->models_)
				{
					tree.add(model.shape.triangles);
				}

				return tree.has_addressable_verts();
			}

			shared::box get_spawn_bounds() const
			{
				shared::box bounds;
				for (const auto& entity : this->entities_)
				{
					const auto* name = entity.get("classname");
					const auto* origin = entity.get("origin");
					if (name && origin && name->starts_with("mp_") && name->contains("spawn"))
					{
						vec3 point{};
						std::istringstream(*origin) >> point[0] >> point[1] >> point[2];
						bounds.include(point);
					}
				}

				return bounds;
			}

			void remove_unreachable_clip() // of vista trees and rocks
			{
				auto reachable = this->get_spawn_bounds();
				if (reachable.empty())
				{
					return;
				}

				reachable.expand(8192.0f);
				const auto removed = std::erase_if(this->models_[0].shape.triangles, [&](const shared::collision_triangle& triangle)
				{
					const auto bounds = shared::triangle_bounds(triangle);
					const auto stops_shots = (this->materials_.materials()[triangle.material].contents & (target::CONTENTS_SOLID | target::CONTENTS_GLASS)) != 0;
					return !stops_shots && (bounds.min[0] > reachable.max[0] || bounds.max[0] < reachable.min[0]
						|| bounds.min[1] > reachable.max[1] || bounds.max[1] < reachable.min[1]);
				});
				ZONETOOL_WARNING("clipmap: %zu player clip triangles are more than 8192 units away from every spawn point and left out", removed);
			}

			void write_materials(target::ClipInfo& info) const
			{
				const auto& materials = this->materials_.materials();
				info.numMaterials = static_cast<unsigned int>(materials.size());
				info.materials = this->allocator_.allocate_array<target::ClipMaterial>(materials.size());
				for (auto i = 0u; i < materials.size(); i++)
				{
					info.materials[i].name = this->allocator_.duplicate_string(std::format("t7_collision_{}", i));
					info.materials[i].contents = materials[i].contents;
					info.materials[i].surfaceFlags = materials[i].surface_flags;
				}
			}

			void write_brush_models(target::clipMap_t* asset, const std::vector<std::pair<shared::collision_roots, shared::brush_tree>>& roots) const
			{
				asset->numSubModels = this->source_.clip_map->numSubModels;
				asset->cmodels = this->allocator_.allocate_array<target::cmodel_t>(asset->numSubModels);
				for (auto i = 0u; i < asset->numSubModels; i++)
				{
					auto& model = asset->cmodels[i];
					const auto& bounds = this->model_bounds_[i];
					shared::set_bounds(model.bounds, bounds);
					vec3 corner{};
					for (auto axis = 0; axis < 3; axis++)
					{
						corner[axis] = std::max(std::abs(bounds.min[axis]), std::abs(bounds.max[axis]));
					}

					model.radius = shared::length(corner);
					if (i)
					{
						set_leaf(model.leaf, roots[i].first, roots[i].second);
					}
				}
			}
		};
	}

	void dump(const map_source& source)
	{
		if (!source.clip_map)
		{
			ZONETOOL_WARNING("clipmap: \"%s\" has no clip map", source.map.data());
			return;
		}

		glass::dump(source);

		utils::memory::allocator allocator;
		clipmap_builder builder(source, allocator);
		auto* asset = builder.build();
		target::clip_map::dump(asset);
		add_csv_row("col_map_mp", asset->name);

		auto* physics = builder.build_physics(asset);
		target::phys_world::dump(physics);
		add_csv_row("phys_worldmap", physics->name);

		if (source.navmesh && has_module("paths"))
		{
			aipaths::dump(source.navmesh, source.map, *asset, builder.sight_blockers());
		}

		report_dropped_parms();
	}
}
