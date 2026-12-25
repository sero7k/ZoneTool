#include <std_include.hpp>

#include "../include.hpp"
#include "collision_models.hpp"
#include "xmodel.hpp"

#include <h1/assets/xmodel.hpp>
#include <h1/assets/xsurface.hpp>

namespace zonetool::iw7::converter::h1::clipmap
{
	namespace
	{
		namespace target = zonetool::h1;

		using triangle_span = std::span<collision_triangle>;

		template <typename T>
		T* make_stub(const char* name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = name;
			return stub;
		}

		box triangles_bounds(const triangle_span triangles)
		{
			box bounds;
			for (const auto& triangle : triangles)
			{
				bounds.include(triangle_bounds(triangle));
			}

			return bounds;
		}

		std::array<triangle_span, 2> split_triangles(const triangle_span triangles)
		{
			box centers;
			for (const auto& triangle : triangles)
			{
				centers.include(triangle_bounds(triangle).center());
			}

			const auto axis = centers.longest_axis();
			const auto half = triangles.size() / 2;
			std::ranges::nth_element(triangles, triangles.begin() + half, {}, [&](const collision_triangle& triangle)
			{
				return triangle_bounds(triangle).center()[axis];
			});

			return {triangles.first(half), triangles.subspan(half)};
		}

		void split_clusters(std::vector<triangle_span>& clusters, const triangle_span triangles)
		{
			if (triangles.size() <= 0x4000)
			{
				clusters.push_back(triangles);
				return;
			}

			for (const auto& half : split_triangles(triangles))
			{
				split_clusters(clusters, half);
			}
		}

		void build_node(surface_tree& tree, const std::size_t slot, const triangle_span triangles, const std::size_t first_triangle)
		{
			tree.bounds[slot] = triangles_bounds(triangles);
			if (triangles.size() <= 16)
			{
				tree.nodes[slot].childBeginIndex = static_cast<unsigned short>(tree.leafs.size());
				tree.nodes[slot].childCount = static_cast<unsigned short>(target::XSURFACE_COLLISION_NODE_LEAFS | (triangles.size() + 1) / 2);
				for (auto i = 0u; i < triangles.size(); i += 2)
				{
					const auto pair = i + 1 < triangles.size() ? target::XSURFACE_COLLISION_LEAF_PAIR : 0;
					tree.leafs.push_back({static_cast<unsigned short>(pair | (first_triangle + i))});
				}

				return;
			}

			const auto first_child = tree.nodes.size();
			tree.nodes.resize(first_child + 2);
			tree.bounds.resize(first_child + 2);
			tree.nodes[slot].childBeginIndex = static_cast<unsigned short>(first_child);
			tree.nodes[slot].childCount = 2;

			const auto halves = split_triangles(triangles);
			build_node(tree, first_child, halves[0], first_triangle);
			build_node(tree, first_child + 1, halves[1], first_triangle + halves[0].size());
		}

		target::XSurfaceCollisionTree* make_collision_tree(const triangle_span triangles, const box& bounds, utils::memory::allocator& allocator)
		{
			surface_tree source{std::vector<box>(1), std::vector<target::XSurfaceCollisionNode>(1), {}};
			build_node(source, 0, triangles, 0);

			auto* tree = allocator.allocate<target::XSurfaceCollisionTree>();
			for (auto axis = 0; axis < 3; axis++)
			{
				tree->trans[axis] = -bounds.min[axis];
				tree->scale[axis] = 65535.0f / (bounds.max[axis] - bounds.min[axis]);
				for (auto i = 0u; i < source.nodes.size(); i++)
				{
					const auto quantize = [&](const float value)
					{
						return (value + tree->trans[axis]) * tree->scale[axis];
					};

					auto& aabb = source.nodes[i].aabb;
					aabb.mins[axis] = static_cast<unsigned short>(std::max(quantize(source.bounds[i].min[axis]) - 1.0f, 0.0f));
					aabb.maxs[axis] = static_cast<unsigned short>(std::min(quantize(source.bounds[i].max[axis]) + 2.0f, 65535.0f));
				}
			}

			tree->nodeCount = static_cast<unsigned int>(source.nodes.size());
			tree->nodes = copy_vector(source.nodes, allocator);
			tree->leafCount = static_cast<unsigned int>(source.leafs.size());
			tree->leafs = copy_vector(source.leafs, allocator);
			return tree;
		}

		target::XSurface make_surface(const triangle_span triangles, const box& bounds, utils::memory::allocator& allocator)
		{
			auto* tree = make_collision_tree(triangles, bounds, allocator);

			std::map<vec3, unsigned short> vert_lookup;
			std::vector<target::UnknownXSurface0> verts;
			std::vector<target::Face> faces;
			for (const auto& triangle : triangles)
			{
				std::array<unsigned short, 3> indices{};
				for (auto i = 0; i < 3; i++)
				{
					const auto& vert = triangle.verts[i];
					const auto [itr, inserted] = vert_lookup.try_emplace(vert, static_cast<unsigned short>(verts.size()));
					if (inserted)
					{
						verts.push_back({{vert[0], vert[1], vert[2]}, {}});
					}

					indices[i] = itr->second;
				}

				faces.push_back({indices[0], indices[2], indices[1]}); // front face order (0x140530E20)
			}

			target::XSurface surface{};
			surface.vertCount = static_cast<unsigned short>(verts.size());
			surface.triCount = static_cast<unsigned short>(faces.size());
			surface.unknown0 = copy_vector(verts, allocator);
			surface.triIndices = copy_vector(faces, allocator);
			surface.triIndices2 = copy_vector(faces, allocator);
			surface.rigidVertListCount = 1;
			surface.rigidVertLists = allocator.allocate<target::XRigidVertList>();
			surface.rigidVertLists->vertCount = surface.vertCount;
			surface.rigidVertLists->triCount = surface.triCount;
			surface.rigidVertLists->collisionTree = tree;
			surface.partBits[0] = static_cast<int>(0x80000000);
			return surface;
		}

