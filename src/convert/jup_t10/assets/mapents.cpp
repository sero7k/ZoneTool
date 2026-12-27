#include <std_include.hpp>

#include "../include.hpp"
#include "havok.hpp"
#include "mapents.hpp"
#include "xmodel.hpp"

#include <formats/xpak.hpp>
#include <io/filesystem.hpp>
#include <jup/xpak.hpp>
#include <utils/io.hpp>
#include <xsk/gsc/engine/iw9.hpp>

namespace zonetool::jup::converter::t10::mapents
{
	namespace
	{
		namespace target = zonetool::t10;

		enum entity_item_type : std::uint32_t
		{
			ENTITY_ITEM_STRING = 0,
			ENTITY_ITEM_GUID = 1,
			ENTITY_ITEM_VECTOR = 2,
		};

		constexpr std::uint64_t jup_guid_key = 0x1444C67E4377FD04;
		constexpr std::uint64_t t10_guid_key = 0x599A16313F87A971;

		const xsk::gsc::iw9::context& iw9_context()
		{
			static const auto context = []
			{
				auto result = std::make_unique<xsk::gsc::iw9::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::uint64_t scr_hash(const std::string_view name) // XHashScr (0x5AF0460)
		{
			constexpr std::uint8_t salt[]{0x7A, 0x74, 0x40, 0x66, 0x33, 0x79, 0x70, 0x28, 0x64, 0x5B, 0x6B, 0x6B, 0x64, 0x3D, 0x5F, 0x40};
			const auto lower = [](const char c)
			{
				return static_cast<std::uint8_t>(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
			};

			if (name.empty())
			{
				return 0;
			}

			auto hash = (lower(name[0]) ^ 0x1C2F2E3C8A257D07ull) * 0x10000000233ull;
			for (const auto c : salt)
			{
				hash = (hash ^ c) * 0x10000000233ull;
			}

			for (const auto c : name.substr(1))
			{
				hash = (hash ^ lower(c)) * 0x10000000233ull;
			}

			return hash;
		}

		std::optional<std::uint64_t> convert_key(const std::uint64_t key)
		{
			if (key == jup_guid_key)
			{
				return t10_guid_key;
			}

			const auto name = iw9_context().hash_name(key);
			if (name.starts_with("_id_"))
			{
				return {};
			}

			return scr_hash(name);
		}

		std::string convert_value(const std::uint64_t key, const std::string_view value)
		{
			if (key == scr_hash("model") && value.starts_with('?'))
			{
				return std::format("?0:{}", value.substr(1));
			}

			return std::string(value);
		}

		struct entity_item
		{
			std::uint64_t key;
			entity_item_type type;
			std::string string;
			std::uint32_t index;
		};

		using entity = std::vector<entity_item>;

		std::vector<entity> read_entities(const MapEntsEntityTable& table, unsigned int& dropped)
		{
			std::vector<entity> entities;
			for (auto i = 0u; i < table.itemCount; i++)
			{
				const auto item = table.items[i];
				if ((item & 0x80000000) || entities.empty())
				{
					entities.emplace_back();
				}

				const auto type = static_cast<entity_item_type>((item >> 28) & 7);
				const auto key_index = (item >> 20) & 0xFF;
				const auto data = item & 0xFFFFF;
				if (key_index >= table.keyCount)
				{
					dropped++;
					continue;
				}

				const auto key = convert_key(table.keys[key_index]);
				if (!key)
				{
					dropped++;
					continue;
				}

				entity_item converted{*key, type, {}, data};
				if (type == ENTITY_ITEM_STRING && data < table.stringPoolSize)
				{
					converted.string = convert_value(*key, &table.stringPool[data]);
				}

				entities.back().emplace_back(std::move(converted));
			}

			return entities;
		}

		void write_entities(const std::vector<entity>& entities, const MapEntsEntityTable& source, target::MapEntsEntityTable& table,
			utils::memory::allocator& allocator)
		{
			std::vector<std::uint32_t> items;
			std::vector<std::uint64_t> keys;
			std::vector<char> pool;
			std::unordered_map<std::uint64_t, std::uint32_t> key_indices;
			std::unordered_map<std::string, std::uint32_t> string_offsets;

			for (const auto& entity : entities)
			{
				auto first = true;
				for (const auto& item : entity)
				{
					auto key_index = key_indices.find(item.key);
					if (key_index == key_indices.end())
					{
						key_index = key_indices.emplace(item.key, static_cast<std::uint32_t>(keys.size())).first;
						keys.emplace_back(item.key);
					}

					auto data = item.index;
					if (item.type == ENTITY_ITEM_STRING)
					{
						auto offset = string_offsets.find(item.string);
						if (offset == string_offsets.end())
						{
							offset = string_offsets.emplace(item.string, static_cast<std::uint32_t>(pool.size())).first;
							pool.insert(pool.end(), item.string.begin(), item.string.end());
							pool.emplace_back(0);
						}

						data = offset->second;
					}

					items.emplace_back((first ? 0x80000000u : 0u) | (item.type << 28) | (key_index->second << 20) | data);
					first = false;
				}
			}

			table.itemCount = static_cast<unsigned int>(items.size());
			table.keyCount = static_cast<unsigned int>(keys.size());
			table.stringPoolSize = static_cast<unsigned int>(pool.size());
			table.items = allocator.allocate_array<unsigned int>(items.size());
			std::memcpy(table.items, items.data(), items.size() * sizeof(std::uint32_t));
			table.keys = allocator.allocate_array<std::uint64_t>(keys.size());
			std::memcpy(table.keys, keys.data(), keys.size() * sizeof(std::uint64_t));
			table.stringPool = allocator.allocate_array<char>(pool.size());
			std::memcpy(table.stringPool, pool.data(), pool.size());

			table.guidCount = source.guidCount;
			table.guids = reinterpret_cast<target::MapEntsGuid*>(allocator.allocate_array<target::MapEntsGuid>(source.guidCount));
			std::memcpy(table.guids, source.guids, sizeof(target::MapEntsGuid) * source.guidCount);
			table.vectorCount = source.vectorCount;
			table.vectors = allocator.allocate_array<vec3_t>(source.vectorCount);
			std::memcpy(table.vectors, source.vectors, sizeof(vec3_t) * source.vectorCount);
		}

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return result;
		}

		char* copy_bytes(const void* source, const std::size_t size, utils::memory::allocator& allocator)
		{
			return copy_array(static_cast<const char*>(source), size, allocator);
		}

		target::MapEntsUnknown18* convert_cell_tree(const MapEntsUnknown18* tree, utils::memory::allocator& allocator) // sub_8403F30
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::MapEntsUnknown18>();
			result->unknown0 = copy_bytes(tree->unknown0, 8 * tree->unknown10, allocator);
			result->unknown8 = copy_bytes(tree->unknown8, 0x18 * tree->unknown10, allocator);
			result->unknown10 = tree->unknown10;
			return result;
		}

		target::MapEntsUnknown38* convert_dyn_ent_tree(const MapEntsUnknown38* tree, utils::memory::allocator& allocator) // sub_2ACCB2A
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::MapEntsUnknown38>();
			result->unknown0 = convert_cell_tree(tree->unknown0, allocator);
			result->unknown8 = reinterpret_cast<unsigned int*>(copy_bytes(tree->unknown8, sizeof(unsigned int) * tree->unknown28, allocator));
			std::memcpy(result->unknown10, tree->unknown10, sizeof(result->unknown10));
			result->unknown28 = tree->unknown28;
			std::memcpy(result->unknown2C, tree->unknown2C, sizeof(result->unknown2C));
			return result;
		}

		void convert_dyn_ents(const MapEnts* asset, target::MapEntsDynEnts& result, const std::string& map_name, utils::memory::allocator& allocator)
		{
			result.dynEntCount = asset->dynEntCount[0];
			result.dynEntityListsCount = asset->dynEntityListsCount;
			result.dynEntListIds = reinterpret_cast<target::DynEntityListId*>(copy_bytes(asset->dynEntListIds, sizeof(DynEntityListId) * asset->dynEntityListsCount, allocator));
			result.dynEntNoSpatialCount = asset->dynEntNoSpatialCount[0];
			result.dynEntMaxClientHistoryCount = asset->dynEntMaxClientHistoryCount;
			std::memcpy(result.dynEntPosePartCounts, asset->dynEntPosePartCounts, sizeof(result.dynEntPosePartCounts));

			for (auto i = 0; i < 2; i++)
			{
				result.unknown220[i] = convert_dyn_ent_tree(asset->unknown368[i], allocator);
			}

			std::memcpy(result.unknown240, asset->unknown388, sizeof(result.unknown240));

			if (asset->dynEntCount[1] || asset->unknown378[0] || asset->unknown378[1] || asset->unknown390.count || asset->unknown3A0.count)
			{
				ZONETOOL_WARNING("mapents \"%s\": dynent data without a proven T10 slot is not converted", map_name.data());
			}
		}

		target::PhysicsAsset* physics_reference(const PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			return asset ? name_reference<target::PhysicsAsset>(asset->name.value, allocator) : nullptr;
		}

		std::optional<std::uint32_t> brush_model_index(const entity& entity)
		{
			const auto model_key = scr_hash("model");
			for (const auto& item : entity)
			{
				if (item.key == model_key && item.string.starts_with("?0:"))
				{
					return static_cast<std::uint32_t>(std::stoul(item.string.substr(3)));
				}
			}

			return {};
		}

