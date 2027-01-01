#include <std_include.hpp>
#include "surface_flags.hpp"
#include "xmodel.hpp"
#include "xmodel_collision.hpp"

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

		std::vector<triangle> read_triangles(const XSurface& surface)
		{
			const auto vertices = xmodel::read_vertices(surface);
			std::vector<triangle> triangles;
			for (const auto& face : std::span(surface.triIndices, surface.triCount))
			{
				const triangle corners{vertices[face.v1].position, vertices[face.v2].position, vertices[face.v3].position};
				if (geometry::triangle_area(corners[0], corners[1], corners[2]) > 5e-5f)
				{
					triangles.push_back(corners);
				}
			}

			return triangles;
		}

		target::XModelCollSurf make_trace_surface(const XModelCollSurf_s& source, const std::vector<triangle>& triangles, utils::memory::allocator& allocator)
		{
			target::XModelCollSurf surface{};
			surface.numCollTris = static_cast<int>(triangles.size());
			surface.collTris = allocator.allocate_array<target::XModelCollTri>(triangles.size());
			std::ranges::transform(triangles, surface.collTris, make_trace_triangle);
			surface.contents = surface_flags::convert_contents(static_cast<std::uint32_t>(source.contents));
			surface.surfFlags = static_cast<int>(surface_flags::convert_flags(static_cast<std::uint32_t>(source.surfFlags)));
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

	void add_trace_surfaces(target::XModel& converted, const XModel* source, utils::memory::allocator& allocator) // traced by sub_142356F80
	{
		if (source->collLod < 0 || source->collLod >= source->numLods || !source->collSurfs)
		{
			return;
		}

		const auto& lod = source->lodInfo[source->collLod];
		if (lod.numsurfs != source->numCollSurfs)
		{
			ZONETOOL_WARNING("XModel \"%s\" does not stop bullets: %u collision surfaces, %u drawn ones", source->name, source->numCollSurfs, lod.numsurfs);
			return;
		}

		const auto* drawn = xmodel::find_surfaces(lod);
		std::vector<target::XModelCollSurf> surfaces;
		for (auto i = 0u; drawn && i < source->numCollSurfs; i++)
		{
			const auto triangles = read_triangles(drawn[i]);
			if (surface_flags::convert_contents(static_cast<std::uint32_t>(source->collSurfs[i].contents)) && !triangles.empty())
			{
				surfaces.push_back(make_trace_surface(source->collSurfs[i], triangles, allocator));
				converted.contents |= surfaces.back().contents;
			}
		}

		if (!surfaces.empty())
		{
			converted.numCollSurfs = static_cast<int>(surfaces.size());
			converted.collSurfs = geometry::copy_array(surfaces, allocator);
			converted.collLod = converted.meshes[converted.numLods - 1];
		}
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
