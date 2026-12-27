#include <std_include.hpp>

#include "../include.hpp"
#include "collision_shapes.hpp"

namespace zonetool::iw7::converter::h1::clipmap
{
	namespace
	{
		vec3 read_shared_vertex(const hknpCompressedMeshShapeTree& tree, const std::uint32_t index)
		{
			const auto& min = tree.domain.min;
			const auto& max = tree.domain.max;
			const auto word = tree.sharedVertices.data[index];
			return vec3{
				min.x + static_cast<float>(word & 0x1FFFFF) * (max.x - min.x) / static_cast<float>((1u << 21) - 1),
				min.y + static_cast<float>(word >> 21 & 0x1FFFFF) * (max.y - min.y) / static_cast<float>((1u << 21) - 1),
				min.z + static_cast<float>(word >> 42) * (max.z - min.z) / static_cast<float>((1u << 22) - 1)};
		}

		vec3 read_section_vertex(const hknpCompressedMeshShapeTree& tree, const hkcdStaticMeshTreeBaseSection& section, const std::uint8_t index)
		{
			if (index < section.numPackedVertices)
			{
				const auto word = tree.packedVertices.data[section.firstPackedVertex + index];
				return vec3{
					section.codecParms[0] + static_cast<float>(word & 0x7FF) * section.codecParms[3],
					section.codecParms[1] + static_cast<float>(word >> 11 & 0x7FF) * section.codecParms[4],
					section.codecParms[2] + static_cast<float>(word >> 22) * section.codecParms[5]};
			}

			const auto slot = (section.sharedVertices >> 8) + index - section.numPackedVertices;
			return read_shared_vertex(tree, static_cast<std::uint32_t>(section.page) << 16 | tree.sharedVerticesIndex.data[slot]);
		}

		std::vector<vec3> read_convex_points(const hknpCompressedMeshShapeTree& tree, const hkcdStaticMeshTreeBaseSection& section,
			const std::uint8_t index)
		{
			const auto slot = (section.sharedVertices >> 8) + index - section.numPackedVertices;
			const auto header = tree.sharedVerticesIndex.data[slot];
			const auto count = static_cast<std::uint32_t>(header >> 8);
			if (index < section.numPackedVertices || (header & 0xCF) != HKNP_CUSTOM_PRIMITIVE_CONVEX || (header & 0x30) != 0 || count < 4)
			{
				return {};
			}

			const auto first = static_cast<std::uint32_t>(section.page) << 16 | tree.sharedVerticesIndex.data[slot + 1];
			std::vector<vec3> points;
			for (auto i = 0u; i < count; i++)
			{
				points.push_back(read_shared_vertex(tree, first + i));
			}

			return points;
		}

		std::vector<std::uint16_t> read_section_tags(const hknpCompressedMeshShapeTree& tree, const hkcdStaticMeshTreeBaseSection& section)
		{
			std::vector<std::uint16_t> tags(section.primitives & 0xFF, 0xFFFF);
			for (auto r = 0u; r < (section.dataRuns & 0xFF); r++)
			{
				const auto& run = tree.primitiveDataRuns.data[(section.dataRuns >> 8) + r];
				for (auto k = static_cast<std::size_t>(run.index); k < run.index + run.count && k < tags.size(); k++)
				{
					tags[k] = run.value;
				}
			}

			return tags;
		}

		void read_compressed_mesh(shape_geometry& output, const hknpCompressedMeshShapeTree& tree, const shape_material& get_material)
		{
			auto unsupported = 0u;
			for (const auto& section : std::span(tree.sections.data, tree.sections.size))
			{
				const auto tags = read_section_tags(tree, section);
				for (auto p = 0u; p < tags.size(); p++)
				{
					const auto& indices = tree.primitives.data[(section.primitives >> 8) + p].indices;
					const auto material = get_material(tags[p], 0);
					if (indices[1] == indices[2] && indices[2] == indices[3])
					{
						auto points = read_convex_points(tree, section, indices[0]);
						if (points.empty())
						{
							unsupported++;
							continue;
						}

						output.hulls.push_back({std::move(points), material});
						continue;
					}

					const auto a = read_section_vertex(tree, section, indices[0]);
					const auto b = read_section_vertex(tree, section, indices[1]);
					const auto c = read_section_vertex(tree, section, indices[2]);
					output.triangles.push_back({{a, b, c}, material});
					if (indices[2] != indices[3])
					{
						output.triangles.push_back({{a, c, read_section_vertex(tree, section, indices[3])}, material});
					}
				}
			}

			if (unsupported)
			{
				ZONETOOL_WARNING("clipmap: %u convex primitives have an unsupported vertex format", unsupported);
			}
		}

		std::vector<vec3> get_centers(const hknpConvexPolytopeShape& shape)
		{
			std::vector<vec3> centers;
			for (const auto& vertex : std::span(shape.vertices.data(), shape.vertices.size))
			{
				const vec3 point{vertex.x, vertex.y, vertex.z};
				const auto known = std::ranges::any_of(centers, [&](const vec3& center)
				{
					return length(point - center) < shape.convexRadius * 0.1f;
				});
				if (!known)
				{
					centers.push_back(point);
				}
			}

			return centers;
		}