		target::ScriptBrushModelDef** convert_brush_models(const MapEnts* asset, const std::string& map_name, const std::vector<entity>& entities,
			unsigned int& count, utils::memory::allocator& allocator)
		{
			std::map<std::uint32_t, const entity*> brush_entities;
			for (const auto& entity : entities)
			{
				if (const auto index = brush_model_index(entity))
				{
					brush_entities.try_emplace(*index, &entity);
				}
			}

			if (brush_entities.empty())
			{
				return nullptr;
			}

			count = brush_entities.rbegin()->first + 1;
			const auto result = allocator.allocate_array<target::ScriptBrushModelDef*>(count);
			const auto guid_key = t10_guid_key;
			const auto model_key = scr_hash("model");

			for (auto i = 0u; i < count; i++)
			{
				const auto def = allocator.allocate<target::ScriptBrushModelDef>();
				def->name = target::xhash(std::format("{}_brushmodel_{}", map_name, i));
				def->navObstacleIdx = 0xFFFF;
				result[i] = def;

				const auto submodel = i + 1;
				if (submodel < asset->numSubModels)
				{
					const auto& cmodel = asset->cmodels[submodel];
					def->physicsAsset = physics_reference(cmodel.physicsAsset, allocator);
					std::memcpy(def->midPoint, cmodel.bounds.midPoint, sizeof(def->midPoint));
					std::memcpy(def->halfSize, cmodel.bounds.halfSize, sizeof(def->halfSize));
					def->navObstacleIdx = cmodel.navObstacleIdx;
				}

				def->unknown7C = submodel + 1;

				const auto entity = brush_entities.find(i);
				if (entity == brush_entities.end())
				{
					continue;
				}

				auto brush_entity = *entity->second;
				for (auto& item : brush_entity)
				{
					if (item.key == model_key)
					{
						item.string = std::format("*{}", submodel);
					}

					if (item.key == guid_key && item.type == ENTITY_ITEM_GUID && item.index < asset->entityTable.guidCount)
					{
						std::memcpy(&def->guid, &asset->entityTable.guids[item.index], sizeof(def->guid));
					}
				}

				write_entities({brush_entity}, asset->entityTable, def->entityTable, allocator);
				target::script_brush_model::dump(def);
				add_csv_row(target::type_to_string(target::ASSET_TYPE_SCRIPTBRUSHMODEL), target::get_asset_name(target::ASSET_TYPE_SCRIPTBRUSHMODEL, def));
			}

			return result;
		}

		void convert_physics(const MapEntsUnknown48& source, target::MapGamePhysics& physics, utils::memory::allocator& allocator)
		{
			physics.recordCount = source.unknown0;
			if (source.unknown8 && source.unknown0)
			{
				physics.records = allocator.allocate_array<target::MapGamePhysicsRecord>(source.unknown0);
				for (auto i = 0u; i < source.unknown0; i++)
				{
					std::memcpy(physics.records[i].unknown0, source.unknown8[i].unknown0, sizeof(physics.records[i].unknown0));
					physics.records[i].physicsAsset = physics_reference(source.unknown8[i].physicsAsset, allocator);
				}
			}

			physics.unknown34 = source.unknown10;
			physics.unknown8 = copy_bytes(source.unknown18, 0x20 * source.unknown10, allocator);
			physics.unknown38 = source.unknown20;
			physics.unknown10 = copy_bytes(source.unknown28, 0x14 * source.unknown20, allocator);
			physics.unknown3C = source.unknown30;
			physics.unknown18 = copy_bytes(source.unknown38, 0x14 * source.unknown30, allocator);
			physics.unknown40 = source.unknown40;
			physics.unknown20 = copy_bytes(source.unknown48, 0xC * source.unknown40, allocator);
			physics.unknown28 = copy_bytes(source.unknown50, 2 * source.unknown0, allocator);
		}

		void convert_spawn_list(const MapEntsSpawnList& source, target::MapEntsSpawnList& list, utils::memory::allocator& allocator)
		{
			list.count = source.count;
			if (!source.records || !source.count)
			{
				return;
			}

			list.records = allocator.allocate_array<target::MapEntsSpawnRecord>(source.count);
			for (auto i = 0u; i < source.count; i++)
			{
				const auto& record = source.records[i];
				auto& converted = list.records[i];
				std::memcpy(converted.unknown0, record.unknown0, sizeof(converted.unknown0));
				converted.unknown4 = record.unknown4;
				converted.unknown8 = record.unknown8;
				converted.unknownC = record.unknownC;
				std::memcpy(converted.unknown10, record.unknown10, sizeof(record.unknown10));
				std::memcpy(converted.unknown10 + sizeof(record.unknown10), record.unknown10, sizeof(vec3_t)); // TODO: ground point, origin for now

				if (!record.unknown30 || !record.unknown28)
				{
					continue;
				}

				converted.entries = allocator.allocate_array<target::MapEntsSpawnRecordEntry>(record.unknown28);
				for (auto j = 0u; j < record.unknown28; j++)
				{
					std::uint64_t key{};
					std::memcpy(&key, record.unknown30[j].unknown0, sizeof(key));
					const auto converted_key = convert_key(key);
					if (!converted_key)
					{
						continue;
					}

					auto& entry = converted.entries[converted.entryCount++];
					entry.key = *converted_key;
					entry.unknown8 = record.unknown30[j].unknown8;
				}
			}
		}

		void convert_tree_node_headers(unsigned int* words, const std::size_t word_count) // jup sub_7FF7466A0D00, t10 sub_8400600
		{
			std::vector<std::size_t> nodes{0};
			while (!nodes.empty())
			{
				const auto node = nodes.back();
				nodes.pop_back();
				if (node >= word_count)
				{
					ZONETOOL_FATAL("spatial tree node %zu is outside the tree", node);
				}

				const auto header = words[node];
				const auto count = (header >> 27) & 0xF;
				const auto is_leaf = (header & 0x80000000) != 0;
				words[node] = (is_leaf ? 0x80000000 : 0) | count;

				if (!is_leaf)
				{
					for (auto i = 0u; i < count; i++)
					{
						nodes.push_back(node + words[node + 1 + i]);
					}
				}
			}
		}

		target::SpatialPartition_Tree* convert_spatial_tree(const SpatialPartition_Tree* tree, utils::memory::allocator& allocator)
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::SpatialPartition_Tree>();
			result->treeSize = tree->treeSize;
			result->tree = copy_bytes(tree->tree, tree->treeSize, allocator);
			if (tree->treeSize)
			{
				convert_tree_node_headers(reinterpret_cast<unsigned int*>(result->tree), tree->treeSize / 4);
			}
			result->alwaysListLength = static_cast<unsigned short>(tree->alwaysListLength);
			result->alwaysList = copy_array(tree->alwaysList, tree->alwaysListLength, allocator);
			return result;
		}

		void convert_decal_lists(const MapEnts* asset, target::MapEnts* result, utils::memory::allocator& allocator)
		{
			if (!asset->decalLists || !asset->decalListCount)
			{
				return;
			}

			result->decalListCount = asset->decalListCount;
			result->decalLists = allocator.allocate_array<target::MapEntsDecalList>(asset->decalListCount);
			for (auto i = 0u; i < asset->decalListCount; i++)
			{
				const auto& list = asset->decalLists[i];
				auto& converted = result->decalLists[i];
				converted.count = list.count;
				if (!list.records || !list.count)
				{
					continue;
				}

				converted.records = allocator.allocate_array<target::MapEntsDecalRecord>(list.count);
				for (auto j = 0u; j < list.count; j++)
				{
					const auto& record = list.records[j];
					auto& decal = converted.records[j];
					std::memcpy(decal.unknown0, record.unknown0, sizeof(decal.unknown0));
					std::memcpy(decal.unknown50, record.unknown50, sizeof(decal.unknown50));
					decal.material = record.material ? name_reference<target::Material>(record.material->name.value, allocator) : nullptr;
					decal.mask = record.mask ? name_reference<target::GfxDecalVolumeMask>(record.mask->name.value, allocator) : nullptr;
				}
			}
		}