		collision_model dump_model(const std::string& name, const triangle_span triangles, const std::vector<collision_material>& materials)
		{
			utils::memory::allocator allocator;
			const auto bounds = triangles_bounds(triangles);
			const auto center = bounds.center();
			const vec3 origin{std::round(center[0]), std::round(center[1]), std::round(center[2])};
			for (auto& triangle : triangles)
			{
				for (auto& vert : triangle.verts)
				{
					vert = vert - origin;
				}
			}

			const auto level = dump_collision_level(name + "_lod0", triangles, materials, allocator);
			const auto surface_count = level.coll_surfs.size();
			const auto* surfs = level.surfs;

			auto* model = allocator.allocate<target::XModel>();
			model->name = allocator.duplicate_string(name);
			model->numBones = 1;
			model->numRootBones = 1;
			model->numsurfs = static_cast<unsigned char>(surface_count);
			model->lodRampType = target::XMODEL_LOD_RAMP_RIGID;
			model->scale = 1.0f;
			model->boneNames = allocator.allocate<target::scr_string_t>();
			*model->boneNames = static_cast<target::scr_string_t>(SL_GetString("tag_origin"));
			model->partClassification = allocator.allocate<unsigned char>();
			model->baseMat = allocator.allocate<target::DObjAnimMat>();
			model->baseMat->quat[3] = 1.0f;
			model->baseMat->transWeight = 2.0f;
			model->materialHandles = allocator.allocate_array<target::Material*>(surface_count);
			std::fill_n(model->materialHandles, surface_count, make_stub<target::Material>("$default", allocator));

			model->numLods = 1;
			model->lodInfo[0].dist = 1000000.0f;
			model->lodInfo[0].numsurfs = surfs->numsurfs;
			model->lodInfo[0].modelSurfs = make_stub<target::XModelSurfs>(surfs->name, allocator);
			model->lodInfo[0].partBits[0] = surfs->partBits[0];

			model->numCollSurfs = static_cast<unsigned short>(surface_count);
			model->collSurfs = copy_vector(level.coll_surfs, allocator);
			model->contents = level.contents;
			set_bounds(model->bounds, level.bounds);
			model->radius = length(level.bounds.max - level.bounds.min) * 0.5f;
			model->invHighMipRadius = allocator.allocate_array<unsigned short>(surface_count);
			std::fill_n(model->invHighMipRadius, surface_count, xmodel::pack_inv_radius(model->radius));
			model->boneInfo = allocator.allocate<target::XBoneInfo>();
			model->boneInfo->bounds = model->bounds;
			model->boneInfo->radiusSquared = model->radius * model->radius;
			target::xmodel::dump(model);

			auto world_bounds = bounds;
			world_bounds.expand(0.5f);
			return {name, origin, world_bounds};
		}
	}

	collision_level dump_collision_level(const std::string& name, const std::span<collision_triangle> triangles, const std::vector<collision_material>& materials,
		utils::memory::allocator& allocator)
	{
		std::ranges::sort(triangles, {}, &collision_triangle::material);

		std::vector<target::XSurface> surfaces;
		std::vector<target::XModelCollSurf_s> coll_surfaces;
		box model_bounds;
		auto contents = 0;
		for (auto begin = triangles.begin(); begin != triangles.end();)
		{
			const auto& material = materials[begin->material];
			const auto end = std::ranges::upper_bound(begin, triangles.end(), begin->material, {}, &collision_triangle::material);
			const triangle_span group(begin, end);
			auto surface_bounds = triangles_bounds(group);
			surface_bounds.expand(0.5f); // flat surfaces
			model_bounds.include(surface_bounds);
			surfaces.push_back(make_surface(group, surface_bounds, allocator));

			auto& coll_surface = coll_surfaces.emplace_back();
			set_bounds(coll_surface.bounds, surface_bounds);
			coll_surface.contents = material.contents;
			coll_surface.surfFlags = material.surface_flags;
			contents |= material.contents;
			begin = end;
		}

		if (surfaces.size() > 0xFF)
		{
			throw std::runtime_error(std::format("clipmap: {} has {} surfaces", name, surfaces.size()));
		}

		auto* surfs = allocator.allocate<target::XModelSurfs>();
		surfs->name = allocator.duplicate_string(name);
		surfs->surfs = copy_vector(surfaces, allocator);
		surfs->numsurfs = static_cast<unsigned short>(surfaces.size());
		surfs->partBits[0] = surfaces[0].partBits[0];
		target::xsurface::dump(surfs);
		return {surfs, coll_surfaces, model_bounds, contents};
	}

	std::vector<collision_model> dump_collision_models(const std::string& prefix, std::vector<collision_triangle> triangles,
		const std::vector<collision_material>& materials)
	{
		std::vector<triangle_span> clusters;
		if (!triangles.empty())
		{
			split_clusters(clusters, triangles);
		}

		std::vector<collision_model> models;
		for (const auto& cluster : clusters)
		{
			models.push_back(dump_model(std::format("{}_{}", prefix, models.size()), cluster, materials));
		}

		return models;
	}
}
