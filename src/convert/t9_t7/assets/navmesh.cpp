#include <std_include.hpp>

#include "../include.hpp"
#include "navmesh.hpp"

#include <t9/xpak.hpp>

#include <core/formats/havok_packfile.hpp>
#include <core/formats/havok_tagfile.hpp>

namespace zonetool::t9::converter::t7::navmesh
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace packfile = havok::packfile;
		namespace tagfile = havok::tagfile;

		constexpr std::size_t stream_header_size = 0x120;
		constexpr auto units_per_metre = 39.3700787f;
		constexpr auto jump_spawnflags = 0x400; // stock procedural bot jumps

		native_navigation native;

		std::optional<std::string> read_tagfile(const StreamKey* key)
		{
			if (!key)
			{
				return {};
			}

			auto data = key->flags & STREAM_KEY_FLAG_RESIDENT
				? key->data ? std::optional(std::string(reinterpret_cast<const char*>(key->data), key->size)) : std::nullopt
				: xpak::read(key->xpakKey, key->size);
			if (!data || data->size() <= stream_header_size)
			{
				return {};
			}

			return data->substr(stream_header_size);
		}

		std::string_view get_bytes(const tagfile::file& file, const tagfile::value& value, const std::size_t size)
		{
			return file.data().substr(value.offset(), size);
		}

		template <typename T>
		std::vector<T> get_elements(const tagfile::file& file, const tagfile::value& array)
		{
			std::vector<T> elements(array.size());
			if (!elements.empty())
			{
				const auto bytes = get_bytes(file, array[0], elements.size() * sizeof(T));
				std::memcpy(elements.data(), bytes.data(), bytes.size());
			}

			return elements;
		}

		template <typename T>
		void set_elements(packfile::writer& output, const std::size_t field, const std::vector<T>& elements)
		{
			output.set_array(field, {reinterpret_cast<const char*>(elements.data()), elements.size() * sizeof(T)}, elements.size());
		}

		void copy_value(packfile::writer& output, const std::size_t field, const tagfile::file& file, const tagfile::value& value, const std::size_t size)
		{
			output.set_value(field, get_bytes(file, value, size));
		}

		template <typename T>
		void copy_array(packfile::writer& output, const std::size_t field, const tagfile::file& file, const tagfile::value& array)
		{
			set_elements(output, field, get_elements<T>(file, array));
		}

		std::size_t add_tree(packfile::writer& output, const tagfile::file& file, const tagfile::value& source)
		{
			const auto tree = source["treePtr"].deref()["tree"];
			const auto holder = output.add_object("hkcdStaticAabbTree", sizeof(target::hkcdStaticAabbTree));
			const auto storage = output.add_object("hkcdStaticTreeDefaultTreeStorage6", sizeof(target::hkcdStaticTreeStorage6));
			copy_array<target::hkcdStaticTreeNode6>(output, storage + offsetof(target::hkcdStaticTreeStorage6, nodes), file, tree["nodes"]);
			copy_value(output, storage + offsetof(target::hkcdStaticTreeStorage6, domain), file, tree["domain"], sizeof(target::hkAabb));
			output.set_object(holder + offsetof(target::hkcdStaticAabbTree, tree), storage);
			return holder;
		}

		void convert_simplification(packfile::writer& output, const std::size_t field, const tagfile::file& file, const tagfile::value& source)
		{
			const auto tail_size = offsetof(target::hkaiNavMeshSimplificationSettings, userVertices);
			copy_value(output, field, file, source, tail_size);
			output.set_array(field + offsetof(target::hkaiNavMeshSimplificationSettings, userVertices), {}, 0);
		}

		std::string convert_mesh_settings(const tagfile::file& file, const tagfile::value& source)
		{
			using settings = target::hkaiNavMeshGenerationSettings;

			packfile::writer output;
			const auto object = output.add_object("hkaiNavMeshGenerationSettings", sizeof(settings));
			copy_value(output, object + offsetof(settings, characterHeight), file, source["characterHeight"], sizeof(settings::characterHeight));
			copy_value(output, object + offsetof(settings, up), file, source["up"], offsetof(settings, regionPruningSettings) - offsetof(settings, up));
			copy_value(output, object + offsetof(settings, regionPruningSettings), file, source["regionPruningSettings"], offsetof(settings, regionSeedPoints) - offsetof(settings, regionPruningSettings));
			output.set_array(object + offsetof(settings, regionSeedPoints), {}, 0);
			output.set_array(object + offsetof(settings, regionConnections), {}, 0);
			copy_value(output, object + offsetof(settings, wallClimbingSettings), file, source["wallClimbingSettings"], sizeof(settings::wallClimbingSettings));
			copy_value(output, object + offsetof(settings, boundsAabb), file, source["boundsAabb"], sizeof(settings::boundsAabb));
			output.set_array(object + offsetof(settings, carvers), {}, 0);
			output.set_array(object + offsetof(settings, painters), {}, 0);
			copy_value(output, object + offsetof(settings, defaultConstructionProperties), file, source["defaultConstructionProperties"], sizeof(settings::defaultConstructionProperties));
			output.set_array(object + offsetof(settings, materialMap), {}, 0);
			copy_value(output, object + offsetof(settings, fixupOverlappingTriangles), file, source["fixupOverlappingTriangles"],
				offsetof(settings, characterWidthUsage) - offsetof(settings, fixupOverlappingTriangles));
			copy_value(output, object + offsetof(settings, characterWidthUsage), file, source["characterWidthUsage"], sizeof(settings::characterWidthUsage));
			copy_value(output, object + offsetof(settings, enableSimplification), file, source["enableSimplification"], sizeof(settings::enableSimplification));
			convert_simplification(output, object + offsetof(settings, simplificationSettings), file, source["simplificationSettings"]);
			copy_value(output, object + offsetof(settings, carvedMaterial), file, source["carvedMaterialDeprecated"], sizeof(settings::carvedMaterial));
			copy_value(output, object + offsetof(settings, carvedCuttingMaterial), file, source["carvedCuttingMaterialDeprecated"], sizeof(settings::carvedCuttingMaterial));
			output.set_array(object + offsetof(settings, overrideSettings), {}, 0);
			return output.finish();
		}

		std::string convert_graph(const tagfile::file& file, const tagfile::value& source)
		{
			using graph = target::hkaiDirectedGraphExplicitCost;

			packfile::writer output;
			const auto object = output.add_object("hkaiDirectedGraphExplicitCost", sizeof(graph));
			copy_value(output, object + offsetof(graph, nodeDataStriding), file, source["nodeDataStriding"], sizeof(graph::nodeDataStriding));
			copy_value(output, object + offsetof(graph, edgeDataStriding), file, source["edgeDataStriding"], sizeof(graph::edgeDataStriding));
			output.set_array(object + offsetof(graph, streamingSets), {}, 0);
			copy_array<target::hkVector4>(output, object + offsetof(graph, positions), file, source["positions"]);
			copy_array<target::hkaiDirectedGraphNode>(output, object + offsetof(graph, nodes), file, source["nodes"]);
			copy_array<target::hkaiDirectedGraphEdge>(output, object + offsetof(graph, edges), file, source["edges"]);
			copy_array<std::uint32_t>(output, object + offsetof(graph, nodeData), file, source["nodeData"]);
			copy_array<std::uint32_t>(output, object + offsetof(graph, edgeData), file, source["edgeData"]);
			return output.finish();
		}

		void remove_user_edges(std::vector<target::hkaiNavMeshFace>& faces, std::vector<target::hkaiNavMeshEdge>& edges)
		{
			std::vector<std::uint32_t> new_indices; // kept edges before each edge
			auto kept = 0u;
			for (const auto& edge : edges)
			{
				new_indices.push_back(kept);
				kept += !(edge.flags & target::HKAI_EDGE_USER);
			}

			new_indices.push_back(kept);
			for (auto& face : faces)
			{
				const auto end = new_indices.at(face.startEdgeIndex + face.numEdges);
				face.startEdgeIndex = static_cast<int>(new_indices[face.startEdgeIndex]);
				face.numEdges = static_cast<decltype(face.numEdges)>(end - face.startEdgeIndex);
			}

			for (auto& edge : edges)
			{
				if (edge.oppositeEdge < edges.size())
				{
					const auto is_user = (edges[edge.oppositeEdge].flags & target::HKAI_EDGE_USER) != 0;
					edge.oppositeEdge = is_user ? 0xFFFFFFFF : new_indices[edge.oppositeEdge];
					edge.oppositeFace = is_user ? 0xFFFFFFFF : edge.oppositeFace;
				}
			}

			std::erase_if(edges, [](const auto& edge) { return (edge.flags & target::HKAI_EDGE_USER) != 0; });
		}

		std::string convert_mesh(const tagfile::file& file, const tagfile::value& source, const tagfile::value& tree_source, const std::string& map_name)
		{
			using mesh = target::hkaiNavMesh;

			auto faces = get_elements<target::hkaiNavMeshFace>(file, source["faces"]);
			auto edges = get_elements<target::hkaiNavMeshEdge>(file, source["edges"]);
			const auto materials = get_elements<std::uint32_t>(file, source["faceData"]);
			const auto material_stride = std::max<std::size_t>(source["faceDataStriding"].as_int(), 1);
			const auto edge_count = edges.size();
			remove_user_edges(faces, edges);

			std::vector<target::hkaiNavMeshFaceData> face_data;
			for (auto i = 0u; i < faces.size(); i++)
			{
				faces[i].startUserEdgeIndex = -1; // TODO: traversals need BO3 negotiation nodes
				faces[i].numUserEdges = 0;
				face_data.push_back({materials.at(i * material_stride) & 0xFFFF, 0});
			}

			packfile::writer output;
			const auto mediator = output.add_object("hkaiStaticTreeNavMeshQueryMediator", sizeof(target::hkaiStaticTreeNavMeshQueryMediator));
			const auto tree = add_tree(output, file, tree_source);
			const auto object = output.add_object("hkaiNavMesh", sizeof(mesh));
			output.set_object(mediator + offsetof(target::hkaiStaticTreeNavMeshQueryMediator, tree), tree);
			output.set_object(mediator + offsetof(target::hkaiStaticTreeNavMeshQueryMediator, navMesh), object);

			output.set(object + offsetof(mesh, faceDataStriding), 2);
			output.set(object + offsetof(mesh, edgeDataStriding), 1);
			copy_value(output, object + offsetof(mesh, flags), file, source["flags"], sizeof(mesh::flags));
			copy_value(output, object + offsetof(mesh, aabb), file, source["aabb"], sizeof(mesh::aabb));
			copy_value(output, object + offsetof(mesh, erosionRadius), file, source["erosionRadius"], sizeof(mesh::erosionRadius));
			output.set_array(object + offsetof(mesh, streamingSets), {}, 0);
			set_elements(output, object + offsetof(mesh, faces), faces);
			set_elements(output, object + offsetof(mesh, edges), edges);
			copy_array<target::hkVector4>(output, object + offsetof(mesh, vertices), file, source["vertices"]);
			set_elements(output, object + offsetof(mesh, faceData), face_data);
			set_elements(output, object + offsetof(mesh, edgeData), std::vector<std::uint32_t>(edges.size()));

			ZONETOOL_INFO("navmesh \"%s\": %zu faces, %zu edges, %zu user edges left out", map_name.data(), faces.size(), edges.size(), edge_count - edges.size());
			return output.finish();
		}

		std::vector<jump> find_jumps(const tagfile::file& file, const tagfile::value& source, const std::string& map_name)
		{
			const auto faces = get_elements<target::hkaiNavMeshFace>(file, source["faces"]);
			const auto edges = get_elements<target::hkaiNavMeshEdge>(file, source["edges"]);
			const auto vertices = get_elements<std::array<float, 4>>(file, source["vertices"]);
			const auto is_jump = [&](const std::uint32_t edge, const std::uint32_t face)
			{
				return edge < edges.size() && face < faces.size() && (edges[edge].flags & target::HKAI_EDGE_USER);
			};

			std::vector<jump> jumps;
			auto unlinked = 0u;
			for (auto face = 0u; face < faces.size(); face++)
			{
				for (auto i = 0; i < faces[face].numUserEdges; i++)
				{
					const auto index = static_cast<std::uint32_t>(faces[face].startUserEdgeIndex + i);
					if (!is_jump(index, face) || !is_jump(edges[index].oppositeEdge, edges[index].oppositeFace))
					{
						unlinked++;
						continue;
					}

					const auto& edge = edges[index];
					const auto& opposite = edges[edge.oppositeEdge];
					const auto both_ways = opposite.oppositeEdge == index;
					if (both_ways && edge.oppositeEdge < index)
					{
						continue;
					}

					auto& added = jumps.emplace_back(jump{{}, {face, edge.oppositeFace}, both_ways});
					const std::int32_t corners[] = {edge.a, edge.b, opposite.a, opposite.b};
					for (auto c = 0; c < 4; c++)
					{
						std::copy_n(vertices.at(corners[c]).data(), 3, added.corners[c].data());
					}

					const auto along = [&](const int from, const int axis) { return added.corners[from + 1][axis] - added.corners[from][axis]; };
					if (along(0, 0) * along(2, 0) + along(0, 1) * along(2, 1) > 0.0f) // stock corners go round
					{
						std::swap(added.corners[2], added.corners[3]);
					}

					const auto toward = [&](const int axis) { return added.corners[2][axis] + added.corners[3][axis] - added.corners[0][axis] - added.corners[1][axis]; };
					if (along(0, 0) * toward(1) - along(0, 1) * toward(0) > 0.0f) // stock corners go clockwise (392 of 392)
					{
						std::swap(added.corners[0], added.corners[1]);
						std::swap(added.corners[2], added.corners[3]);
					}
				}
			}

			ZONETOOL_INFO("navmesh \"%s\": %zu jumps (%zu both ways), %u user edges without a partner", map_name.data(), jumps.size(),
				static_cast<std::size_t>(std::ranges::count_if(jumps, &jump::both_ways)), unlinked);
			return jumps;
		}

		std::optional<std::pair<std::uint32_t, float>> find_face(const std::vector<target::hkaiNavMeshFace>& faces, const std::vector<target::hkaiNavMeshEdge>& edges,
			const std::vector<std::array<float, 4>>& vertices, const std::array<float, 3>& point)
		{
			auto best = 48.0f / units_per_metre;
			std::optional<std::pair<std::uint32_t, float>> found;
			for (auto i = 0u; i < faces.size(); i++)
			{
				std::array<float, 3> normal{};
				std::array<float, 3> center{};
				auto left = false;
				auto right = false;
				for (auto k = 0; k < faces[i].numEdges; k++)
				{
					const auto& edge = edges.at(faces[i].startEdgeIndex + k);
					const auto& a = vertices.at(edge.a);
					const auto& b = vertices.at(edge.b);
					const auto side = (b[0] - a[0]) * (point[1] - a[1]) - (b[1] - a[1]) * (point[0] - a[0]);
					left |= side > 0.0f;
					right |= side < 0.0f;
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto next = (axis + 1) % 3;
						const auto last = (axis + 2) % 3;
						normal[axis] += (a[next] - b[next]) * (a[last] + b[last]);
						center[axis] += a[axis] / static_cast<float>(faces[i].numEdges);
					}
				}

				if ((left && right) || normal[2] == 0.0f)
				{
					continue;
				}

				const auto height = center[2] - (normal[0] * (point[0] - center[0]) + normal[1] * (point[1] - center[1])) / normal[2];
				if (std::abs(height - point[2]) < best)
				{
					best = std::abs(height - point[2]);
					found = {i, height};
				}
			}

			return found;
		}

		void add_climbs(std::vector<jump>& jumps, const std::vector<climb>& climbs, const tagfile::file& file, const tagfile::value& source, const std::string& map_name)
		{
			constexpr auto half_width = 15.0f / units_per_metre; // stock bot jumps are 30 units wide
			const auto faces = get_elements<target::hkaiNavMeshFace>(file, source["faces"]);
			const auto edges = get_elements<target::hkaiNavMeshEdge>(file, source["edges"]);
			const auto vertices = get_elements<std::array<float, 4>>(file, source["vertices"]);
			for (const auto& climb : climbs)
			{
				const auto length = std::hypot(climb.end[0] - climb.begin[0], climb.end[1] - climb.begin[1]);
				if (length == 0.0f)
				{
					continue;
				}

				jump added{{}, {}, true};
				auto is_on_mesh = true;
				for (auto side = 0; side < 2; side++)
				{
					auto point = side ? climb.end : climb.begin;
					std::ranges::for_each(point, [](float& value) { value /= units_per_metre; });
					const auto ground = find_face(faces, edges, vertices, point);
					if (!ground)
					{
						ZONETOOL_WARNING("navmesh \"%s\": no ground for the robot climb at (%g %g %g)", map_name.data(), point[0] * units_per_metre, point[1] * units_per_metre,
							point[2] * units_per_metre);
						is_on_mesh = false;
						break;
					}

					added.faces[side] = ground->first;
					for (auto corner = 0; corner < 2; corner++)
					{
						const auto offset = corner == side ? -half_width : half_width;
						added.corners[side * 2 + corner] = {point[0] - (climb.end[1] - climb.begin[1]) / length * offset, point[1] + (climb.end[0] - climb.begin[0]) / length * offset,
							ground->second};
					}
				}

				if (is_on_mesh)
				{
					jumps.push_back(added);
				}
			}
		}

		std::string make_edge_pairs(const std::vector<jump>& jumps)
		{
			std::vector<target::hkaiUserEdgePair> pairs;
			for (const auto& source : jumps)
			{
				auto& pair = pairs.emplace_back();
				for (auto c = 0; c < 4; c++)
				{
					pair.x[c] = source.corners[c][0];
					pair.y[c] = source.corners[c][1];
					pair.z[c] = source.corners[c][2];
				}

				const auto begin = source.get_origin(0);
				const auto end = source.get_origin(1);
				const auto length = std::hypot(end[0] - begin[0], end[1] - begin[1], end[2] - begin[2]) / units_per_metre;
				const auto cost = static_cast<std::uint16_t>(std::bit_cast<std::uint32_t>(length) >> 16);
				for (auto side = 0; side < 2; side++)
				{
					pair.face[side] = source.faces[side];
					pair.userData[side] = static_cast<std::int32_t>((pairs.size() - 1) * 2 + side);
					pair.cost[side] = cost;
				}

				pair.direction = source.both_ways ? 3 : 1;
			}

			packfile::writer output;
			const auto object = output.add_object("hkaiUserEdgePairArray", sizeof(target::hkaiUserEdgePairArray));
			set_elements(output, object + offsetof(target::hkaiUserEdgePairArray, pairs), pairs);
			return output.finish();
		}

		std::string make_empty_array(const char* class_name, const std::size_t size)
		{
			packfile::writer output;
			const auto object = output.add_object(class_name, size);
			output.set_array(object + packfile::writer::object_header_size, {}, 0);
			return output.finish();
		}

		std::string make_string_object()
		{
			packfile::writer output;
			const auto object = output.add_object("hkStringObject", sizeof(target::hkStringObject));
			output.set_data(object + offsetof(target::hkStringObject, string), output.add_data({"{\"triggerNames\": [], \"movingPlatformCarvers\": []}\0", 50}));
			return output.finish();
		}

		std::string convert_volume_settings(const tagfile::file& file, const tagfile::value& source)
		{
			using settings = target::hkaiNavVolumeGenerationSettings;

			packfile::writer output;
			const auto object = output.add_object("hkaiNavVolumeGenerationSettings", sizeof(settings));
			copy_value(output, object + offsetof(settings, volumeAabb), file, source["volumeAabb"], offsetof(settings, chunkDomainCallback) - offsetof(settings, volumeAabb));
			copy_value(output, object + offsetof(settings, border), file, source["border"], sizeof(settings::border));
			copy_value(output, object + offsetof(settings, useBorderCells), file, source["useBorderCells"], sizeof(settings::useBorderCells));

			const auto merging = source["mergingSettings"];
			copy_value(output, object + offsetof(settings, nodeWeight), file, merging["nodeWeight"], offsetof(settings, iterationsStabilizationFraction) - offsetof(settings, nodeWeight));
			output.set(object + offsetof(settings, iterationsStabilizationFraction), 0.1f); // stock
			copy_value(output, object + offsetof(settings, maxMergingIterations), file, merging["maxMergingIterations"], sizeof(settings::maxMergingIterations));
			copy_value(output, object + offsetof(settings, randomSeed), file, merging["randomSeed"], sizeof(settings::randomSeed));
			copy_value(output, object + offsetof(settings, multiplier), file, merging["multiplier"], sizeof(settings::multiplier));
			copy_value(output, object + offsetof(settings, useSimpleFirstMergePass), file, merging["useSimpleFirstMergePass"], sizeof(settings::useSimpleFirstMergePass));

			copy_value(output, object + offsetof(settings, minRegionVolume), file, source["minRegionVolume"], sizeof(settings::minRegionVolume));
			copy_value(output, object + offsetof(settings, minDistanceToSeedPoints), file, source["minDistanceToSeedPoints"], sizeof(settings::minDistanceToSeedPoints));
			copy_value(output, object + offsetof(settings, defaultConstructionInfo), file, source["defaultConstructionInfo"], sizeof(settings::defaultConstructionInfo));
			output.set_array(object + offsetof(settings, materialMap), {}, 0);
			output.set_array(object + offsetof(settings, carvers), {}, 0);
			output.set_array(object + offsetof(settings, painters), {}, 0);
			copy_array<target::hkVector4>(output, object + offsetof(settings, regionSeedPoints), file, source["regionSeedPoints"]);
			return output.finish();
		}

		std::string convert_volume(const tagfile::file& file, const tagfile::value& source, const tagfile::value& tree_source)
		{
			using volume = target::hkaiNavVolume;

			packfile::writer output;
			const auto mediator = output.add_object("hkaiAabbTreeNavVolumeMediator", sizeof(target::hkaiAabbTreeNavVolumeMediator));
			const auto object = output.add_object("hkaiNavVolume", sizeof(volume));
			copy_value(output, object + offsetof(volume, aabb), file, source["aabb"], sizeof(volume::aabb));
			copy_value(output, object + offsetof(volume, quantizationScale), file, source["quantizationScale"], sizeof(volume::quantizationScale));
			copy_value(output, object + offsetof(volume, quantizationOffset), file, source["quantizationOffset"], sizeof(volume::quantizationOffset));
			copy_value(output, object + offsetof(volume, res), file, source["res"], sizeof(volume::res));
			copy_value(output, object + offsetof(volume, userEdgeDataStriding), file, source["userEdgeDataStriding"], sizeof(volume::userEdgeDataStriding));
			output.set_array(object + offsetof(volume, userEdgeInfos), {}, 0);
			output.set_array(object + offsetof(volume, userEdgeData), {}, 0);
			output.set_array(object + offsetof(volume, streamingSets), {}, 0);
			copy_array<target::hkaiNavVolumeCell>(output, object + offsetof(volume, cells), file, source["cells"]);
			copy_array<target::hkaiNavVolumeEdge>(output, object + offsetof(volume, edges), file, source["edges"]);

			const auto tree = add_tree(output, file, tree_source);
			output.set_object(mediator + offsetof(target::hkaiAabbTreeNavVolumeMediator, navVolume), object);
			output.set_object(mediator + offsetof(target::hkaiAabbTreeNavVolumeMediator, tree), tree);
			return output.finish();
		}

		target::HavokBlob make_blob(std::string& data)
		{
			target::HavokBlob blob{};
			blob.size = static_cast<std::uint32_t>(data.size());
			blob.data = data.data();
			return blob;
		}

		tagfile::value get_volume_tree(const tagfile::value& layer)
		{
			return layer["navVolume"].deref()["cachedCellIterator"].deref()["tree"].deref();
		}

		std::vector<jump> write_mesh(const tagfile::file& settings_file, const tagfile::value& settings, const tagfile::file& graph_file, const tagfile::value& graph,
			const tagfile::file& mesh_file, const tagfile::value& mesh, const tagfile::value& tree, const std::vector<climb>& climbs, const std::string& map_name)
		{
			auto jumps = find_jumps(mesh_file, mesh, map_name);
			add_climbs(jumps, climbs, mesh_file, mesh, map_name);
			std::string blobs[] =
			{
				convert_mesh_settings(settings_file, settings),
				jumps.empty() ? make_empty_array("hkaiUserEdgePairArray", sizeof(target::hkaiUserEdgePairArray)) : make_edge_pairs(jumps),
				convert_graph(graph_file, graph),
				convert_mesh(mesh_file, mesh, tree, map_name),
				make_string_object(),
				make_empty_array("hkaiNavMeshClearanceCacheSeeder", sizeof(target::hkaiNavMeshClearanceCacheSeeder)),
			};

			const auto name = std::format("maps/mp/{}_navmesh", map_name);
			target::NavMeshData converted{};
			converted.name = name.data();
			std::ranges::transform(blobs, converted.blobs, make_blob);
			write_asset(target::ASSET_TYPE_NAVMESH, &converted, name);
			return jumps;
		}

		template <std::size_t N>
		void write_volume(std::string (&blobs)[N], const std::string& map_name)
		{
			const auto name = std::format("maps/mp/{}_navvolume", map_name);
			target::NavVolume converted{};
			converted.name = name.data();
			std::ranges::transform(blobs, converted.data, make_blob);
			write_asset(target::ASSET_TYPE_NAVVOLUME, &converted, name);
		}

		void write_native_volume(const std::string& map_name)
		{
			std::string blobs[4];
			for (auto i = 0u; i < std::size(blobs); i += 2)
			{
				const tagfile::file settings(native.volume[i]);
				const tagfile::file volume(native.volume[i + 1]);
				blobs[i] = convert_volume_settings(settings, settings.root());
				blobs[i + 1] = convert_volume(volume, volume.root()["navVolume"].deref(), volume.root()["tree"].deref());
			}

			write_volume(blobs, map_name);
		}
	}

	std::array<float, 3> jump::get_origin(const std::size_t side) const
	{
		std::array<float, 3> origin{};
		for (auto axis = 0; axis < 3; axis++)
		{
			origin[axis] = (this->corners[side * 2][axis] + this->corners[side * 2 + 1][axis]) * 0.5f * units_per_metre;
		}

		return origin;
	}

	float jump::get_yaw() const
	{
		const auto begin = this->get_origin(0);
		const auto end = this->get_origin(1);
		const auto yaw = std::atan2(end[1] - begin[1], end[0] - begin[0]) * 180.0f / std::numbers::pi_v<float>;
		return yaw < 0.0f ? yaw + 360.0f : yaw;
	}

	void set_native(native_navigation navigation)
	{
		native = std::move(navigation);
	}

	std::vector<std::array<float, 3>> read_ground(const NavMesh* mesh)
	{
		const auto cell_size = 64.0f;
		std::map<std::array<int, 3>, std::array<float, 3>> points;
		for (auto i = 0u; mesh && i < mesh->entryCount; i++)
		{
			const auto data = read_tagfile(mesh->entries[i].streamKey);
			if (!data)
			{
				continue;
			}

			const tagfile::file file(*data);
			const auto source = file.root()["navMesh"].deref();
			const auto edges = get_elements<target::hkaiNavMeshEdge>(file, source["edges"]);
			const auto vertices = get_elements<std::array<float, 4>>(file, source["vertices"]);
			for (const auto& face : get_elements<target::hkaiNavMeshFace>(file, source["faces"]))
			{
				for (auto k = 1; k + 1 < face.numEdges; k++)
				{
					const auto& a = vertices.at(edges.at(face.startEdgeIndex).a);
					const auto& b = vertices.at(edges.at(face.startEdgeIndex + k).a);
					const auto& c = vertices.at(edges.at(face.startEdgeIndex + k).b);
					const auto length = std::max({std::hypot(b[0] - a[0], b[1] - a[1]), std::hypot(c[0] - a[0], c[1] - a[1]), std::hypot(c[0] - b[0], c[1] - b[1])});
					const auto steps = std::max(1, static_cast<int>(std::ceil(length * units_per_metre / cell_size)));
					for (auto to_b = 0; to_b <= steps; to_b++)
					{
						for (auto to_c = 0; to_c + to_b <= steps; to_c++)
						{
							std::array<float, 3> point{};
							std::array<int, 3> cell{};
							for (auto axis = 0; axis < 3; axis++)
							{
								point[axis] = (a[axis] + ((b[axis] - a[axis]) * static_cast<float>(to_b) + (c[axis] - a[axis]) * static_cast<float>(to_c)) / static_cast<float>(steps)) * units_per_metre;
								cell[axis] = static_cast<int>(std::floor(point[axis] / cell_size));
							}

							points.emplace(cell, point);
						}
					}
				}
			}
		}

		std::vector<std::array<float, 3>> ground;
		std::ranges::copy(points | std::views::values, std::back_inserter(ground));
		return ground;
	}

	std::vector<jump> dump(const NavMesh* mesh, const std::vector<climb>& climbs, const std::string& map_name)
	{
		if (!native.mesh.empty())
		{
			const tagfile::file settings(native.settings);
			const tagfile::file graph(native.graph);
			const tagfile::file file(native.mesh);
			return write_mesh(settings, settings.root(), graph, graph.root(), file, file.root()["navMesh"].deref(), file.root()["tree"].deref(), climbs, map_name);
		}

		const auto shared_data = mesh ? read_tagfile(mesh->streamKey1) : std::nullopt;
		const auto cell_data = mesh && mesh->entryCount ? read_tagfile(mesh->entries[0].streamKey) : std::nullopt;
		if (!shared_data || !cell_data)
		{
			ZONETOOL_ERROR("map \"%s\" has no navmesh data, BO3 does not load a map without one", map_name.data());
			return {};
		}

		if (mesh->entryCount > 1)
		{
			ZONETOOL_WARNING("navmesh \"%s\": only cell 0 of %u is converted", map_name.data(), mesh->entryCount);
		}

		const tagfile::file shared(*shared_data);
		const tagfile::file cell(*cell_data);
		const auto source = cell.root()["navMesh"].deref();
		return write_mesh(shared, shared.root()["generationSettings"], cell, cell.root()["clusterGraph"].deref(), cell, source, source["cachedFaceIterator"].deref()["tree"].deref(), climbs, map_name);
	}

	void dump_path_nodes(const std::vector<jump>& jumps, const std::vector<path_node>& path, const std::string& map_name)
	{
		const auto jump_count = jumps.size() * 2;
		const auto count = jump_count + path.size();
		std::vector<target::PathNode> nodes(count + 128); // spare nodes of the game
		std::vector<target::PathBaseNode> base_nodes(nodes.size());
		std::vector<std::uint16_t> indices(count);
		std::iota(indices.begin(), indices.end(), static_cast<std::uint16_t>(0));

		const auto set_position = [](target::PathNodeConstant& node, const std::array<float, 3>& origin, const float yaw)
		{
			std::ranges::copy(origin, node.origin);
			node.yaw = yaw;
			node.forward[0] = std::cos(yaw * std::numbers::pi_v<float> / 180.0f);
			node.forward[1] = std::sin(yaw * std::numbers::pi_v<float> / 180.0f);
			std::fill_n(node.unknown48, 2, -1);
			node.partner = -1;
			node.costModifier = 1.0f;
		};

		for (auto i = 0u; i < path.size(); i++)
		{
			auto& node = nodes[jump_count + i].constant;
			node.type = target::NODE_PATHNODE;
			node.spawnflags = 0x800C;
			node.targetname = zonetool::SL_GetString(path[i].targetname.data());
			node.target = path[i].target.empty() ? 0 : zonetool::SL_GetString(path[i].target.data());
			set_position(node, path[i].origin, path[i].yaw);
		}

		for (auto i = 0u; i < jump_count; i++)
		{
			const auto& source = jumps[i / 2];
			const auto side = i % 2;
			const auto name = zonetool::SL_GetString(std::format("t9_jump_{}", i / 2).data());
			const auto yaw = std::fmod(source.get_yaw() + (side ? 180.0f : 0.0f), 360.0f);
			auto& node = nodes[i].constant;
			node.type = side ? target::NODE_NEGOTIATION_END : target::NODE_NEGOTIATION_BEGIN;
			node.spawnflags = 0x801C | jump_spawnflags;
			(side ? node.targetname : node.target) = name;
			set_position(node, source.get_origin(side), yaw);
		}

		target::PathNodeTree tree{};
		tree.axis = -1;
		tree.u.s.nodeCount = static_cast<std::uint32_t>(count);
		tree.u.s.nodes = indices.data();
		std::vector<std::uint8_t> visibility((count * (count - 1) / 2 + 7) / 8);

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

	std::string make_entity_text(const std::vector<jump>& jumps)
	{
		std::string text;
		for (auto i = 0u; i < jumps.size(); i++)
		{
			for (auto side = 0; side < 2; side++)
			{
				const auto origin = jumps[i].get_origin(side);
				const auto yaw = std::fmod(jumps[i].get_yaw() + (side ? 180.0f : 0.0f), 360.0f);
				text += std::format("{{\n\"classname\" \"{}\"\n\"{}\" \"t9_jump_{}\"\n\"origin\" \"{} {} {}\"\n\"angles\" \"0 {} 0\"\n\"spawnflags\" \"{}\"\n\"PROCEDURAL\" \"1\"\n",
					side ? "node_negotiation_end" : "node_negotiation_begin", side ? "targetname" : "target", i, origin[0], origin[1], origin[2], yaw, jump_spawnflags);
				text += side ? "}\n" : "\"cost_modifier\" \"1\"\n\"movementtype_require\" \"bot,robot\"\n}\n";
			}
		}

		return text;
	}

	void dump(const NavVolume* volume, const std::string& map_name)
	{
		if (!native.volume[0].empty())
		{
			write_native_volume(map_name);
			return;
		}

		const auto data = volume && volume->entryCount ? read_tagfile(volume->entries[0].streamKey1) : std::nullopt;
		if (!data)
		{
			return;
		}

		const tagfile::file file(*data);
		const auto layers = file.root()["layers"];
		std::vector<tagfile::value> used_layers;
		for (auto i = 0u; i < layers.size(); i++)
		{
			if (!layers[i]["navVolume"].deref().is_null())
			{
				used_layers.push_back(layers[i]);
			}
		}

		if (used_layers.empty())
		{
			return;
		}

		const auto& small_layer = used_layers.front(); // stock layers: small agents, large agents
		const auto& large_layer = used_layers.back();
		std::string blobs[] =
		{
			convert_volume_settings(file, small_layer["generationSettings"]),
			convert_volume(file, small_layer["navVolume"].deref(), get_volume_tree(small_layer)),
			convert_volume_settings(file, large_layer["generationSettings"]),
			convert_volume(file, large_layer["navVolume"].deref(), get_volume_tree(large_layer)),
		};

		write_volume(blobs, map_name);
		ZONETOOL_INFO("navvolume \"%s\": %zu of %zu layers", map_name.data(), used_layers.size(), layers.size());
	}
}
