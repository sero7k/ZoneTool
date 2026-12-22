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

		std::string convert_mesh(const tagfile::file& file, const tagfile::value& source, const std::string& map_name)
		{
			using mesh = target::hkaiNavMesh;

			auto faces = get_elements<target::hkaiNavMeshFace>(file, source["faces"]);
			auto edges = get_elements<target::hkaiNavMeshEdge>(file, source["edges"]);
			const auto materials = get_elements<std::uint32_t>(file, source["faceData"]);
			const auto edge_count = edges.size();
			const auto is_user_edge = [](const auto& edge) { return (edge.flags & target::HKAI_EDGE_USER) != 0; };
			edges.erase(std::ranges::find_if(edges, is_user_edge), edges.end());
			if (std::ranges::any_of(faces, [&](const auto& face) { return face.startEdgeIndex + face.numEdges > static_cast<int>(edges.size()); }))
			{
				throw std::runtime_error("navmesh: a face uses an edge after the first user edge");
			}

			std::vector<target::hkaiNavMeshFaceData> face_data;
			for (auto i = 0u; i < faces.size(); i++)
			{
				faces[i].startUserEdgeIndex = -1; // TODO: traversals need BO3 negotiation nodes
				faces[i].numUserEdges = 0;
				face_data.push_back({materials[i] & 0xFFFF, 0});
			}

			packfile::writer output;
			const auto mediator = output.add_object("hkaiStaticTreeNavMeshQueryMediator", sizeof(target::hkaiStaticTreeNavMeshQueryMediator));
			const auto tree = add_tree(output, file, source["cachedFaceIterator"].deref()["tree"].deref());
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

		std::string convert_volume(const tagfile::file& file, const tagfile::value& source)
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

			const auto tree = add_tree(output, file, source["cachedCellIterator"].deref()["tree"].deref());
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
	}

	void dump(const NavMesh* mesh, const std::string& map_name)
	{
		const auto shared_data = mesh ? read_tagfile(mesh->streamKey1) : std::nullopt;
		const auto cell_data = mesh && mesh->entryCount ? read_tagfile(mesh->entries[0].streamKey) : std::nullopt;
		if (!shared_data || !cell_data)
		{
			ZONETOOL_ERROR("map \"%s\" has no navmesh data, BO3 does not load a map without one", map_name.data());
			return;
		}

		if (mesh->entryCount > 1)
		{
			ZONETOOL_WARNING("navmesh \"%s\": only cell 0 of %u is converted", map_name.data(), mesh->entryCount);
		}

		const tagfile::file shared(*shared_data);
		const tagfile::file cell(*cell_data);
		std::string blobs[] =
		{
			convert_mesh_settings(shared, shared.root()["generationSettings"]),
			make_empty_array("hkaiUserEdgePairArray", sizeof(target::hkaiUserEdgePairArray)),
			convert_graph(cell, cell.root()["clusterGraph"].deref()),
			convert_mesh(cell, cell.root()["navMesh"].deref(), map_name),
			make_string_object(),
			make_empty_array("hkaiNavMeshClearanceCacheSeeder", sizeof(target::hkaiNavMeshClearanceCacheSeeder)),
		};

		const auto name = std::format("maps/mp/{}_navmesh", map_name);
		target::NavMeshData converted{};
		converted.name = name.data();
		std::ranges::transform(blobs, converted.blobs, make_blob);
		write_asset(target::ASSET_TYPE_NAVMESH, &converted, name);
	}

	void dump(const NavVolume* volume, const std::string& map_name)
	{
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
			convert_volume(file, small_layer["navVolume"].deref()),
			convert_volume_settings(file, large_layer["generationSettings"]),
			convert_volume(file, large_layer["navVolume"].deref()),
		};

		const auto name = std::format("maps/mp/{}_navvolume", map_name);
		target::NavVolume converted{};
		converted.name = name.data();
		std::ranges::transform(blobs, converted.data, make_blob);
		write_asset(target::ASSET_TYPE_NAVVOLUME, &converted, name);
		ZONETOOL_INFO("navvolume \"%s\": %zu of %zu layers", map_name.data(), used_layers.size(), layers.size());
	}
}
