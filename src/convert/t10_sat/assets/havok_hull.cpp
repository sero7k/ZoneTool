#include <std_include.hpp>
#include "havok_hull.hpp"

namespace zonetool::t10::converter::sat::havok
{
	namespace
	{
		using vec3d = std::array<double, 3>;

		vec3d subtract(const vec3& a, const vec3& b)
		{
			return {static_cast<double>(a[0]) - b[0], static_cast<double>(a[1]) - b[1], static_cast<double>(a[2]) - b[2]};
		}

		vec3d cross(const vec3d& a, const vec3d& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		double dot(const vec3d& a, const vec3d& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		double dot(const vec3d& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		bool normalize(vec3d& value)
		{
			const auto length = std::sqrt(dot(value, value));
			if (length < 1e-12)
			{
				return false;
			}

			for (auto& component : value)
			{
				component /= length;
			}
			return true;
		}

		void sort_winding(const std::vector<vec3>& points, hull_face& face)
		{
			vec3d center{};
			for (const auto index : face.indices)
			{
				for (auto axis = 0u; axis < 3; axis++)
				{
					center[axis] += points[index][axis] / static_cast<double>(face.indices.size());
				}
			}

			const vec3 origin{static_cast<float>(center[0]), static_cast<float>(center[1]), static_cast<float>(center[2])};
			auto tangent = subtract(points[face.indices[0]], origin);
			normalize(tangent);
			const auto bitangent = cross(face.normal, tangent);
			std::ranges::sort(face.indices, {}, [&](const std::uint8_t index)
			{
				const auto direction = subtract(points[index], origin);
				return std::atan2(dot(direction, bitangent), dot(direction, tangent));
			});
		}

		void fit_plane(const std::vector<vec3>& points, hull_face& face)
		{
			vec3d normal{};
			for (std::size_t i = 1; i + 1 < face.indices.size(); i++)
			{
				const auto part = cross(subtract(points[face.indices[i]], points[face.indices[0]]), subtract(points[face.indices[i + 1]], points[face.indices[0]]));
				for (auto axis = 0u; axis < 3; axis++)
				{
					normal[axis] += part[axis];
				}
			}

			if (normalize(normal))
			{
				face.normal = normal;
			}

			face.offset = -std::ranges::max(points | std::views::transform([&](const vec3& point) { return dot(face.normal, point); }));
		}

		std::vector<hull_face> find_faces(const std::vector<vec3>& points, const double tolerance)
		{
			std::vector<hull_face> faces;
			for (std::size_t a = 0; a < points.size(); a++)
			{
				for (std::size_t b = a + 1; b < points.size(); b++)
				{
					for (std::size_t c = b + 1; c < points.size(); c++)
					{
						hull_face face{cross(subtract(points[b], points[a]), subtract(points[c], points[a]))};
						if (!normalize(face.normal))
						{
							continue;
						}

						auto low = 0.0;
						auto high = 0.0;
						for (std::size_t i = 0; i < points.size(); i++)
						{
							const auto distance = dot(face.normal, subtract(points[i], points[a]));
							low = std::min(low, distance);
							high = std::max(high, distance);
							if (std::abs(distance) <= tolerance)
							{
								face.indices.push_back(static_cast<std::uint8_t>(i));
							}
						}

						if (high > tolerance && low < -tolerance)
						{
							continue;
						}

						if (high > tolerance)
						{
							std::ranges::for_each(face.normal, [](double& component) { component = -component; });
						}

						faces.push_back(std::move(face));
					}
				}
			}

			std::ranges::stable_sort(faces, std::ranges::greater{}, [](const hull_face& face) { return face.indices.size(); });
			std::vector<hull_face> result;
			for (auto& face : faces)
			{
				if (std::ranges::none_of(result, [&](const hull_face& other) { return std::ranges::includes(other.indices, face.indices); }))
				{
					result.push_back(std::move(face));
				}
			}

			return result;
		}

		bool link_faces(hull& result)
		{
			std::map<std::pair<std::uint8_t, std::uint8_t>, hull_edge> edges;
			auto edge_count = 0u;
			for (std::size_t i = 0; i < result.faces.size(); i++)
			{
				const auto& indices = result.faces[i].indices;
				for (std::size_t j = 0; j < indices.size(); j++)
				{
					edges.emplace(std::pair{indices[j], indices[(j + 1) % indices.size()]}, hull_edge{static_cast<std::uint16_t>(i), static_cast<std::uint8_t>(j)});
					edge_count++;
				}
			}

			if (edges.size() != edge_count || result.points.size() + result.faces.size() != edge_count / 2 + 2)
			{
				return false;
			}

			result.vertex_edges.resize(result.points.size());
			for (const auto& face : result.faces)
			{
				for (std::size_t j = 0; j < face.indices.size(); j++)
				{
					const auto next = face.indices[(j + 1) % face.indices.size()];
					const auto opposite = edges.find({next, face.indices[j]});
					if (opposite == edges.end())
					{
						return false;
					}

					result.links.push_back(opposite->second);
					result.vertex_edges[next] = opposite->second;
				}
			}

			return true;
		}

		std::optional<hull> try_build_hull(const std::vector<vec3>& points, const double tolerance)
		{
			hull result{points, find_faces(points, tolerance)};
			std::vector<std::uint8_t> remap(points.size(), 0xFF);
			for (auto& face : result.faces)
			{
				sort_winding(points, face);
				fit_plane(points, face);
				for (const auto index : face.indices)
				{
					remap[index] = 0;
				}
			}

			result.points.clear();
			for (std::size_t i = 0; i < points.size(); i++)
			{
				if (remap[i] != 0xFF)
				{
					remap[i] = static_cast<std::uint8_t>(result.points.size());
					result.points.push_back(points[i]);
				}
			}

			for (auto& face : result.faces)
			{
				std::ranges::transform(face.indices, face.indices.begin(), [&](const std::uint8_t index) { return remap[index]; });
			}

			return link_faces(result) ? std::optional(std::move(result)) : std::nullopt;
		}

		hull build_hull(const std::vector<vec3>& points, const float tolerance)
		{
			std::vector<vec3> unique_points;
			for (const auto& point : points)
			{
				if (!std::ranges::contains(unique_points, point))
				{
					unique_points.push_back(point);
				}
			}

			for (const auto factor : {1.0, 0.5, 0.25, 0.1, 0.01, 0.001})
			{
				if (auto result = try_build_hull(unique_points, tolerance * factor))
				{
					return std::move(*result);
				}
			}

			throw std::runtime_error("havok: cannot build a convex hull");
		}

		node make_edges(const std::vector<hull_edge>& edges)
		{
			std::vector<node> result;
			for (const auto& edge : edges)
			{
				result.push_back(node::make_record("hknpConvexHull::Edge",
				{
					{"faceIndex", node::make_integer(edge.face)},
					{"edgeIndex", node::make_integer(edge.edge)},
					{"padding", {}},
				}));
			}

			return node::make_array(std::move(result));
		}

		std::int64_t min_half_angle(const hull& source, const std::size_t face, const std::size_t first_index)
		{
			auto angle = std::numbers::pi;
			for (std::size_t i = 0; i < source.faces[face].indices.size(); i++)
			{
				const auto& neighbor = source.faces[source.links[first_index + i].face];
				angle = std::min(angle, std::acos(std::clamp(dot(source.faces[face].normal, neighbor.normal), -1.0, 1.0)));
			}

			return static_cast<std::int64_t>(angle / std::numbers::pi * 255.0);
		}

		double min_width(const hull& source)
		{
			auto result = std::numeric_limits<double>::max();
			for (const auto& face : source.faces)
			{
				auto width = 0.0;
				for (const auto& point : source.points)
				{
					width = std::max(width, -(dot(face.normal, point) + face.offset));
				}
				result = std::min(result, width);
			}

			return result;
		}
	}

	node make_convex_shape(const std::vector<vec3>& points, const float tolerance, const float convex_radius)
	{
		const auto source = build_hull(points, tolerance);
		std::vector<node> vertices;
		for (const auto& point : source.points)
		{
			vertices.push_back(node::make_record("hkFloat3", {{"x", node::make_real(point[0])}, {"y", node::make_real(point[1])}, {"z", node::make_real(point[2])}}));
		}

		std::vector<node> planes;
		std::vector<node> faces;
		std::vector<node> indices;
		for (std::size_t i = 0; i < source.faces.size(); i++)
		{
			const auto& face = source.faces[i];
			planes.push_back(node::make_array({node::make_real(face.normal[0]), node::make_real(face.normal[1]), node::make_real(face.normal[2]),
				node::make_real(face.offset)}));
			faces.push_back(node::make_record("hknpConvexHull::Face",
			{
				{"firstIndex", node::make_integer(static_cast<std::int64_t>(indices.size()))},
				{"numIndices", node::make_integer(static_cast<std::int64_t>(face.indices.size()))},
				{"minHalfAngle", node::make_integer(min_half_angle(source, i, indices.size()))},
			}));
			for (const auto index : face.indices)
			{
				indices.push_back(node::make_integer(index));
			}
		}

		return node::make_record("hknpConvexShape",
		{
			{"sizeAndFlags", {}},
			{"refCount", {}},
			{"type", node::make_integer(0)},
			{"dispatchType", node::make_integer(1)},
			{"flags", node::make_integer(0x43)},
			{"numShapeKeyBits", node::make_integer(0)},
			{"properties", {}},
			{"userData", node::make_integer(0)},
			{"hull", node::make_record("hknpConvexHull",
			{
				{"vertices", node::make_array(std::move(vertices))},
				{"planes", node::make_array(std::move(planes))},
				{"faces", node::make_array(std::move(faces))},
				{"indices", node::make_array(std::move(indices))},
				{"faceLinks", make_edges(source.links)},
				{"vertexEdges", make_edges(source.vertex_edges)},
			})},
			{"convexRadius", node::make_real(convex_radius)},
			{"convexRadiusFactorForAabb", node::make_real(1.0)},
			{"maxAllowedPenetration", node::make_real((min_width(source) + 2.0 * convex_radius) * 0.165)},
			{"mutationSignals", {}},
		});
	}
}
