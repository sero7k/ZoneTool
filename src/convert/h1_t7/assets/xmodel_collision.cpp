#include <std_include.hpp>
#include "surface_flags.hpp"
#include "xmodel.hpp"
#include "xmodel_collision.hpp"

#include <t7/collision_tree.hpp>

namespace zonetool::h1::converter::t7::xmodel_collision
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::triangle;
		using geometry::vec3;

		void store(target::vec4_t& plane, const vec3& normal, const float distance)
		{
			std::ranges::copy(normal, plane);
			plane[3] = distance;
		}

		target::XModelCollTri make_trace_triangle(const triangle& face)
		{
			const auto first = geometry::subtract(face[1], face[0]);
			const auto second = geometry::subtract(face[2], face[0]);
			const auto normal = geometry::cross(second, first);
			const auto area = geometry::dot(normal, normal);
			const auto unit = geometry::scale(normal, 1.0f / std::sqrt(area));
			const auto s = geometry::scale(geometry::cross(normal, second), 1.0f / area);
			const auto t = geometry::scale(geometry::cross(first, normal), 1.0f / area);
			target::XModelCollTri result{};
			store(result.plane, unit, geometry::dot(unit, face[0]));
			store(result.svec, s, geometry::dot(s, face[0]));
			store(result.tvec, t, geometry::dot(t, face[0]));
			return result;
		}

		struct trace_shape
		{
			std::uint32_t surface;
			std::uint32_t bone;
			std::uint32_t contents;
			std::uint32_t flags;
			std::vector<triangle> triangles;
		};

		const XModelCollSurf_s* find_trace_kind(const XModel* source, const std::uint32_t surface_count, const std::uint32_t surface, const std::uint32_t bone)
		{
			const std::span kinds(source->collSurfs, source->numCollSurfs);
			if (kinds.size() == surface_count)
			{
				return &kinds[surface];
			}

			const auto found = std::ranges::find(kinds, static_cast<int>(bone), &XModelCollSurf_s::boneIdx); // one for each bone
			return found != kinds.end() ? &*found : nullptr;
		}

		std::vector<trace_shape> read_shapes(const XModel* source, const std::vector<std::uint32_t>& bone_map, const int coarser = 0)
		{
			std::vector<trace_shape> shapes;
			if (source->collLod < 0 || source->collLod >= source->numLods || !source->collSurfs)
			{
				return shapes;
			}

			const auto& lod = source->lodInfo[std::min<int>(source->collLod + coarser, source->numLods - 1)];
			const auto* surfaces = xmodel::find_surfaces(lod);
			for (auto i = 0u; surfaces && i < lod.numsurfs; i++)
			{
				const auto& surface = surfaces[i];
				const auto vertices = xmodel::read_vertices(surface);
				const auto bones = xmodel::read_triangle_bones(surface);
				for (auto k = 0u; k < surface.triCount; k++)
				{
					const auto& face = surface.triIndices[k];
					const triangle corners{vertices[face.v1].position, vertices[face.v2].position, vertices[face.v3].position};
					const auto* kind = find_trace_kind(source, lod.numsurfs, i, bones[k]);
					const auto contents = kind ? surface_flags::convert_contents(static_cast<std::uint32_t>(kind->contents)) : 0u;
					if (!contents || geometry::triangle_area(corners[0], corners[1], corners[2]) <= 5e-5f)
					{
						continue;
					}

					const auto bone = bones[k] < bone_map.size() ? bone_map[bones[k]] : 0u;
					const auto flags = surface_flags::convert_flags(static_cast<std::uint32_t>(kind->surfFlags));
					auto shape = std::ranges::find_if(shapes, [&](const trace_shape& other) { return other.surface == i && other.bone == bone; });
					if (shape == shapes.end())
					{
						shape = shapes.insert(shapes.end(), {i, bone, contents, flags});
					}

					shape->triangles.push_back(corners);
				}
			}

			return shapes;
		}

		target::XModelCollSurf make_trace_surface(const trace_shape& source, utils::memory::allocator& allocator)
		{
			const auto& triangles = source.triangles;
			target::XModelCollSurf surface{};
			surface.numCollTris = static_cast<int>(triangles.size());
			surface.collTris = allocator.allocate_array<target::XModelCollTri>(triangles.size());
			std::ranges::transform(triangles, surface.collTris, make_trace_triangle);
			surface.boneIdx = static_cast<target::BoneIndex>(source.bone);
			surface.contents = source.contents;
			surface.surfFlags = static_cast<int>(source.flags);
			geometry::box bounds;
			std::ranges::for_each(triangles | std::views::join, [&](const vec3& point) { bounds.include(point); });
			for (auto axis = 0; axis < 3; axis++)
			{
				surface.mins[axis] = bounds.min[axis] - 0.001f;
				surface.maxs[axis] = bounds.max[axis] + 0.001f;
			}

			return surface;
		}
	}

	namespace
	{
		void store_shapes(target::XModel& converted, const std::vector<trace_shape>& shapes, utils::memory::allocator& allocator)
		{
			converted.numCollSurfs = static_cast<int>(shapes.size());
			converted.collSurfs = allocator.allocate_array<target::XModelCollSurf>(shapes.size());
			for (auto i = 0u; i < shapes.size(); i++)
			{
				converted.collSurfs[i] = make_trace_surface(shapes[i], allocator);
				converted.contents |= shapes[i].contents;
			}
		}

		template <typename T>
		std::uint32_t append(std::string& data, const std::vector<T>& values)
		{
			const auto offset = static_cast<std::uint32_t>(data.size());
			data.append(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(T));
			data.resize((data.size() + 15) & ~15ull);
			return offset;
		}

		target::XModelMesh* make_trace_mesh(const std::vector<trace_shape>& shapes, const std::string& name, utils::memory::allocator& allocator) // one list for each shape, hidden parts let bullets through
		{
			std::vector<vec3> positions;
			std::vector<std::uint16_t> indices;
			std::vector<target::GfxStreamWeight> weights;
			auto* mesh = allocator.allocate<target::XModelMesh>();
			mesh->name = allocator.duplicate_string(name);
			mesh->numSurfs = 1;
			mesh->surfs = allocator.allocate<target::XSurface>();
			mesh->shared = allocator.allocate<target::XSurfaceShared>();
			auto& surface = *mesh->surfs;
			surface.shared = mesh->shared;
			surface.flags = target::XSURFACE_FLAG_SKINNED;
			surface.vertListCount = static_cast<std::uint8_t>(shapes.size());
			surface.vertList = allocator.allocate_array<target::XRigidVertList>(shapes.size());
			auto area = 0.0f;
			for (auto i = 0u; i < shapes.size(); i++)
			{
				const auto& shape = shapes[i];
				auto& list = surface.vertList[i];
				const auto first_vertex = positions.size();
				list.boneOffset = static_cast<std::uint16_t>(shape.bone);
				list.triOffset = static_cast<std::uint16_t>(indices.size() / 3);
				list.triCount = static_cast<std::uint16_t>(shape.triangles.size());
				std::map<vec3, std::uint16_t> known;
				for (const auto& corners : shape.triangles)
				{
					area += geometry::triangle_area(corners[0], corners[1], corners[2]);
					for (const auto& corner : corners)
					{
						const auto [entry, added] = known.try_emplace(corner, static_cast<std::uint16_t>(positions.size()));
						if (added)
						{
							positions.push_back(corner);
							weights.push_back({.WeightVal1 = 0xFF, .WeightID1 = list.boneOffset});
						}

						indices.push_back(entry->second);
					}
				}

				list.vertCount = static_cast<std::uint16_t>(positions.size() - first_vertex);
				surface.partBits[shape.bone / 32] |= static_cast<int>(0x80000000u >> shape.bone % 32);
			}

			for (auto& list : std::span(surface.vertList, shapes.size()))
			{
				list.collisionTree = target::collision_tree::make(positions.data(), indices.data(), list.triOffset, list.triCount, allocator);
			}

			surface.vertCount = static_cast<std::uint16_t>(positions.size());
			surface.triCount = static_cast<std::uint16_t>(indices.size() / 3);
			std::ranges::copy(surface.partBits, mesh->partBits);
			mesh->avgRenderTriArea = mesh->avgCollisionTriArea = area / static_cast<float>(surface.triCount);

			std::string data;
			auto& shared = *mesh->shared;
			shared.flags = target::XSURFACE_SHARED_RESIDENT;
			shared.vertCount = shared.skinVertCount = surface.vertCount;
			shared.indexCount = static_cast<std::uint32_t>(indices.size());
			shared.indicesOffset = append(data, indices);
			shared.posOffset = append(data, positions);
			shared.vertsOffset = append(data, std::vector<std::array<std::uint32_t, 4>>(positions.size()));
			shared.skinWeightsOffset = append(data, weights);
			shared.dataSize = static_cast<std::uint32_t>(data.size());
			shared.data = allocator.allocate_array<std::uint8_t>(data.size());
			std::memcpy(shared.data, data.data(), data.size());
			return mesh;
		}
	}

	void add_trace_surfaces(target::XModel& converted, const XModel* source, utils::memory::allocator& allocator) // traced by sub_142356F80
	{
		if (const auto shapes = read_shapes(source, {}); !shapes.empty())
		{
			store_shapes(converted, shapes, allocator);
			converted.collLod = converted.meshes[converted.numLods - 1];
		}
	}

	void add_rigged_trace(target::XModel& converted, const XModel* source, const xmodel::rig& parts, utils::memory::allocator& allocator)
	{
		std::vector<trace_shape> shapes;
		auto triangle_count = std::size_t{};
		for (auto coarser = 0; coarser < source->numLods && (!coarser || triangle_count * 3 > 0xFFFF); coarser++)
		{
			shapes = read_shapes(source, parts.hit_bones, coarser);
			if (parts.wreck)
			{
				std::ranges::move(read_shapes(parts.wreck, std::vector(parts.wreck->numBones, parts.wreck_bone), coarser), std::back_inserter(shapes));
			}

			triangle_count = std::accumulate(shapes.begin(), shapes.end(), std::size_t{}, [](const std::size_t count, const trace_shape& shape) { return count + shape.triangles.size(); });
		}

		if (shapes.empty() || shapes.size() > 0xFF || triangle_count * 3 > 0xFFFF)
		{
			ZONETOOL_WARNING("XModel \"%s\" does not stop bullets: %zu shapes, %zu triangles", source->name, shapes.size(), triangle_count);
			return;
		}

		ZONETOOL_INFO("XModel \"%s\": %zu shapes of %zu triangles stop bullets", source->name, shapes.size(), triangle_count);
		store_shapes(converted, shapes, allocator);
		converted.collLod = make_trace_mesh(shapes, std::string(converted.name) + "_col", allocator);
		write_asset(target::ASSET_TYPE_XMODELMESH, converted.collLod, converted.collLod->name);
	}

	namespace
	{
		constexpr auto min_half_size = 0.5f;

		struct physics_hull
		{
			geometry::box bounds;
			std::vector<vec3> points;
			std::vector<target::cplane_t> slopes; // planes that are no side of the box
		};

		physics_hull read_hull(const dmPolytopeData& source)
		{
			physics_hull hull;
			for (const auto& vertex : std::span(source.m_aVertices, source.m_vertexCount))
			{
				hull.points.push_back({vertex.x, vertex.y, vertex.z});
				hull.bounds.include(hull.points.back());
			}

			for (const auto& face : std::span(source.m_aPlanes, source.m_faceCount))
			{
				const vec3 normal{face.normal.x, face.normal.y, face.normal.z};
				if (std::ranges::any_of(normal, [](const float value) { return std::abs(value) > 0.99999f; }))
				{
					continue;
				}

				auto& plane = hull.slopes.emplace_back();
				plane.dist = -FLT_MAX;
				plane.type = 3;
				for (auto axis = 0; axis < 3; axis++)
				{
					plane.normal[axis] = normal[axis];
					plane.signbits |= static_cast<std::uint8_t>(normal[axis] < 0.0f ? 1 << axis : 0);
				}

				for (const auto& point : hull.points)
				{
					plane.dist = std::max(plane.dist, geometry::dot(normal, point));
				}
			}

			return hull;
		}

		physics_hull make_box_hull(const target::XModel& model)
		{
			physics_hull hull;
			for (auto corner = 0u; corner < 8; corner++)
			{
				vec3 point{};
				for (auto axis = 0u; axis < 3; axis++)
				{
					const auto half_size = std::max((model.maxs[axis] - model.mins[axis]) * 0.5f, min_half_size);
					point[axis] = (model.mins[axis] + model.maxs[axis]) * 0.5f + (corner >> axis & 1 ? half_size : -half_size);
				}

				hull.points.push_back(point);
				hull.bounds.include(point);
			}

			return hull;
		}

		target::BrushWrapper* make_brush(const physics_hull& hull, const std::uint32_t contents, utils::memory::allocator& allocator)
		{
			auto* brush = allocator.allocate<target::BrushWrapper>();
			brush->contents = contents;
			std::ranges::copy(hull.bounds.min, brush->mins);
			std::ranges::copy(hull.bounds.max, brush->maxs);
			std::fill_n(&brush->axial_cflags[0][0], 6, contents);
			brush->numverts = static_cast<std::uint32_t>(hull.points.size());
			brush->verts = reinterpret_cast<target::vec3_t*>(geometry::copy_array(hull.points, allocator));
			brush->numsides = static_cast<std::uint32_t>(hull.slopes.size());
			brush->sides = allocator.allocate_array<target::cbrushside_t>(hull.slopes.size());
			for (auto i = 0u; i < hull.slopes.size(); i++)
			{
				brush->sides[i].plane = allocator.allocate<target::cplane_t>();
				*brush->sides[i].plane = hull.slopes[i];
				brush->sides[i].cflags = contents;
			}

			return brush;
		}
	}

	void add_physics_shape(target::XModel& converted, const XModel* source, utils::memory::allocator& allocator)
	{
		const auto* reference = source->physCollmap;
		const auto* loaded = reference ? static_cast<const PhysCollmap*>(db_find_asset(ASSET_TYPE_PHYSCOLLMAP, reference->name + (reference->name[0] == ',' ? 1 : 0))) : nullptr;
		const auto* shape = loaded ? loaded : reference;
		std::vector<physics_hull> hulls;
		for (const auto& geom : std::span(shape ? shape->geoms : nullptr, shape && shape->geoms ? shape->count : 0))
		{
			if (geom.data && geom.data->m_vertexCount >= 4)
			{
				hulls.push_back(read_hull(*geom.data));
			}
		}

		if (hulls.empty())
		{
			hulls.push_back(make_box_hull(converted));
		}

		constexpr auto contents = surface_flags::physics_prop_contents;
		auto* list = allocator.allocate<target::PhysGeomList>();
		list->count = static_cast<std::uint32_t>(hulls.size());
		list->geoms = allocator.allocate_array<target::PhysGeomInfo>(hulls.size());
		list->contents = contents;
		for (auto i = 0u; i < hulls.size(); i++)
		{
			list->geoms[i].type = 2; // brush
			list->geoms[i].brush = make_brush(hulls[i], contents, allocator);
		}

		converted.numCollmaps = 1;
		converted.collmaps = allocator.allocate<target::Collmap>();
		converted.collmaps->geomList = list;
		converted.collmaps->boneIndex = -1;
		converted.boneInfo->collmap = 0xFF;
	}
}
