#include <std_include.hpp>
#include "clipmap.hpp"
#include "navmesh.hpp"
#include "navmesh/face_tree.hpp"
#include "navmesh/polygons.hpp"

#include <core/formats/havok_packfile.hpp>

namespace zonetool::h1::converter::t7::navmesh
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace packfile = havok::packfile;
		using geometry::vec3;

		constexpr auto units_per_metre = 39.3700787f;
		constexpr auto character_height = 1.8288f;
		constexpr auto no_link = 0xFFFFFFFF;
		constexpr auto jump_spawnflags = 0x400; // stock jumps of bots

		struct mesh_data // in metres
		{
			std::vector<vec3> vertices;
			std::vector<target::hkaiNavMeshFace> faces;
			std::vector<target::hkaiNavMeshEdge> edges;
			geometry::box bounds;
		};

		struct link
		{
			std::array<vec3, 4> corners; // of the start, of the end
			std::array<std::uint32_t, 2> faces;
			std::array<vec3, 2> middles;
		};

		vec3 get_middle(const vec3& a, const vec3& b)
		{
			return geometry::scale({a[0] + b[0], a[1] + b[1], a[2] + b[2]}, 0.5f);
		}

		float get_distance(const vec3& a, const vec3& b)
		{
			return geometry::length(geometry::subtract(a, b));
		}

		std::uint16_t pack_cost(const float metres)
		{
			return static_cast<std::uint16_t>(std::bit_cast<std::uint32_t>(metres) >> 16);
		}

		target::hkVector4 to_vector4(const vec3& v, const float w = 0.0f)
		{
			return {v[0], v[1], v[2], w};
		}

		mesh_data make_mesh(const std::vector<ground_point>& ground, const std::vector<polygon>& polygons)
		{
			mesh_data mesh;
			std::vector<std::int32_t> numbers(ground.size(), -1);
			std::map<std::pair<std::int32_t, std::int32_t>, std::uint32_t> sides;
			for (const auto& source : polygons)
			{
				auto& face = mesh.faces.emplace_back();
				face.startEdgeIndex = static_cast<std::int32_t>(mesh.edges.size());
				face.startUserEdgeIndex = -1;
				face.numEdges = static_cast<std::int16_t>(source.corners.size());
				for (const auto corner : source.corners)
				{
					if (numbers[corner] < 0)
					{
						numbers[corner] = static_cast<std::int32_t>(mesh.vertices.size());
						mesh.vertices.push_back(geometry::scale(ground[corner].position, 1.0f / units_per_metre));
						mesh.bounds.include(mesh.vertices.back());
					}
				}

				for (std::size_t i = 0; i < source.corners.size(); i++)
				{
					auto& edge = mesh.edges.emplace_back();
					edge.a = numbers[source.corners[i]];
					edge.b = numbers[source.corners[(i + 1) % source.corners.size()]];
					edge.oppositeEdge = no_link;
					edge.oppositeFace = static_cast<std::uint32_t>(source.neighbors[i]);
					edge.flags = target::HKAI_EDGE_ORIGINAL;
					sides.emplace(std::pair(edge.a, edge.b), static_cast<std::uint32_t>(mesh.edges.size() - 1));
				}
			}

			for (auto& edge : mesh.edges)
			{
				if (edge.oppositeFace != no_link)
				{
					edge.oppositeEdge = sides.at({edge.b, edge.a});
				}
			}

			return mesh;
		}

		std::vector<vec3> get_corners(const mesh_data& mesh, const target::hkaiNavMeshFace& face)
		{
			std::vector<vec3> corners;
			for (const auto& edge : std::span(mesh.edges).subspan(face.startEdgeIndex, face.numEdges))
			{
				corners.push_back(mesh.vertices[edge.a]);
			}

			return corners;
		}

		struct cluster
		{
			vec3 position{};
			float area = 0.0f;
			std::map<std::int16_t, float> ways; // cost to the next cluster
		};

		std::vector<cluster> make_clusters(mesh_data& mesh)
		{
			constexpr auto block_size = 12.0f; // the 38 clusters of mp_sector are about 15 wide
			std::vector<vec3> middles;
			std::vector<float> areas;
			for (auto& face : mesh.faces)
			{
				const auto corners = get_corners(mesh, face);
				vec3 sum{};
				auto area = 0.0f;
				for (std::size_t i = 2; i < corners.size(); i++)
				{
					const auto part = geometry::triangle_area(corners[0], corners[i - 1], corners[i]);
					area += part;
					for (auto axis = 0; axis < 3; axis++)
					{
						sum[axis] += part * (corners[0][axis] + corners[i - 1][axis] + corners[i][axis]) / 3.0f;
					}
				}

				middles.push_back(geometry::scale(sum, 1.0f / area));
				areas.push_back(area);
				face.clusterIndex = -1;
			}

			const auto get_block = [&](const std::size_t face)
			{
				return std::array{std::floor((middles[face][0] - mesh.bounds.min[0]) / block_size), std::floor((middles[face][1] - mesh.bounds.min[1]) / block_size)};
			};

			std::vector<cluster> clusters;
			for (std::size_t first = 0; first < mesh.faces.size(); first++)
			{
				if (mesh.faces[first].clusterIndex >= 0)
				{
					continue;
				}

				const auto index = static_cast<std::int16_t>(clusters.size());
				auto& added = clusters.emplace_back();
				std::vector<std::size_t> open{first};
				mesh.faces[first].clusterIndex = index;
				while (!open.empty())
				{
					const auto current = open.back();
					open.pop_back();
					added.area += areas[current];
					for (auto axis = 0; axis < 3; axis++)
					{
						added.position[axis] += middles[current][axis] * areas[current];
					}

					for (const auto& edge : std::span(mesh.edges).subspan(mesh.faces[current].startEdgeIndex, mesh.faces[current].numEdges))
					{
						if (edge.oppositeFace != no_link && mesh.faces[edge.oppositeFace].clusterIndex < 0 && get_block(edge.oppositeFace) == get_block(first))
						{
							mesh.faces[edge.oppositeFace].clusterIndex = index;
							open.push_back(edge.oppositeFace);
						}
					}
				}

				added.position = geometry::scale(added.position, 1.0f / added.area);
			}

			for (const auto& face : mesh.faces)
			{
				for (const auto& edge : std::span(mesh.edges).subspan(face.startEdgeIndex, face.numEdges))
				{
					const auto next = edge.oppositeFace != no_link ? mesh.faces[edge.oppositeFace].clusterIndex : face.clusterIndex;
					if (next == face.clusterIndex)
					{
						continue;
					}

					const auto middle = get_middle(mesh.vertices[edge.a], mesh.vertices[edge.b]);
					const auto cost = get_distance(clusters[face.clusterIndex].position, middle) + get_distance(middle, clusters[next].position);
					const auto [way, is_new] = clusters[face.clusterIndex].ways.emplace(next, cost);
					way->second = std::min(way->second, cost);
				}
			}

			return clusters;
		}

		std::optional<std::uint32_t> find_face(const mesh_data& mesh, const vec3& place)
		{
			constexpr auto reach = 0.5f;
			std::pair best{reach, std::optional<std::uint32_t>{}};
			for (std::size_t i = 0; i < mesh.faces.size(); i++)
			{
				const auto corners = get_corners(mesh, mesh.faces[i]);
				auto is_inside = true;
				for (std::size_t k = 0; k < corners.size() && is_inside; k++)
				{
					const auto& a = corners[k];
					const auto& b = corners[(k + 1) % corners.size()];
					is_inside = (b[0] - a[0]) * (place[1] - a[1]) - (b[1] - a[1]) * (place[0] - a[0]) >= 0.0f;
				}

				if (const auto height = std::abs(corners[0][2] - place[2]); is_inside && height < best.first)
				{
					best = {height, static_cast<std::uint32_t>(i)};
				}
			}

			return best.second;
		}

		std::vector<link> make_links(const map_source& map, const mesh_data& mesh, const std::vector<std::array<vec3, 2>>& jumps)
		{
			constexpr auto half_width = 15.0f / units_per_metre; // stock jumps are 30 units wide
			std::vector<link> links;
			for (const auto& jump : jumps)
			{
				link added{};
				auto has_ground = true;
				for (auto side = 0; side < 2; side++)
				{
					auto place = jump[side];
					place[2] = clipmap::find_floor(map, place[0], place[1], place[2] + 1.0f, 128.0f).value_or(place[2]);
					added.middles[side] = place;
					place = geometry::scale(place, 1.0f / units_per_metre);
					const auto face = find_face(mesh, place);
					has_ground = has_ground && face;
					added.faces[side] = face.value_or(0);
					const auto length = std::hypot(jump[1][0] - jump[0][0], jump[1][1] - jump[0][1]);
					for (auto corner = 0; corner < 2; corner++)
					{
						const auto offset = (corner == side ? -half_width : half_width) / std::max(length, 1.0f);
						added.corners[side * 2 + corner] = {place[0] - (jump[1][1] - jump[0][1]) * offset, place[1] + (jump[1][0] - jump[0][0]) * offset, place[2]};
					}
				}

				if (has_ground)
				{
					links.push_back(added);
				}
				else
				{
					ZONETOOL_INFO("navmesh \"%s\": the jump at %g %g %g starts or ends off the ground that players reach", map.name.data(), jump[0][0], jump[0][1], jump[0][2]);
				}
			}

			return links;
		}

		template <typename T>
		void set_elements(packfile::writer& output, const std::size_t field, const std::vector<T>& elements)
		{
			output.set_array(field, {reinterpret_cast<const char*>(elements.data()), elements.size() * sizeof(T)}, elements.size());
		}

		std::string pack_settings() // what the stock maps were made with (mp_sector)
		{
			static constexpr std::array<std::uint32_t, 128> words
			{
				0x3FEA161E, 0, 0, 0, 0, 0, 0x3F800000, 0, 0x3C000000, 0x3F4D87AC, 0, 0, 0x3BA3D70A, 0x3DCCCCCD, 0xFF, 0x3EEA161E,
				0x3DCCCCCD, 0x3C23D70A, 0x38D1B717, 0x3F7F069E, 0x3EFFFFFF, 0x3CA3D70A, 0x3C23D70A, 0x3C23D70A, 0xBF000001, 0x3F7F069E, 0x3FC25C20, 0x3727C5AC, 0, 2, 2, 0,
				0x40A00000, 0x3EB61134, 0xBCD013A9, 0x100, 0, 0, 0, 0x80000000, 0, 0, 0, 0x80000000, 0, 0, 0, 0,
				0x7F7FFFEE, 0x7F7FFFEE, 0x7F7FFFEE, 0x7F7FFFEE, 0xFF7FFFEE, 0xFF7FFFEE, 0xFF7FFFEE, 0xFF7FFFEE, 0, 0, 0, 0x80000000, 0, 0, 0, 0x80000000,
				0, 0, 3, 0, 0, 0, 0, 0x80000000, 1, 0x3C23D70A, 0x40A00000, 1, 1, 0x3C23D70A, 0x3F49930C, 0x101,
				0x3FC00000, 0x3E19999A, 0x3F43126E, 0x3F19999A, 0x3F800000, 0x3F99999A, 0x3F400000, 0x3F43126E, 0x3CD013A9, 0x9C40, 1, 0x42C80000, 1, 0x3C23D70A, 0x3F666666, 0x3DCCCCCD,
				0x3D4CCCCD, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000, 1, 0, 0x3CCCCCCD, 0x3903126F, 0x447A0000, 0x14, 0x3D4CCCCD, 0x100, 0x42480000, 0x42480000, 0x3BF5C28F,
				0, 0, 0, 0x80000000, 0, 0, 0, 0, 0x8FFFFFFF, 0x8FFFFFFE, 0, 0, 0, 0, 0, 0,
			};

			packfile::writer output;
			const auto object = output.add_object("hkaiNavMeshGenerationSettings", sizeof(target::hkaiNavMeshGenerationSettings));
			output.set_value(object + offsetof(target::hkaiNavMeshGenerationSettings, characterHeight), {reinterpret_cast<const char*>(words.data()), sizeof(words)});
			output.set_array(object + offsetof(target::hkaiNavMeshGenerationSettings, overrideSettings), {}, 0);
			return output.finish();
		}

		std::string pack_links(const std::vector<link>& links)
		{
			std::vector<target::hkaiUserEdgePair> pairs;
			for (const auto& source : links)
			{
				auto& pair = pairs.emplace_back();
				for (auto corner = 0; corner < 4; corner++)
				{
					pair.x[corner] = source.corners[corner][0];
					pair.y[corner] = source.corners[corner][1];
					pair.z[corner] = source.corners[corner][2];
				}

				for (auto side = 0; side < 2; side++)
				{
					pair.face[side] = source.faces[side];
					pair.userData[side] = static_cast<std::int32_t>((pairs.size() - 1) * 2 + side);
					pair.cost[side] = pack_cost(get_distance(source.middles[0], source.middles[1]) / units_per_metre);
				}

				pair.direction = 1; // from the start to the end
			}

			packfile::writer output;
			const auto object = output.add_object("hkaiUserEdgePairArray", sizeof(target::hkaiUserEdgePairArray));
			set_elements(output, object + offsetof(target::hkaiUserEdgePairArray, pairs), pairs);
			return output.finish();
		}

		std::string pack_graph(const std::vector<cluster>& clusters)
		{
			using graph = target::hkaiDirectedGraphExplicitCost;
			std::vector<target::hkVector4> positions;
			std::vector<target::hkaiDirectedGraphNode> nodes;
			std::vector<target::hkaiDirectedGraphEdge> edges;
			for (const auto& source : clusters)
			{
				positions.push_back(to_vector4(source.position));
				nodes.push_back({static_cast<std::int32_t>(edges.size()), static_cast<std::int32_t>(source.ways.size())});
				for (const auto& [next, cost] : source.ways)
				{
					edges.push_back({pack_cost(cost), 0, static_cast<std::uint32_t>(next)});
				}
			}

			packfile::writer output;
			const auto object = output.add_object("hkaiDirectedGraphExplicitCost", sizeof(graph));
			set_elements(output, object + offsetof(graph, positions), positions);
			set_elements(output, object + offsetof(graph, nodes), nodes);
			set_elements(output, object + offsetof(graph, edges), edges);
			output.set_array(object + offsetof(graph, nodeData), {}, 0);
			output.set_array(object + offsetof(graph, edgeData), {}, 0);
			output.set_array(object + offsetof(graph, streamingSets), {}, 0);
			return output.finish();
		}

		std::string pack_mesh(const mesh_data& source)
		{
			using mesh = target::hkaiNavMesh;
			std::vector<geometry::box> boxes;
			for (const auto& face : source.faces)
			{
				auto& bounds = boxes.emplace_back();
				std::ranges::for_each(get_corners(source, face), [&](const vec3& corner) { bounds.include(corner); });
			}

			packfile::writer output;
			const auto mediator = output.add_object("hkaiStaticTreeNavMeshQueryMediator", sizeof(target::hkaiStaticTreeNavMeshQueryMediator));
			const auto holder = output.add_object("hkcdStaticAabbTree", sizeof(target::hkcdStaticAabbTree));
			const auto storage = output.add_object("hkcdStaticTreeDefaultTreeStorage6", sizeof(target::hkcdStaticTreeStorage6));
			const auto object = output.add_object("hkaiNavMesh", sizeof(mesh));
			set_elements(output, storage + offsetof(target::hkcdStaticTreeStorage6, nodes), make_face_tree(boxes, source.bounds));
			output.set(storage + offsetof(target::hkcdStaticTreeStorage6, domain), target::hkAabb{to_vector4(source.bounds.min), to_vector4(source.bounds.max)});
			output.set_object(holder + offsetof(target::hkcdStaticAabbTree, tree), storage);
			output.set_object(mediator + offsetof(target::hkaiStaticTreeNavMeshQueryMediator, tree), holder);
			output.set_object(mediator + offsetof(target::hkaiStaticTreeNavMeshQueryMediator, navMesh), object);

			auto low = source.bounds.min;
			auto high = source.bounds.max;
			for (auto axis = 0; axis < 3; axis++)
			{
				low[axis] -= character_height;
				high[axis] += character_height;
			}

			std::vector<target::hkVector4> vertices;
			std::ranges::transform(source.vertices, std::back_inserter(vertices), [](const vec3& vertex) { return to_vector4(vertex); });
			set_elements(output, object + offsetof(mesh, faces), source.faces);
			set_elements(output, object + offsetof(mesh, edges), source.edges);
			set_elements(output, object + offsetof(mesh, vertices), vertices);
			output.set_array(object + offsetof(mesh, streamingSets), {}, 0);
			set_elements(output, object + offsetof(mesh, faceData), std::vector<target::hkaiNavMeshFaceData>(source.faces.size(), {1, 0})); // 480 of 496 stock faces
			set_elements(output, object + offsetof(mesh, edgeData), std::vector<std::uint32_t>(source.edges.size()));
			output.set(object + offsetof(mesh, faceDataStriding), 2);
			output.set(object + offsetof(mesh, edgeDataStriding), 1);
			output.set(object + offsetof(mesh, aabb), target::hkAabb{to_vector4(low, -character_height), to_vector4(high, character_height)});
			return output.finish();
		}

		std::string pack_names()
		{
			packfile::writer output;
			const auto object = output.add_object("hkStringObject", sizeof(target::hkStringObject));
			output.set_data(object + offsetof(target::hkStringObject, string), output.add_data({"{\"triggerNames\": [], \"movingPlatformCarvers\": []}\0", 50}));
			return output.finish();
		}

		std::string pack_clearance()
		{
			packfile::writer output;
			const auto object = output.add_object("hkaiNavMeshClearanceCacheSeeder", sizeof(target::hkaiNavMeshClearanceCacheSeeder));
			output.set_array(object + offsetof(target::hkaiNavMeshClearanceCacheSeeder, caches), {}, 0);
			return output.finish();
		}

		std::vector<way_point> make_way_points(const std::vector<link>& links)
		{
			std::vector<way_point> points;
			for (std::size_t i = 0; i < links.size(); i++)
			{
				const auto& [start, end] = links[i].middles;
				const auto yaw = std::atan2(end[1] - start[1], end[0] - start[0]) * 180.0f / std::numbers::pi_v<float> + 360.0f;
				const auto name = std::format("h1_jump_{}", i);
				points.push_back({"", name, start, std::fmod(yaw, 360.0f), true});
				points.push_back({name, "", end, std::fmod(yaw + 180.0f, 360.0f), false});
			}

			return points;
		}

		void dump_game_world(const std::vector<way_point>& points, const std::string& map_name)
		{
			const auto count = points.size();
			std::vector<target::PathNode> nodes(count + 128); // spare nodes of the game
			std::vector<target::PathBaseNode> base_nodes(nodes.size());
			std::vector<std::uint16_t> indices(count);
			std::iota(indices.begin(), indices.end(), static_cast<std::uint16_t>(0));
			for (std::size_t i = 0; i < count; i++)
			{
				const auto& source = points[i];
				auto& node = nodes[i].constant;
				node.type = source.is_start ? target::NODE_NEGOTIATION_BEGIN : target::NODE_NEGOTIATION_END;
				node.spawnflags = 0x801C | jump_spawnflags;
				(source.is_start ? node.target : node.targetname) = SL_GetString((source.is_start ? source.target : source.name).data());
				std::ranges::copy(source.origin, node.origin);
				node.yaw = source.yaw;
				node.forward[0] = std::cos(source.yaw * std::numbers::pi_v<float> / 180.0f);
				node.forward[1] = std::sin(source.yaw * std::numbers::pi_v<float> / 180.0f);
				std::fill_n(node.unknown48, 2, -1);
				node.partner = -1;
				node.costModifier = 1.0f;
			}

			target::PathNodeTree tree{};
			tree.axis = -1;
			tree.u.s.nodeCount = static_cast<std::uint32_t>(count);
			tree.u.s.nodes = indices.data();
			std::vector<std::uint8_t> visibility(count ? (count * (count - 1) / 2 + 7) / 8 : 0);
			const auto name = std::format("maps/mp/{}.d3dbsp", map_name);
			target::GameWorld world{};
			world.name = name.data();
			if (count)
			{
				world.path.nodeCount = static_cast<std::uint32_t>(count);
				world.path.nodes = nodes.data();
				world.path.basenodes = base_nodes.data();
				world.path.visBytes = static_cast<std::uint32_t>(visibility.size());
				world.path.pathVis = visibility.data();
				world.path.nodeTreeCount = 1;
				world.path.nodeTrees = &tree;
			}

			write_asset(target::ASSET_TYPE_GAMEWORLD, &world, name);
		}
	}

	std::vector<way_point> dump(const map_source& map, const std::vector<vec3>& seeds, const std::vector<std::array<vec3, 2>>& jumps)
	{
		const auto ground = find_ground(map, seeds);
		auto mesh = make_mesh(ground, make_polygons(ground));
		if (mesh.faces.empty())
		{
			ZONETOOL_ERROR("navmesh \"%s\": no ground is found, BO3 does not load a map without a navmesh", map.name.data());
			return {};
		}

		const auto clusters = make_clusters(mesh);
		const auto links = make_links(map, mesh, jumps);
		std::string blobs[]{pack_settings(), pack_links(links), pack_graph(clusters), pack_mesh(mesh), pack_names(), pack_clearance()};
		const auto name = std::format("maps/mp/{}_navmesh", map.name);
		target::NavMeshData converted{};
		converted.name = name.data();
		std::ranges::transform(blobs, converted.blobs, [](std::string& blob)
		{
			target::HavokBlob result{};
			result.size = static_cast<std::uint32_t>(blob.size());
			result.data = blob.data();
			return result;
		});

		ZONETOOL_INFO("navmesh \"%s\": %zu faces and %zu clusters on %zu ground points, %zu of %zu jumps", map.name.data(), mesh.faces.size(), clusters.size(), ground.size(), links.size(), jumps.size());
		write_asset(target::ASSET_TYPE_NAVMESH, &converted, name);
		auto points = make_way_points(links);
		dump_game_world(points, map.name);
		return points;
	}
}