		std::vector<vec3> get_round_points(const hknpConvexPolytopeShape& shape)
		{
			std::vector<vec3> points;
			for (const auto& center : get_centers(shape))
			{
				for (const auto x : {-1.0f, 0.0f, 1.0f})
				{
					for (const auto y : {-1.0f, 0.0f, 1.0f})
					{
						for (const auto z : {-1.0f, 0.0f, 1.0f})
						{
							const auto distance = length(vec3{x, y, z});
							if (distance > 0.0f)
							{
								const auto scale = shape.convexRadius / distance;
								points.push_back({center[0] + x * scale, center[1] + y * scale, center[2] + z * scale});
							}
						}
					}
				}
			}

			return points;
		}

		placement get_placement(const hknpShapeInstance& instance)
		{
			placement result{.origin{instance.translation.x, instance.translation.y, instance.translation.z}};
			const vec3 scale{instance.scale.x, instance.scale.y, instance.scale.z};
			for (auto row = 0; row < 3; row++)
			{
				const auto& rotation = instance.rotation[row];
				result.axis[row] = scale_point({rotation.x, rotation.y, rotation.z}, scale[row]);
			}

			return result;
		}

		placement get_placement(const hknpBodyCinfo& body)
		{
			const auto& q = body.orientation;
			return placement
			{
				.axis
				{{
					{1.0f - 2.0f * (q.y * q.y + q.z * q.z), 2.0f * (q.x * q.y + q.w * q.z), 2.0f * (q.x * q.z - q.w * q.y)},
					{2.0f * (q.x * q.y - q.w * q.z), 1.0f - 2.0f * (q.x * q.x + q.z * q.z), 2.0f * (q.y * q.z + q.w * q.x)},
					{2.0f * (q.x * q.z + q.w * q.y), 2.0f * (q.y * q.z - q.w * q.x), 1.0f - 2.0f * (q.x * q.x + q.y * q.y)},
				}},
				.origin{body.position.x, body.position.y, body.position.z},
			};
		}
	}

	bool read_shape(shape_geometry& output, const havok::binary::packfile_reader& reader, const void* shape, const shape_material& get_material)
	{
		const auto class_name = shape ? reader.class_name(shape) : std::string{};
		if (class_name == "hknpCompressedMeshShape")
		{
			if (const auto* data = static_cast<const hknpCompressedMeshShape*>(shape)->data)
			{
				read_compressed_mesh(output, data->meshTree, get_material);
			}

			return true;
		}

		if (class_name == "hknpConvexPolytopeShape")
		{
			const auto* polytope = static_cast<const hknpConvexPolytopeShape*>(shape);
			auto& hull = output.hulls.emplace_back();
			hull.material = get_material(0xFFFF, static_cast<std::uint32_t>(polytope->userData));
			for (const auto& vertex : std::span(polytope->vertices.data(), polytope->vertices.size))
			{
				hull.points.push_back({vertex.x, vertex.y, vertex.z});
			}

			return true;
		}

		if (class_name == "hknpSphereShape" || class_name == "hknpCapsuleShape")
		{
			const auto* convex = static_cast<const hknpConvexPolytopeShape*>(shape); // same hknpConvexShape base
			output.hulls.push_back({get_round_points(*convex), get_material(0xFFFF, static_cast<std::uint32_t>(convex->userData))});
			return true;
		}

		if (class_name == "hknpDynamicCompoundShape" || class_name == "hknpStaticCompoundShape")
		{
			auto complete = true;
			const auto& instances = static_cast<const hknpDynamicCompoundShape*>(shape)->instances; // same hknpCompoundShape base
			for (const auto& instance : std::span(instances.data, instances.size))
			{
				if (!instance.shape)
				{
					continue;
				}

				shape_geometry part;
				complete &= read_shape(part, reader, instance.shape, [&](const std::uint16_t tag, const std::uint32_t surface_flags)
				{
					return get_material(tag == 0xFFFF ? instance.shapeTag : tag, surface_flags);
				});
				append(output, std::move(part), get_placement(instance));
			}

			return complete;
		}

		ZONETOOL_WARNING("clipmap: havok shape class \"%s\" is not supported", class_name.data());
		return false;
	}

	bool read_body(shape_geometry& output, const havok::binary::packfile_reader& reader, const hknpBodyCinfo& body, const shape_material& get_material)
	{
		shape_geometry part;
		const auto complete = read_shape(part, reader, body.shape, get_material);
		append(output, std::move(part), get_placement(body));
		return complete;
	}

	void append(shape_geometry& output, shape_geometry part, const placement& place)
	{
		const auto apply = [&](const vec3& point)
		{
			return place.apply(point);
		};

		for (auto& hull : part.hulls)
		{
			std::ranges::transform(hull.points, hull.points.begin(), apply);
			output.hulls.push_back(std::move(hull));
		}

		for (auto& triangle : part.triangles)
		{
			std::ranges::transform(triangle.verts, triangle.verts.begin(), apply);
			output.triangles.push_back(triangle);
		}
	}

	shape_geometry to_game_units(shape_geometry geometry)
	{
		placement scale;
		for (auto axis = 0; axis < 3; axis++)
		{
			scale.axis[axis][axis] = 32.0f;
		}

		shape_geometry result;
		append(result, std::move(geometry), scale);
		return result;
	}
}
