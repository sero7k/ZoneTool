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

		std::vector<target::XModelCollSurf> surfaces;
		for (auto i = 0u; i < source->numCollSurfs; i++)
		{
			const auto triangles = read_triangles(lod.modelSurfs->surfs[i]);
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
}