		void dump_edge_list(const MapEdgeList* asset)
		{
			utils::memory::allocator allocator;
			const auto result = allocator.allocate<target::MapEdgeList>();
			result->name.value = asset->name.value;
			std::memcpy(result->mins, asset->mins, sizeof(result->mins));
			std::memcpy(result->maxs, asset->maxs, sizeof(result->maxs));
			result->transientIndex = asset->transientIndex;
			result->dynamicQueryTypes = asset->dynamicQueryTypes;
			result->staticQueryTypes = asset->staticQueryTypes;
			result->numDynamicEdges = asset->numDynamicEdges;
			result->numStaticEdges = asset->numStaticEdges;

			result->numEdges = asset->numEdges;
			result->edges = reinterpret_cast<decltype(result->edges)>(copy_bytes(asset->edges, sizeof(*asset->edges) * asset->numEdges, allocator));
			if (asset->edgeMetadata && asset->numEdges)
			{
				result->edgeMetadata = allocator.allocate_array<target::FlaggedEdgeMetadata>(asset->numEdges);
				for (auto i = 0u; i < asset->numEdges; i++)
				{
					const auto& metadata = asset->edgeMetadata[i];
					result->edgeMetadata[i].packedAdjacentNormal = metadata.packedAdjacentNormal;
					result->edgeMetadata[i].packedOpenAngle = metadata.packedOpenAngle;
					result->edgeMetadata[i].flags = metadata.flags | (metadata.unknown7 << 8);
				}
			}

			result->numEdgeOctrees = asset->numEdgeOctrees;
			result->edgeOctrees = reinterpret_cast<target::PMROctreeMetadata*>(copy_array(asset->edgeOctrees, asset->numEdgeOctrees, allocator));
			result->numEdgeOctreeNodeSet = asset->numEdgeOctreeNodeSet;
			result->edgeOctreeNodeSets = reinterpret_cast<target::PMROctreeNodeSet*>(copy_array(asset->edgeOctreeNodeSets, asset->numEdgeOctreeNodeSet, allocator));
			result->numEdgeIndices = asset->numEdgeIndices;
			result->edgeIndices = copy_array(asset->edgeIndices, asset->numEdgeIndices, allocator);
			result->numEdgeAdjacencyMetadata = asset->numEdgeAdjacencyMetadata;
			result->edgeAdjacencyMetadata = reinterpret_cast<target::EdgeAdjacencyMetadata*>(copy_array(asset->edgeAdjacencyMetadata, asset->numEdgeAdjacencyMetadata, allocator));
			result->numEdgeAdjacency = asset->numEdgeAdjacency;
			result->edgeAdjacency = reinterpret_cast<target::EdgeAdjacency*>(copy_array(asset->edgeAdjacency, asset->numEdgeAdjacency, allocator));

			target::map_edge_list::dump(result);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_EDGE_LIST), target::get_asset_name(target::ASSET_TYPE_EDGE_LIST, result));
		}

		target::MapEdgeList** convert_edge_lists(const MapEnts* asset, utils::memory::allocator& allocator)
		{
			if (!asset->edgeLists || !asset->numEdgeLists)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::MapEdgeList*>(asset->numEdgeLists);
			for (auto i = 0u; i < asset->numEdgeLists; i++)
			{
				if (const auto list = asset->edgeLists[i])
				{
					result[i] = name_reference<target::MapEdgeList>(list->name.value, allocator);
				}
			}

			return result;
		}

		void convert_scriptables(const MapEntsUnknown3C0& src, target::MapEntsScriptables& dst, utils::memory::allocator& allocator)
		{
			dst.instanceCount = src.instanceCount;
			dst.serverInstanceCount = src.serverInstanceCount;
			dst.serverFixedPartCount = src.serverFixedPartCount;
			dst.unknown10 = src.unknown20;
			dst.serverUsablePartCount = src.serverUsablePartCount;
			std::memcpy(dst.physicsLimits, src.physicsLimits, sizeof(dst.physicsLimits));

			if (src.instances && src.instanceCount)
			{
				dst.instances = allocator.allocate_array<target::MapEntsScriptableInstance>(src.instanceCount);
				for (auto i = 0u; i < src.instanceCount; i++)
				{
					const auto& si = src.instances[i];
					auto& di = dst.instances[i];
					di.def = si.def ? name_reference<target::ScriptableDef>(si.def->name.value, allocator) : nullptr;
					std::memcpy(di.unknown8, si.initialOrigin, 24); // initialOrigin + initialAngles
					// Deterministic non-zero 16-byte instance GUID at +0x20..+0x2F
					const auto guid_lo = 0x5343524950544142ull ^ (static_cast<std::uint64_t>(i + 1) * 0x9E3779B97F4A7C15ull);
					const auto guid_hi = 0x543130494E535400ull ^ (si.def ? si.def->name.value : 0ull) ^ static_cast<std::uint64_t>(i);
					std::memcpy(di.unknown8 + 0x18, &guid_lo, 8);
					std::memcpy(di.unknown8 + 0x20, &guid_hi, 8);
					di.classname = si.classname;
					di.target = si.target;
					di.targetname = si.targetname;
					di.script_linkname = si.script_linkname;
					di.script_linkto = si.script_linkto;
					di.script_noteworthy = si.script_noteworthy;
					di.unknown48 = si.unknown38;
					std::memcpy(di.unknown4C, &si.unknown3C, 4);
					const auto u50 = static_cast<std::uint16_t>(si.unknown40 >> 16);
					const auto decal_list_index = static_cast<std::uint16_t>(si.unknown44 & 0xFFFFu);
					std::uint16_t u4e{};
					std::memcpy(&u4e, di.unknown4C + 0x02, sizeof(u4e));
					const auto u56 = static_cast<std::uint16_t>((si.unknown44 >> 16) | (u4e ? 0u : 0x0800u));
					std::memcpy(di.unknown4C + 0x04, &u50, 2);
					std::memcpy(di.unknown4C + 0x06, &decal_list_index, 2);
					di.unknown54 = static_cast<unsigned int>(u56) << 16;
					di.unknown58 = nullptr;
				}
			}

			dst.unknown100 = src.unknown170;
			dst.unknownF8 = reinterpret_cast<target::MapEntsScriptableLimits*>(copy_bytes(src.unknown168, 0xC * src.unknown170, allocator));
		}

		void dump_game_objects(const MapEnts* asset, const std::string& map_name, utils::memory::allocator& allocator)
		{
			unsigned int dropped{};
			const auto entities = read_entities(asset->entityTable, dropped);
			if (dropped)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u entity keys have no T10 name and are dropped", map_name.data(), dropped);
			}

			const auto result = allocator.allocate<target::MapGameObjects>();
			result->name.value = asset->name.value;
			result->entities = allocator.allocate<target::MapGameEntities>();
			write_entities(entities, asset->entityTable, result->entities->entityTable, allocator);
			result->entities->scriptBrushModels = convert_brush_models(asset, map_name, entities, result->entities->scriptBrushModelCount, allocator);
			convert_physics(asset->unknown48, result->physics, allocator);

			target::map_game_objects::dump(result);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_GAME_OBJECTS), target::get_asset_name(target::ASSET_TYPE_MAP_GAME_OBJECTS, result));
		}

		void dump_fx_objects(const MapEnts* asset, const std::string& map_name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::MapFxObjects>();
			result->name.value = asset->name.value;

			const auto& src = asset->effects;
			auto& dst = result->effects;

			dst.oneshotEffectCount = src.oneshotEffectCount;
			if (src.oneshotEffects && src.oneshotEffectCount)
			{
				dst.oneshotEffects = allocator.allocate_array<target::MapEntsOneshotEffect>(src.oneshotEffectCount);
				for (auto i = 0u; i < src.oneshotEffectCount; i++)
				{
					const auto& in = src.oneshotEffects[i];
					auto& out = dst.oneshotEffects[i];
					std::memcpy(out.origin, in.origin, sizeof(out.origin));
					std::memcpy(out.angles, in.angles, sizeof(out.angles));
					std::memcpy(out.unknown18, in.unknown18, sizeof(out.unknown18));
					out.radius = in.radius;
					out.delayMsec = in.delayMsec;
					out.vfx = in.vfx ? name_reference<target::ParticleSystemDef>(in.vfx->name.value, allocator) : nullptr;
					out.priority = in.priority;
					out.unknown3B = in.unknown39;
					std::memcpy(out.areaSwap, in.areaSwap, sizeof(out.areaSwap));
					out.unknown3E = in.unknown3C;
				}
			}

			dst.oneshotEffectsTree = convert_spatial_tree(src.oneshotEffectsTree, allocator);
			dst.unknown18 = src.unknown18;
			dst.unknown20 = copy_array(src.unknown20, src.unknown18, allocator);

			dst.unknown28 = src.unknown28;
			if (src.unknown30 && src.unknown28)
			{
				dst.unknown30 = allocator.allocate_array<target::MapEntsEffectRecord40>(src.unknown28);
				for (auto i = 0u; i < src.unknown28; i++)
				{
					std::memcpy(&dst.unknown30[i], &src.unknown30[i], sizeof(target::MapEntsEffectRecord40));
					dst.unknown30[i].sounds = nullptr;
					dst.unknown30[i].vfx = src.unknown30[i].vfx ? name_reference<target::ParticleSystemDef>(src.unknown30[i].vfx->name.value, allocator) : nullptr;
				}
			}

			const auto convert_sound_users = [&](auto*& out, const auto* in, const unsigned int count)
			{
				if (!in || !count)
				{
					return;
				}

				out = allocator.allocate_array<std::remove_reference_t<decltype(*out)>>(count);
				for (auto i = 0u; i < count; i++)
				{
					std::memcpy(&out[i], &in[i], sizeof(in[i]));
					out[i].sounds = nullptr;
					out[i].unknown2A = 0;
					std::memcpy(out[i].areaSwap, in[i].areaSwap, sizeof(out[i].areaSwap));
				}
			};

			dst.unknown38 = src.unknown38;
			convert_sound_users(dst.unknown40, src.unknown40, src.unknown38);
			dst.unknown48 = src.unknown48;
			convert_sound_users(dst.unknown50, src.unknown50, src.unknown48);
			dst.unknown58 = src.unknown58;
			convert_sound_users(dst.unknown60, src.unknown60, src.unknown58);
			dst.unknown68 = src.unknown68;
			convert_sound_users(dst.unknown70, src.unknown70, src.unknown68);

			dst.unknown78 = convert_spatial_tree(src.unknown78, allocator);

			dst.unknown80 = src.unknown80;
			if (src.unknown88 && src.unknown80)
			{
				dst.unknown88 = allocator.allocate_array<target::MapEntsVfxSoundRecord>(src.unknown80);
				for (auto i = 0u; i < src.unknown80; i++)
				{
					const auto& in = src.unknown88[i];
					auto& out = dst.unknown88[i];
					std::memcpy(out.unknown0, in.unknown0, sizeof(out.unknown0));
					out.vfx = in.vfx ? name_reference<target::ParticleSystemDef>(in.vfx->name.value, allocator) : nullptr;
					out.radius = in.radius;
					out.priority = in.priority;
					out.unknown37 = in.unknown35;
					std::memcpy(out.areaSwap, in.areaSwap, sizeof(out.areaSwap));
				}
			}
			dst.unknown90 = convert_spatial_tree(src.unknown90, allocator);

			dst.unknown98 = src.unknown98;
			if (src.unknownA0 && src.unknown98)
			{
				dst.unknownA0 = allocator.allocate_array<target::MapEntsScriptStringPair>(src.unknown98);
				std::memcpy(dst.unknownA0, src.unknownA0, src.unknown98 * sizeof(target::MapEntsScriptStringPair));
			}

			result->unknown100 = asset->unknown760;
			result->unknown108 = copy_array(asset->unknown768, asset->unknown760, allocator);
			result->effectCount = asset->effectCount;

			if (asset->unknown750.count || asset->unknown770.count)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u + %u fx script string records are not converted", map_name.data(), asset->unknown750.count, asset->unknown770.count);
			}

			target::map_fx_objects::dump(result);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_FX_OBJECTS), target::get_asset_name(target::ASSET_TYPE_MAP_FX_OBJECTS, result));
		}

		const WaterVis* find_water_vis(const MapEnts* asset, const unsigned int body)
		{
			if (!asset->waterVis || !asset->unknown8A0 || asset->unknown8A0[body] >= asset->waterVisCount)
			{
				return nullptr;
			}

			const auto* vis = asset->waterVis[asset->unknown8A0[body]];
			return vis ? static_cast<const WaterVis*>(db_find_asset(ASSET_TYPE_WATERVIS, xhash_name(vis->name))) : nullptr;
		}

		target::GfxWaterDynamics* convert_water_dynamics(const MapEnts* asset, utils::memory::allocator& allocator)
		{
			if (!asset->waterDynamics || !asset->unknown890)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWaterDynamics>(asset->unknown890);
			for (auto i = 0u; i < asset->unknown890; i++)
			{
				const auto& source = asset->waterDynamics[i];
				auto& converted = result[i];

				converted.flags = source.flags | target::WATER_DYNAMICS_FLAG_UNKNOWN_800 | target::WATER_DYNAMICS_FLAG_UNKNOWN_1000;
				if (asset->unknown808 && i < asset->unknown800 && asset->unknown808[i].waterBodyType == WATER_BODY_MESH)
				{
					converted.flags |= target::WATER_DYNAMICS_FLAG_BODY_MASK_WEIGHT;
				}

				const auto* vis = find_water_vis(asset, i);
				if (vis && vis->unknownBC == 1)
				{
					converted.flags |= target::WATER_DYNAMICS_FLAG_UNKNOWN_10;
				}

				converted.waveCount = source.waveCount;
				std::memcpy(converted.unknown8, source.unknown8, sizeof(converted.unknown8));
				converted.unknown14 = source.unknown14;
				std::memcpy(converted.baseColor, source.baseColor, sizeof(converted.baseColor));
				std::memcpy(converted.unknown30, source.unknown24, sizeof(converted.unknown30));
				for (auto j = 0u; j < std::size(converted.particleLayers); j++)
				{
					const auto& layer = source.particleLayers[j];
					auto& converted_layer = converted.particleLayers[j];
					std::memcpy(converted_layer.unknown0, layer.unknown0, sizeof(converted_layer.unknown0));
					std::memcpy(converted_layer.unknown10, layer.unknown20, sizeof(converted_layer.unknown10));
					std::memcpy(converted_layer.unknown18, layer.unknown28, sizeof(converted_layer.unknown18));
				}

				if (asset->waterMaxDisplacement)
				{
					std::memcpy(converted.maxDisplacement, asset->waterMaxDisplacement[i], sizeof(converted.maxDisplacement));
				}

				std::memcpy(converted.unknown1E0, source.unknown204, sizeof(converted.unknown1E0));
				std::memcpy(converted.unknown224, source.unknown24C, sizeof(converted.unknown224));
				converted.unknown238 = 0.2f; // TODO: stock T10 value
				std::memcpy(converted.unknown23C, source.unknown24C + 0x18, sizeof(converted.unknown23C));
				std::ranges::fill(converted.unknown240, 1.0f);
				std::memcpy(converted.unknown24C, source.unknown268, sizeof(converted.unknown24C));
				std::memcpy(converted.unknown2A8, source.unknown2CC, sizeof(converted.unknown2A8));
				std::memcpy(converted.unknown2F4, source.unknown320, sizeof(converted.unknown2F4));
				std::memcpy(converted.unknown320, source.unknown340, sizeof(converted.unknown320));
				std::memcpy(converted.unknown390, source.unknown3AC, sizeof(converted.unknown390));
			}

			return result;
		}

		target::GfxWaterRawMesh* convert_water_raw_meshes(const MapEnts* asset, const std::string& map_name, utils::memory::allocator& allocator)
		{
			if (!asset->waterRawMeshes || !asset->waterRawMeshCount)
			{
				return nullptr;
			}

			const auto count = asset->waterRawMeshCount;
			const auto result = allocator.allocate_array<target::GfxWaterRawMesh>(count);
			static_assert(sizeof(target::GfxWaterRawMesh) == sizeof(GfxWaterRawMesh));
			std::memcpy(result, asset->waterRawMeshes, count * sizeof(target::GfxWaterRawMesh));

			for (auto body = 0u; asset->unknown808 && body < asset->unknown800; body++)
			{
				if (asset->unknown808[body].waterBodyType != WATER_BODY_MESH)
				{
					continue;
				}

				target::GfxWaterRawMesh* first{};
				vec3_t mins{};
				vec3_t maxs{};
				for (auto i = 0u; i < count; i++)
				{
					const auto& mesh = asset->waterRawMeshes[i];
					if (mesh.bodyIndex != body)
					{
						continue;
					}

					const auto is_first = !first;
					if (is_first)
					{
						first = &result[i];
						first->tileIndex = 0;
					}
					else if (mesh.firstIndex != first->firstIndex + first->indexCount)
					{
						ZONETOOL_WARNING("mapents \"%s\": the raw meshes of water body %u are not contiguous", map_name.data(), body);
						break;
					}
					else
					{
						first->indexCount += mesh.indexCount;
					}

					for (auto axis = 0u; axis < 3; axis++)
					{
						const auto low = mesh.bounds.midPoint[axis] - mesh.bounds.halfSize[axis];
						const auto high = mesh.bounds.midPoint[axis] + mesh.bounds.halfSize[axis];
						mins[axis] = is_first ? low : std::min(mins[axis], low);
						maxs[axis] = is_first ? high : std::max(maxs[axis], high);
					}
				}

				for (auto axis = 0u; first && axis < 3; axis++)
				{
					first->bounds.midPoint[axis] = (mins[axis] + maxs[axis]) * 0.5f;
					first->bounds.halfSize[axis] = (maxs[axis] - mins[axis]) * 0.5f;
				}
			}

			return result;
		}

		target::MapEnts* convert(const MapEnts* asset, const std::string& map_name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::MapEnts>();
			result->name.value = asset->name.value;

			result->unknown8 = asset->unknownA0;
			result->unknown78 = copy_bytes(asset->unknown108, 8 * asset->unknownA0, allocator);
			std::memcpy(result->unknown80, asset->unknown110, sizeof(result->unknown80));
			result->unknown10 = asset->unknownA8.unknown0;
			result->unknown18 = copy_bytes(asset->unknownA8.unknown8, 0x20 * asset->unknownA8.unknown0, allocator);

			convert_spawn_list(asset->spawnList, result->spawnList, allocator);
			if (asset->splineList.count)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u splines are not converted", map_name.data(), asset->splineList.count);
			}

			if (asset->havokEntsShapeData && asset->havokEntsShapeDataSize)
			{
				const auto converted = havok::convert_tagfile({asset->havokEntsShapeData, asset->havokEntsShapeDataSize}, map_name);
				result->havokEntsShapeDataSize = static_cast<unsigned int>(converted.size());
				result->havokEntsShapeData = copy_bytes(converted.data(), converted.size(), allocator);
			}

			result->transientZoneCount = asset->transientZoneCount;
			if (asset->transientZones && asset->transientZoneCount)
			{
				result->transientZones = allocator.allocate_array<target::MapEntsTrZone*>(asset->transientZoneCount);
				for (auto i = 0u; i < asset->transientZoneCount; i++)
				{
					if (asset->transientZones[i])
					{
						result->transientZones[i] = name_reference<target::MapEntsTrZone>(asset->transientZones[i]->name.value, allocator);
					}
				}
			}

			result->numEdgeLists = asset->numEdgeLists;
			result->edgeLists = convert_edge_lists(asset, allocator);
			result->edgeListSpatialTree = convert_spatial_tree(asset->edgeListSpatialTree, allocator);
			result->unknown98 = convert_cell_tree(asset->unknown3C0.unknown100, allocator);
			convert_dyn_ents(asset, result->dynEnts, map_name, allocator);
			convert_decal_lists(asset, result, allocator);

			auto convert_unknown_220 = [&](const MapEntsUnknown218& src, target::MapEntsUnknown220& dst)
			{
				dst.unknown0 = src.unknown0 ? allocator.duplicate_string(src.unknown0) : nullptr;
				std::memcpy(dst.unknown8, src.unknown8, sizeof(dst.unknown8));
				dst.unknown18 = src.unknown18 ? allocator.duplicate_string(src.unknown18) : nullptr;
				dst.unknown20 = src.unknown20 ? allocator.duplicate_string(src.unknown20) : nullptr;
				dst.unknown28 = src.unknown28;
				dst.unknown2C = src.unknown2C;
				dst.waterBodyType = static_cast<target::WaterBodyType>(src.waterBodyType);

				dst.unknown34 = src.unknown34;
				dst.unknown38 = copy_array(src.unknown38, src.unknown34, allocator);
				dst.unknown40 = src.unknown40;
				dst.unknown48 = copy_array(src.unknown48, src.unknown40, allocator);
				dst.unknown50 = src.unknown50;
				dst.unknown58 = copy_array(src.unknown58, src.unknown50, allocator);
				std::memcpy(dst.unknown60, src.unknown60, sizeof(dst.unknown60));

				if (src.unknown68)
				{
					dst.unknown68 = allocator.allocate<target::MapEntsUnknown220Data>();
					std::memcpy(dst.unknown68->unknown0, src.unknown68->unknown0, sizeof(dst.unknown68->unknown0));
					dst.unknown68->unknown58 = src.unknown68->unknown58;
					dst.unknown68->unknown60 = copy_bytes(src.unknown68->unknown60, 0x34 * src.unknown68->unknown58, allocator);
				}

				dst.unknown70 = src.unknown70;
				dst.unknown74 = src.unknown74;
				dst.unknown78 = copy_bytes(src.unknown78, 0x40 * src.unknown70, allocator);
				dst.unknown80 = src.unknown80;
				dst.unknown84 = src.unknown84;
				dst.unknown88 = copy_bytes(src.unknown88, 0xC * src.unknown80, allocator);
				dst.unknown90 = copy_array(src.unknown90, src.unknown84, allocator);
				std::memcpy(dst.unknown98, src.unknown98, sizeof(dst.unknown98));

				dst.unknownEC = src.unknownEC;
				dst.unknownF0 = src.unknownF0;
				dst.unknownF8 = copy_array(src.unknownF8, src.unknownEC, allocator);
				dst.unknown100 = src.unknown100;
				dst.unknown108 = copy_bytes(src.unknown108, src.unknown100, allocator);

				if (src.unknown110 && src.unknownF0)
				{
					dst.unknown110 = allocator.allocate_array<target::MapEntsUnknown220Record40>(src.unknownF0);
					for (auto i = 0u; i < src.unknownF0; i++)
					{
						const auto& sr = src.unknown110[i];
						auto& dr = dst.unknown110[i];
						dr.unknown0 = copy_bytes(sr.unknown10, sr.unknownC, allocator);
						dr.unknown8 = copy_bytes(sr.unknown20, sr.unknown18, allocator);
						dr.unknown10 = copy_array(sr.unknown30, sr.unknown28, allocator);
						dr.unknown18 = copy_bytes(sr.unknown40, sr.unknown38, allocator);
						std::memcpy(dr.unknown20, sr.unknown0, sizeof(dr.unknown20));
						dr.unknown2C = sr.unknownC;
						dr.unknown30 = sr.unknown18;
						dr.unknown34 = sr.unknown28;
						dr.unknown38 = sr.unknown38;
					}
				}

				std::memcpy(dst.unknown118, src.unknown118, sizeof(dst.unknown118));
				dst.unknown174 = src.unknown174;
				dst.unknown178 = src.unknown178;
				dst.unknown180 = copy_array(src.unknown180, src.unknown174, allocator);
				dst.unknown188 = src.unknown188;
				dst.unknown190 = copy_bytes(src.unknown190, src.unknown188, allocator);

				if (src.unknown198 && src.unknown178)
				{
					dst.unknown198 = allocator.allocate_array<target::MapEntsUnknown220Record18>(src.unknown178);
					for (auto i = 0u; i < src.unknown178; i++)
					{
						const auto& sr = src.unknown198[i];
						auto& dr = dst.unknown198[i];
						std::memcpy(dr.unknown0, sr.unknown0, sizeof(dr.unknown0));
						dr.unknown8 = sr.unknown8;
						dr.unknown10 = copy_array(sr.unknown10, sr.unknown8, allocator);
					}
				}

				std::memcpy(dst.unknown1A0, src.unknown1A0, sizeof(dst.unknown1A0));
				dst.unknown1E4 = src.unknown1E4;
				dst.unknown1E8 = src.unknown1E8;
				dst.unknown1F0 = copy_array(src.unknown1F0, src.unknown1E4, allocator);
				dst.unknown1F8 = src.unknown1F8;
				dst.unknown200 = copy_bytes(src.unknown200, src.unknown1F8, allocator);

				if (src.unknown208 && src.unknown1E8)
				{
					dst.unknown208 = allocator.allocate_array<target::MapEntsUnknown220Record60>(src.unknown1E8);
					for (auto i = 0u; i < src.unknown1E8; i++)
					{
						const auto& sr = src.unknown208[i];
						auto& dr = dst.unknown208[i];
						dr.unknown0 = copy_bytes(sr.unknown38, sr.unknown34, allocator);
						dr.unknown8 = copy_bytes(sr.unknown48, sr.unknown40, allocator);
						dr.unknown10 = copy_bytes(sr.unknown58, sr.unknown30, allocator);
						std::memcpy(dr.unknown18, sr.unknown0, sizeof(dr.unknown18));
						dr.unknown48 = sr.unknown30;
						dr.unknown4C = sr.unknown34;
						dr.unknown50 = sr.unknown40;
						std::memcpy(dr.unknown54, sr.unknown50, 8);
					}
				}

				std::memcpy(dst.unknown210, src.unknown210, sizeof(src.unknown210));
			};

			if (asset->unknown800 && asset->unknown808)
			{
				result->unknown5A0 = asset->unknown800;
				result->unknown5A8 = allocator.allocate_array<target::MapEntsUnknown220>(asset->unknown800);
				for (auto i = 0u; i < asset->unknown800; i++)
				{
					convert_unknown_220(asset->unknown808[i], result->unknown5A8[i]);
				}
			}

			if (asset->unknown810 && asset->unknown818)
			{
				result->unknown5B0 = asset->unknown810;
				result->unknown5B8 = copy_array(asset->unknown818, asset->unknown810, allocator);
			}

			convert_unknown_220(asset->unknown918, result->unknown6B8);

			if (asset->waterVisCount || asset->unknown890 || asset->unknown8B8)
			{
				result->unknown5F0 = asset->unknown850;
				if (asset->unknown858 && asset->unknown850)
				{
					result->unknown5F8 = allocator.allocate_array<target::MapEntsUnknown860Record>(asset->unknown850);
					for (auto i = 0u; i < asset->unknown850; i++)
					{
						const auto& sr = asset->unknown858[i];
						auto& dr = result->unknown5F8[i];
						dr.name = sr.name ? allocator.duplicate_string(sr.name) : nullptr;
						std::memcpy(dr.unknown8, sr.unknown8, sizeof(dr.unknown8));
						dr.unknown20 = sr.unknown20;
						dr.unknown28 = copy_bytes(sr.unknown28, 0x24 * sr.unknown20, allocator);
					}
				}

				std::memcpy(result->unknown600, asset->unknown860, sizeof(result->unknown600));
				result->unknown618 = convert_spatial_tree(asset->unknown878, allocator);

				result->waterVisCount = asset->waterVisCount;
				if (asset->waterVis && asset->waterVisCount)
				{
					result->waterVis = allocator.allocate_array<target::WaterVis*>(asset->waterVisCount);
					for (auto i = 0u; i < asset->waterVisCount; i++)
					{
						result->waterVis[i] = asset->waterVis[i] ? name_reference<target::WaterVis>(asset->waterVis[i]->name.value, allocator) : nullptr;
					}
				}

				result->unknown630 = asset->unknown890;
				result->unknown640 = copy_array(asset->unknown8A0, asset->unknown890, allocator);
				result->waterDynamics = convert_water_dynamics(asset, allocator);
				result->unknown648 = asset->unknown8A8;
				std::memcpy(result->unknown64C, asset->unknown8AC, sizeof(result->unknown64C));
				result->unknown658 = asset->unknown8B8;
				result->unknown65C = asset->unknown8BC;
				result->unknown660 = asset->unknown8C0;
				result->unknown664 = asset->unknown8C4;
				std::memcpy(result->unknown668, asset->unknown8C8, sizeof(result->unknown668));
				result->waterRawMeshCount = asset->waterRawMeshCount;
				result->unknown670 = asset->unknown8D0;
				result->unknown674 = asset->unknown8D4;

				result->unknown680 = copy_bytes(reinterpret_cast<const char*>(asset->waterMaxDisplacement), sizeof(vec2_t) * asset->unknown890, allocator);
				result->unknown690 = copy_bytes(asset->unknown8F0, 0x10 * asset->unknown8B8, allocator);
				result->unknown698 = copy_array(asset->unknown8F8, asset->unknown8C0 + asset->unknown8BC, allocator);
				result->unknown6A0 = copy_array(asset->unknown900, asset->unknown8C4, allocator);
				result->unknown6A8 = copy_bytes(asset->unknown908, 0x18 * asset->unknown8A8, allocator);
				result->unknown6B0 = copy_bytes(asset->unknown910, 0x24 * asset->unknown850, allocator);
				result->waterRawMeshes = convert_water_raw_meshes(asset, map_name, allocator);
				result->unknown8E0 = copy_bytes(asset->unknownB38, 0x1C * asset->unknown890, allocator);
				result->unknown8E8 = copy_bytes(asset->unknownB40, 0x10 * asset->unknown8D0, allocator);
				result->unknown8F0 = copy_array(asset->unknownB48, asset->unknown8D4, allocator);
			}

			if (asset->unknown3C0.instanceCount)
			{
				convert_scriptables(asset->unknown3C0, result->scriptables, allocator);
			}

			if (asset->numClientModels)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u client models are not converted", map_name.data(), asset->numClientModels);
			}

			return result;
		}

		template <typename T>
		T* zero_array(const std::size_t count, utils::memory::allocator& allocator)
		{
			return count ? allocator.allocate_array<T>(count) : nullptr;
		}
	}

	std::optional<std::array<float, 3>> worldspawn_vector(const MapEnts* asset, const std::string_view key)
	{
		unsigned int dropped = 0;
		const auto& table = asset->entityTable;
		const auto classname = scr_hash("classname");
		const auto wanted = scr_hash(key);
		for (const auto& entity : read_entities(table, dropped))
		{
			if (!std::ranges::any_of(entity, [&](const entity_item& item) { return item.key == classname && item.string == "worldspawn"; }))
			{
				continue;
			}

			for (const auto& item : entity)
			{
				std::array<float, 3> value{};
				if (item.key != wanted)
				{
					continue;
				}

				if (item.type == ENTITY_ITEM_VECTOR && item.index < table.vectorCount)
				{
					std::memcpy(value.data(), table.vectors[item.index], sizeof(vec3_t));
					return value;
				}

				if (item.type == ENTITY_ITEM_STRING && std::sscanf(item.string.data(), "%f %f %f", &value[0], &value[1], &value[2]) == 3)
				{
					return value;
				}
			}
		}

		return {};
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;
		const auto map_name = xhash_name(asset->name);
		dump_game_objects(asset, map_name, allocator);
		dump_fx_objects(asset, map_name, allocator);

		const auto converted = convert(asset, map_name, allocator);
		target::map_ents::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_ENTS), target::get_asset_name(target::ASSET_TYPE_MAP_ENTS, converted));
	}

	void dump(MapEdgeList* asset)
	{
		dump_edge_list(asset);
	}

	void dump(MapEntsTrZone* asset)
	{
		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::MapEntsTrZone>();
		result->name.value = asset->name.value;

		const auto& source = asset->clientTrigger;
		auto& triggers = result->clientTrigger;
		const auto count = source.trigger.count;
		triggers.trigger.count = count;
		triggers.trigger.models = reinterpret_cast<target::ClientTriggerModel*>(copy_array(source.trigger.models, count, allocator));
		triggers.trigger.hullCount = source.trigger.hullCount;
		triggers.trigger.hulls = reinterpret_cast<target::ClientTriggerHull*>(copy_array(source.trigger.hulls, source.trigger.hullCount, allocator));
		triggers.trigger.slabCount = source.trigger.slabCount;
		triggers.trigger.slabs = reinterpret_cast<target::TriggerSlab*>(copy_array(source.trigger.slabs, source.trigger.slabCount, allocator));

		triggers.triggerStringLength = source.triggerStringLength;
		triggers.triggerString = copy_array(source.triggerString, source.triggerStringLength, allocator);
		triggers.visionSetTriggers = copy_array(source.visionSetTriggers, count, allocator);
		triggers.triggerType = copy_array(source.triggerType, count, allocator);
		triggers.origins = copy_array(source.origins, count, allocator);
		triggers.scriptDelay = copy_array(source.scriptDelay, count, allocator);
		triggers.priority = copy_array(source.priority, count, allocator);
		triggers.unknown60 = copy_array(source.unknown68, (count + 7) >> 3, allocator);
		triggers.audioTriggers = copy_array(source.audioTriggers, count, allocator);
		triggers.unknown70 = copy_array(source.unknown78, count, allocator);
		triggers.blendLookup = copy_array(source.blendLookup, count, allocator);
		triggers.npcTriggers = copy_array(source.npcTriggers, count, allocator);
		triggers.audioRvbPanInfo = reinterpret_cast<target::CTAudRvbPanInfo*>(copy_array(source.audioRvbPanInfo, count, allocator));
		triggers.unknownA0Count = source.unknownA8Count;
		triggers.unknownA0 = copy_array(source.unknownA8, source.unknownA8Count, allocator);
		triggers.unknownB0 = zero_array<unsigned char>(count, allocator);
		triggers.unknownC8 = copy_array(source.unknownB0, count, allocator);
		triggers.unknownD8Count = source.unknownE8Count;
		triggers.unknownD8 = reinterpret_cast<target::TrZoneClientTriggersUnknownD8*>(copy_array(source.unknownE8, source.unknownE8Count, allocator));
		triggers.parent = copy_array(source.parent, count, allocator);
		triggers.spatialTree = convert_spatial_tree(source.spatialTree, allocator);
		triggers.unknownF8 = copy_array(source.unknownF0, count, allocator);
		triggers.unknown100 = zero_array<unsigned int>(count, allocator);

		if (source.linkTo && count)
		{
			triggers.linkTo = allocator.allocate_array<target::ClientEntityLinkToDef*>(count);
			for (auto i = 0u; i < count; i++)
			{
				triggers.linkTo[i] = reinterpret_cast<target::ClientEntityLinkToDef*>(copy_array(source.linkTo[i], 1, allocator));
			}
		}

		if (source.detailSoundBank || source.unknownC0Count || source.unknownD0Count)
		{
			ZONETOOL_WARNING("mapentstrzone \"%s\": trigger sound banks and two JUP trigger arrays are not converted", xhash_name(asset->name).data());
		}

		target::map_ents_tr_zone::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MAP_ENTS_TRZONE), target::get_asset_name(target::ASSET_TYPE_MAP_ENTS_TRZONE, result));
	}

	namespace
	{
		bool convert_scriptable_event(const std::string& def_name, const ScriptableEventDef& src, target::ScriptableEventDef& dst, utils::memory::allocator& allocator)
		{
			dst.unknown0 = src.base.name.value;
			dst.unknown8 = src.base.flags;
			std::memcpy(dst.unknownC, src.base.unknownC, sizeof(dst.unknownC));
			const auto* sb = reinterpret_cast<const std::uint8_t*>(&src.data) + 8; // skip base*

			auto alloc = [&](const std::size_t sz) -> std::uint8_t*
			{
				return allocator.allocate_array<std::uint8_t>(sz);
			};

			switch (src.type)
			{
			case 0x00: // StateChange
			{
				dst.type = 0x00;
				auto* d = alloc(0x18);
				std::memcpy(d, sb, 0x18);
				dst.data = d;
				return true;
			}
			case 0x01: // Wait
			{
				dst.type = 0x01;
				auto* d = alloc(0x0C);
				std::memcpy(d, sb, 0x0C);
				dst.data = d;
				return true;
			}
			case 0x06: // Model -> 0x07 (0x20)
			{
				dst.type = 0x07;
				auto* d = alloc(0x20);
				std::memcpy(d, sb, 0x20);
				const auto& sm = src.data.model;
				*reinterpret_cast<void**>(d + 0x08) = nullptr;
				if (sm.dataType == SCRIPTABLE_MODEL_DATA_MODEL && sm.model)
				{
					*reinterpret_cast<target::XModel**>(d + 0x08) = xmodel::reference(sm.model, allocator);
				}
				else if (sm.dataType == SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL && sm.compositeModel)
				{
					*reinterpret_cast<target::XCompositeModelDef**>(d + 0x08) = name_reference<target::XCompositeModelDef>(sm.compositeModel->name.value, allocator);
				}
				*reinterpret_cast<target::HudOutlineDef**>(d + 0x10) = sm.hudOutline
					? name_reference<target::HudOutlineDef>(sm.hudOutline->name.value, allocator) : nullptr;
				dst.data = d;
				return true;
			}
			case SCRIPTABLE_EVENT_COLLISION: // 0x07 -> 0x08 (0x28)
			{
				dst.type = 0x08;
				auto* d = alloc(0x28);
				const auto& collision = src.data.collision;
				std::memcpy(d, sb, 0x8);
				*reinterpret_cast<target::XModel**>(d + 0x20) = collision.model ? xmodel::reference(collision.model, allocator) : nullptr;
				dst.data = d;
				return true;
			}
			case 0x09: // -> 0x0A (0x18)
			{
				dst.type = 0x0A;
				auto* d = alloc(0x18);
				const auto& data = src.data.type09;
				std::memcpy(d, sb, 0x8);
				*reinterpret_cast<target::XModel**>(d + 0x10) = data.unknown10 ? xmodel::reference(data.unknown10, allocator) : nullptr;
				dst.data = d;
				return true;
			}
			case SCRIPTABLE_EVENT_MOVE: // 0x29 -> 0x2A (0x2C)
			{
				dst.type = 0x2A;
				auto* d = alloc(0x2C);
				std::memcpy(d, sb, 0x28);
				dst.data = d;
				return true;
			}
			case 0x33: // -> 0x34 (0x10)
			{
				dst.type = 0x34;
				auto* d = alloc(0x10);
				std::memcpy(d, sb, 0x10);
				dst.data = d;
				return true;
			}
			case 0x3B: // -> 0x3C (0x1)
			{
				dst.type = 0x3C;
				auto* d = alloc(0x1);
				d[0] = sb[0];
				dst.data = d;
				return true;
			}
			case SCRIPTABLE_EVENT_PFX: // 0x10 -> 0x11 (0xD0)
			{
				dst.type = 0x11;
				auto* d = alloc(0xD0);
				const auto& sp = src.data.particleFX;
				std::memcpy(d, sb, 0x38);
				std::uint16_t flags{};
				std::memcpy(&flags, sb, sizeof(flags));
				flags = static_cast<std::uint16_t>((flags & 0x7) | ((flags & ~0x7) << 1) | 0x8);
				std::memcpy(d, &flags, sizeof(flags));
				d[0x04] = 0; // keyed_ids count 0 (JUP u30 not converted to u64 keyed ids)
				d[0x05] = 0; // keyed_ids count 0
				std::memset(d + 0x18, 0, 0x20); // clear keyed_ids pointers
				*reinterpret_cast<const char**>(d + 0x38) = sp.unknown40 ? allocator.duplicate_string(sp.unknown40) : nullptr;
				*reinterpret_cast<const char**>(d + 0x68) = sp.effectAlias ? allocator.duplicate_string(sp.effectAlias) : nullptr;
				*reinterpret_cast<target::ParticleSystemDef**>(d + 0x70) = sp.effectDef.particleSystemDef
					? name_reference<target::ParticleSystemDef>(sp.effectDef.particleSystemDef->name.value, allocator) : nullptr;
				*reinterpret_cast<float*>(d + 0xAC) = 100.0f;
				*reinterpret_cast<float*>(d + 0xB8) = -1.0f;
				*reinterpret_cast<std::uint32_t*>(d + 0xC8) = 0x101u;
				dst.data = d;
				return true;
			}
			case SCRIPTABLE_EVENT_SOUND: // 0x11 -> 0x12 (0xB0)
			{
				dst.type = 0x12;
				const auto sound = allocator.allocate<target::ScriptableEventSoundDef>();
				const auto& ss = src.data.sound;
				sound->unknown2 = ss.unknownA;
				sound->unknown5 = ss.unknownB;
				sound->unknown6 = ss.unknownC;
				sound->unknown7 = ss.unknownD;
				sound->unknownC = ss.unknown10;
				sound->unknown18 = ss.unknown14;
				sound->unknown1C = ss.unknown18;
				sound->unknown20 = ss.unknown1C;
				sound->soundAlias = ss.soundAlias;
				sound->materialSfxTable = ss.materialSfxTable
					? name_reference<target::MaterialSfxTable>(ss.materialSfxTable->name.value, allocator) : nullptr;
				sound->unknown8C = 100.0f;
				sound->unknown98 = -1.0f;
				sound->unknownA8 = 0x101;
				dst.data = reinterpret_cast<std::uint8_t*>(sound);
				return true;
			}
			case SCRIPTABLE_EVENT_EXPLOSION: // 0x12 -> 0x13 (0x70)
			{
				dst.type = 0x13;
				auto* d = alloc(0x70);
				const auto& se = src.data.explosion;
				std::memcpy(d, sb, 0x38);
				*reinterpret_cast<const char**>(d + 0x00) = se.tagName ? allocator.duplicate_string(se.tagName) : nullptr;
				*reinterpret_cast<target::WeaponCompleteDef**>(d + 0x10) = se.weapon
					? name_reference<target::WeaponCompleteDef>(se.weapon->name.value, allocator) : nullptr;
				dst.data = d;
				return true;
			}
			case 0x21: // ApplyForce -> 0x23 (0x34)
			{
				dst.type = 0x23;
				auto* d = alloc(0x34);
				std::memcpy(d, sb, 0x34);
				dst.data = d;
				return true;
			}
			case 0x22: // ApplyAngularForce -> 0x24 (0x1C)
			{
				dst.type = 0x24;
				auto* d = alloc(0x1C);
				std::memcpy(d, sb, 0x1C);
				dst.data = d;
				return true;
			}
			default:
				ZONETOOL_WARNING("scriptable \"%s\": event type 0x%X is not converted", def_name.data(), src.type);
				return false;
			}
		}
	}

	void dump(ScriptableDef* asset)
	{
		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::ScriptableDef>();
		result->name.value = asset->name.value;
		result->unknown8 = asset->unknown8;
		result->unknown10Size = asset->numRootParts;
		if (asset->rootParts && asset->numRootParts)
		{
			result->unknown10 = allocator.allocate_array<unsigned char>(asset->numRootParts);
			std::memcpy(result->unknown10, asset->rootParts, asset->numRootParts);
		}
		result->nextScriptableDef = asset->nextScriptableDef
			? name_reference<target::ScriptableDef>(asset->nextScriptableDef->name.value, allocator) : nullptr;
		std::memcpy(&result->flags, asset->unknown18, sizeof(result->flags));
		std::memcpy(result->unknown2C, asset->unknown18 + 4, sizeof(result->unknown2C));

		result->numParts = asset->numParts;
		result->unknown5D = asset->partCount;
		result->numServerParts = asset->serverInstancedPartCount;
		result->unknown5F = asset->serverControlledPartCount;
		if (asset->serverParts && asset->serverInstancedPartCount && asset->serverInstancedPartCount != asset->numParts)
		{
			result->serverParts = allocator.allocate_array<unsigned char>(asset->serverInstancedPartCount);
			std::memcpy(result->serverParts, asset->serverParts, asset->serverInstancedPartCount);
		}

		std::memcpy(result->unknown1B, asset->unknown50, sizeof(result->unknown1B));
		result->maxNumDynEntPartsBase = asset->maxNumDynEntPartsBase;
		result->unknown6C = asset->unknown58;
		result->eventStreamSizeRequiredServer = asset->eventStreamSizeRequiredServer;
		result->eventStreamSizeRequiredClient = asset->eventStreamSizeRequiredClient;
		result->usablePartCount = asset->usablePartCount;
		result->ffMemCost = asset->ffMemCost;
		result->animationTreeName = asset->animationTreeName;
		std::memcpy(result->unknown8C, asset->unknown6C, 0x18);
		std::memcpy(result->unknown8C + 0x18, asset->unknown6C + 0x1C, 4); // maxDistance (JUP +0x88 -> T10 +0xA4)

		result->numXModels = asset->numXModels;
		if (asset->models && asset->numXModels)
		{
			result->models = allocator.allocate_array<target::XModel*>(asset->numXModels);
			for (auto i = 0u; i < asset->numXModels; i++)
			{
				result->models[i] = asset->models[i] ? xmodel::reference(asset->models[i], allocator) : nullptr;
			}
		}

		result->soundBankTransient = asset->soundBankTransient
			? name_reference<target::SndBankTransient>(asset->soundBankTransient->name.value, allocator) : nullptr;
		std::memcpy(result->unknownC0, asset->unknownA8, sizeof(result->unknownC0));

		if (asset->parts && asset->numParts)
		{
			result->parts = allocator.allocate_array<target::ScriptablePartDef>(asset->numParts);
			for (auto i = 0u; i < asset->numParts; i++)
			{
				const auto& sp = asset->parts[i];
				auto& dp = result->parts[i];
				std::memcpy(&dp, &sp, 0x20);
				dp.tagName = sp.tagName ? allocator.duplicate_string(sp.tagName) : nullptr;
				std::memcpy(dp.unknown28, &sp.scrTagName, 4);
				dp.numStates = sp.numStates;
				std::memcpy(dp.unknown40, sp.unknown38, sizeof(dp.unknown40));
				dp.numChildParts = sp.numChildParts;
				if (sp.childParts && sp.numChildParts)
				{
					dp.childParts = allocator.allocate_array<unsigned char>(sp.numChildParts);
					std::memcpy(dp.childParts, sp.childParts, sp.numChildParts);
				}
				dp.numDamageTagOverrides = sp.numDamageTagOverrides;
				if (sp.damageTagOverrides && sp.numDamageTagOverrides)
				{
					dp.damageTagOverrides = allocator.allocate_array<target::ScriptableDamageTagOverride>(sp.numDamageTagOverrides);
					for (auto j = 0u; j < sp.numDamageTagOverrides; j++)
					{
						std::memcpy(&dp.damageTagOverrides[j], &sp.damageTagOverrides[j], sizeof(target::ScriptableDamageTagOverride));
						dp.damageTagOverrides[j].tag = sp.damageTagOverrides[j].tag ? allocator.duplicate_string(sp.damageTagOverrides[j].tag) : nullptr;
					}
				}
				std::memcpy(dp.unknown68, &sp.eventStreamBufferOffsetServer, 8);

				if (sp.states && sp.numStates)
				{
					dp.states = allocator.allocate_array<target::ScriptableStateDef>(sp.numStates);
					for (auto s = 0u; s < sp.numStates; s++)
					{
						const auto& ss = sp.states[s];
						auto& ds = dp.states[s];
						ds.unknown0 = ss.base.name.value;
						ds.unknown8 = ss.base.flags;
						std::memcpy(ds.unknownC, ss.base.unknownC, sizeof(ds.unknownC));
						ds.unknown10 = ss.base.unknown10;
						ds.type = static_cast<target::ScriptableStateType>(ss.type);

						if (ss.base.events && ss.base.numEvents)
						{
							std::vector<target::ScriptableEventDef> converted;
							converted.reserve(ss.base.numEvents);
							for (auto e = 0u; e < ss.base.numEvents; e++)
							{
								target::ScriptableEventDef de{};
								if (convert_scriptable_event(xhash_name(asset->name), ss.base.events[e], de, allocator))
								{
									converted.push_back(de);
								}
							}
							ds.numEvents = static_cast<unsigned int>(converted.size());
							if (!converted.empty())
							{
								ds.events = allocator.allocate_array<target::ScriptableEventDef>(converted.size());
								std::memcpy(ds.events, converted.data(), converted.size() * sizeof(target::ScriptableEventDef));
							}
						}

						if (ss.type == SCRIPTABLE_STATE_HEALTH)
						{
							auto* h = allocator.allocate<target::ScriptableStateHealthDef>();
							const auto* sh = reinterpret_cast<const std::uint8_t*>(&ss.data.health) + 8; // skip base*
							std::memcpy(h, sh, 0x48);
							h->unknown8 = ss.data.health.scrScriptId;
							ds.health = h;
						}
						else if (ss.type == SCRIPTABLE_STATE_SCRIPTED)
						{
							auto* sc = allocator.allocate<target::ScriptableStateScriptedDef>();
							const auto* ssc = reinterpret_cast<const std::uint8_t*>(&ss.data.scripted) + 8;
							std::memcpy(sc, ssc, sizeof(target::ScriptableStateScriptedDef));
							sc->unknown8 = ss.data.scripted.scrScriptId;
							ds.scripted = sc;
						}
					}
				}
			}
		}

		target::scriptable_def::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SCRIPTABLE), target::get_asset_name(target::ASSET_TYPE_SCRIPTABLE, result));
	}

	namespace
	{
		constexpr std::uint64_t t10_default_speaker_map = 0x5c949ddf87763ba7ull;
		constexpr std::uint64_t t10_default_occlusion = 0x158dc881c71a3838ull;

		bool is_known_t10_speaker_map(const std::uint64_t hash)
		{
			return hash == 0x5c949ddf87763ba7ull
				|| hash == 0x2db3e00d85bac4feull
				|| hash == 0x305e10657d16f1bdull;
		}

		bool is_owned_snd_asset(const SndAsset* sa)
		{
			return sa && sa->seekTableSize > 0 && sa->opusDataSize > 0;
		}

		void convert_snd_alias_data(const SndAliasModifiers& src, target::SndAliasData& dst, utils::memory::allocator& allocator)
		{
			const auto spkr_hash = (src.reverbPreset && is_known_t10_speaker_map(src.reverbPreset->name.value))
				? src.reverbPreset->name.value
				: t10_default_speaker_map;
			dst.speakerMap = name_reference<target::SoundSpeakerMap>(spkr_hash, allocator);
			dst.occlusionSetting = name_reference<target::SndOcclusionSetting>(t10_default_occlusion, allocator);

			const auto* sb = reinterpret_cast<const std::uint8_t*>(&src);
			auto* db = reinterpret_cast<std::uint8_t*>(&dst);

			std::memcpy(db + 0x40, sb + 0x28, 0x28); // distMin/Max, volMin/Max, pitchMin/Max, donutFadeEnd, u44, u48[2]
			std::memcpy(db + 0x88, sb + 0x64, 0x50); // reverb/lpf/hpf/weights/sends/0xAC=0.2512/0xB0

			const auto priority_min = static_cast<float>(src.unknownB4 ? src.unknownB4 : 10u);
			const auto one = 1.0f;
			std::memcpy(db + 0xD8, &priority_min, 4);
			std::memcpy(db + 0xDC, &src.distMin, 4);
			std::memcpy(db + 0xE0, &src.distMax, 4);
			std::memcpy(db + 0xE8, &one, 4);
			std::memcpy(db + 0xF0, sb + 0xC8, 6); // fadeMsec, loopFadeMsec, maxDurationDsec

			static constexpr std::uint8_t stock_island_tail[22] =
			{
				0xCE, 0x4D, 0x03, 0x8A, 0x8A, 0x8A, 0x40, 0xB2,
				0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x0D, 0x00,
				0xB5, 0x00, 0x00, 0x07, 0x00, 0x00,
			};
			std::memcpy(db + 0xFE, stock_island_tail, sizeof(stock_island_tail));
		}

		void build_snd_alias_index(const target::SndAliasList* lists, const unsigned int count, unsigned int* out_index)
		{
			if (!count || !out_index)
			{
				return;
			}

			auto* entries = reinterpret_cast<target::SndIndexEntry*>(out_index);
			for (auto i = 0u; i < count; i++)
			{
				entries[i].value = 0xFFFF;
				entries[i].next = 0xFFFF;
			}

			std::vector<bool> placed(count, false);
			for (auto i = 0u; i < count; i++)
			{
				const auto bucket = static_cast<unsigned int>(lists[i].aliasHash % count);
				if (entries[bucket].value == 0xFFFF)
				{
					entries[bucket].value = static_cast<unsigned short>(i);
					placed[i] = true;
				}
			}

			auto free_slot = 0u;
			for (auto i = 0u; i < count; i++)
			{
				if (placed[i])
				{
					continue;
				}
				while (free_slot < count && entries[free_slot].value != 0xFFFF)
				{
					free_slot++;
				}
				if (free_slot >= count)
				{
					break;
				}

				auto cur = static_cast<unsigned int>(lists[i].aliasHash % count);
				while (entries[cur].next != 0xFFFF)
				{
					cur = entries[cur].next;
				}
				entries[cur].next = static_cast<unsigned short>(free_slot);
				entries[free_slot].value = static_cast<unsigned short>(i);
				free_slot++;
			}
		}

		void convert_sound_bank(const SndBank& src, target::SndBank& dst, const bool is_transient, utils::memory::allocator& allocator)
		{
			dst.name.value = src.name.value;
			std::memcpy(dst.unknown8, &src.unknown8, 0x18); // unknown8, unknown10, unknown18

			auto* shared_u10 = allocator.allocate_array<char>(0x20);
			shared_u10[0x18] = 0x18;

			std::vector<target::SndAliasList> out_lists;
			std::uint64_t loaded_bytes = 0;

			if (src.alias && src.aliasCount)
			{
				out_lists.reserve(src.aliasCount);
				for (auto i = 0u; i < src.aliasCount; i++)
				{
					const auto& sl = src.alias[i];
					if (!sl.head || !sl.count)
					{
						continue;
					}

					std::vector<const SndAlias*> kept;
					kept.reserve(sl.count);
					for (auto j = 0u; j < sl.count; j++)
					{
						if (is_owned_snd_asset(sl.head[j].asset))
						{
							kept.push_back(&sl.head[j]);
						}
					}

					if (kept.empty())
					{
						continue;
					}

					target::SndAliasList dl{};
					dl.count = static_cast<unsigned short>(kept.size());
					dl.head = allocator.allocate_array<target::SndAlias>(kept.size());
					dl.aliasHash = sl.aliasHash;
					std::memcpy(dl.unknown20, &sl.distMin, 4);
					std::memcpy(dl.unknown20 + 4, &sl.distMax, 4);

					const auto seq_val = static_cast<std::uint16_t>(0x0008);
					std::memcpy(dl.unknown2E, &seq_val, 2);
					dl.unknown2E[0x02] = 0x03; // +0x30
					dl.unknown2E[0x07] = static_cast<char>(sl.unknown20[0]); // +0x35 pickMode
					dl.unknown2E[0x08] = static_cast<char>(sl.unknown20[1]); // +0x36 isDonut
					const auto is_3d = sl.distMax > 0.0f;
					dl.unknown2E[0x09] = is_3d ? 1 : 0; // +0x37
					dl.unknown2E[0x0A] = is_3d ? 1 : 0; // +0x38
					dl.unknown39[0] = static_cast<char>((is_3d ? 0x04 : 0x00) | ((sl.looping & 3u) << 3));

					for (std::size_t j = 0; j < kept.size(); j++)
					{
						const auto& sa = *kept[j];
						auto& da = dl.head[j];
						if (sa.modifiers)
						{
							da.data = allocator.allocate<target::SndAliasData>();
							convert_snd_alias_data(*sa.modifiers, *da.data, allocator);
						}
						da.unknown10 = shared_u10;
						da.aliasHash = sa.aliasHash;
						da.asset = name_reference<target::SndAsset>(sa.asset->name.value, allocator);
						da.unknown30 = sa.unknown38;

						if (sa.asset->loadType != 8)
						{
							loaded_bytes += static_cast<std::uint64_t>(sa.asset->seekTableSize) + sa.asset->opusDataSize;
						}
					}

					out_lists.push_back(dl);
				}
			}

			dst.aliasCount = static_cast<unsigned int>(out_lists.size());
			if (!out_lists.empty())
			{
				dst.alias = allocator.allocate_array<target::SndAliasList>(out_lists.size());
				std::memcpy(dst.alias, out_lists.data(), out_lists.size() * sizeof(target::SndAliasList));
				dst.aliasIndex = allocator.allocate_array<unsigned int>(out_lists.size());
				build_snd_alias_index(dst.alias, dst.aliasCount, dst.aliasIndex);
			}

			dst.unknown40Count = src.unknown138Count;
			if (src.unknown138 && src.unknown138Count)
			{
				dst.unknown40 = allocator.allocate_array<target::SndBankUnknown148>(src.unknown138Count);
				for (auto i = 0u; i < src.unknown138Count; i++)
				{
					std::memcpy(&dst.unknown40[i], &src.unknown138[i], sizeof(target::SndBankUnknown148));
					dst.unknown40[i].unknown8 = src.unknown138[i].unknown8 ? allocator.duplicate_string(src.unknown138[i].unknown8) : nullptr;
					dst.unknown40[i].unknown18 = src.unknown138[i].unknown18 ? allocator.duplicate_string(src.unknown138[i].unknown18) : nullptr;
				}
			}

			const auto loaded_u32 = static_cast<std::uint32_t>(std::min<std::uint64_t>(loaded_bytes, 0xFFFFFFFFull));
			std::memcpy(dst.unknown50, &loaded_u32, 4);
			const auto bank_flags = is_transient ? 0ull : 0x10000ull;
			std::memcpy(dst.unknown58, &bank_flags, 8);
		}
	}

	void dump(SndAsset* asset)
	{
		if (!asset)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::SndAsset>();
		result->name.value = asset->name.value;

		const auto streamed = asset->loadType == 8;
		std::uint64_t key = 0;
		if (streamed)
		{
			std::memcpy(&key, asset->unknown18, sizeof(key));
			std::memcpy(result->streamed.unknown0, &key, sizeof(key));
			result->flags = 0x08;
		}
		else
		{
			key = asset->data.size | (static_cast<std::uint64_t>(asset->data.flags) << 32);
			result->data.data = nullptr;
			result->data.size = asset->data.size;
			result->data.flags = asset->data.flags & 0x7FFFFFFFu;
			result->flags = 0x00;
		}

		if (key)
		{
			if (const auto blob = zonetool::jup::xpak::read(key))
			{
				const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
				if (!utils::io::write_file(path, *blob, false))
				{
					ZONETOOL_ERROR("sndasset \"%s\": failed to write xpak entry %016llx", xhash_name(asset->name).data(), key);
				}
			}
			else
			{
				ZONETOOL_WARNING("sndasset \"%s\": missing JUP xpak entry %016llx", xhash_name(asset->name).data(), key);
			}
		}

		auto* out = reinterpret_cast<std::uint8_t*>(result);
		std::memcpy(out + 0x20, &asset->seekTableSize, 4);
		std::memcpy(out + 0x24, &asset->opusDataSize, 4);
		std::memcpy(out + 0x28, &asset->frameCount, 4);
		std::memcpy(out + 0x2C, &asset->hybridPcmSize, 4);

		out[0x31] = static_cast<std::uint8_t>((asset->format & 0x0Fu) | (asset->looping ? 0x10u : 0x00u));
		const auto rate = static_cast<std::uint16_t>(asset->frameRate ? asset->frameRate : 48000u);
		const std::uint16_t env_t0 = 0;
		const std::uint16_t env_t1 = asset->preSkip;
		const std::uint16_t env_t2 = std::max(asset->preSkip, asset->endPad);
		std::memcpy(out + 0x32, &rate, 2);
		std::memcpy(out + 0x34, &env_t0, 2);
		std::memcpy(out + 0x36, &env_t1, 2);
		std::memcpy(out + 0x38, &env_t2, 2);
		std::memcpy(out + 0x3A, asset->envelopeLoudness, 4);
		out[0x3E] = asset->channelCount ? asset->channelCount : 1;
		out[0x3F] = 0;

		target::snd_asset::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SNDASSET), target::get_asset_name(target::ASSET_TYPE_SNDASSET, result));
	}

	void dump(SndBank* asset)
	{
		if (!asset)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::SndBank>();
		convert_sound_bank(*asset, *result, false, allocator);

		target::sound_bank::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SOUND_BANK), target::get_asset_name(target::ASSET_TYPE_SOUND_BANK, result));
	}

	void dump(SndBankTransient* asset)
	{
		if (!asset)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::SndBankTransient>();
		convert_sound_bank(*asset, *result, true, allocator);

		target::sound_bank_transient::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SOUND_BANK_TRANSIENT), target::get_asset_name(target::ASSET_TYPE_SOUND_BANK_TRANSIENT, result));
	}
}
