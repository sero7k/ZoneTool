#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "scriptable.hpp"
#include "scriptfile.hpp"
#include "sound.hpp"
#include "gfxworld.hpp"
#include "havok.hpp"
#include "xmodel.hpp"

#include <xsk/gsc/engine/iw8.hpp>

namespace zonetool::iw8::converter::iw9::mapents
{
	namespace
	{
		namespace target = zonetool::iw9;

		xsk::gsc::iw8::context& source_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::iw8::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::uint64_t entity_key_hash(const std::string_view name) // 0x33E17D7
		{
			auto hash = 0x79D6530B0BB9B5D1ull;
			for (const auto c : name)
			{
				hash ^= static_cast<unsigned char>(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
				hash *= 0x10000000233ull;
			}
			return hash;
		}

		std::string_view next_token(const std::string_view source, std::size_t& pos)
		{
			while (pos < source.size() && std::isspace(static_cast<unsigned char>(source[pos])))
			{
				pos++;
			}

			if (pos >= source.size())
			{
				return {};
			}

			const auto begin = pos;
			if (source[pos] == '"')
			{
				const auto end = source.find('"', pos + 1);
				pos = end == std::string_view::npos ? source.size() : end + 1;
				return source.substr(begin, pos - begin);
			}

			if (source[pos] == '{' || source[pos] == '}')
			{
				return source.substr(pos++, 1);
			}

			while (pos < source.size() && !std::isspace(static_cast<unsigned char>(source[pos])) && source[pos] != '"')
			{
				pos++;
			}

			return source.substr(begin, pos - begin);
		}

		std::string_view unquote(const std::string_view token)
		{
			return token.size() >= 2 && token.front() == '"' ? token.substr(1, token.size() - 2) : token;
		}

		std::string read_key(const std::string_view source, std::size_t& pos)
		{
			const auto key = next_token(source, pos);
			std::uint32_t id{};
			if (key.front() == '"' || std::from_chars(key.data(), key.data() + key.size(), id).ptr != key.data() + key.size())
			{
				return std::string(unquote(key));
			}

			if (id == 0)
			{
				return std::string(unquote(next_token(source, pos)));
			}

			return source_context().token_name(id);
		}

		bool is_vector_key(const std::string_view name)
		{
			return name == "origin" || name == "angles" || name == "_csm_bound_center" || name == "_csm_bound_halfsize";
		}

		bool parse_vector(const std::string_view value, vec3_t& out)
		{
			std::size_t pos{};
			for (auto i = 0; i < 3; i++)
			{
				while (pos < value.size() && value[pos] == ' ')
				{
					pos++;
				}

				const auto result = std::from_chars(value.data() + pos, value.data() + value.size(), out[i]);
				if (result.ec != std::errc{})
				{
					return false;
				}

				pos = result.ptr - value.data();
			}

			return pos == value.size();
		}

		using entity = std::vector<std::pair<std::string, std::string>>;

		std::string_view entity_value(const entity& current, const std::string_view key)
		{
			const auto pair = std::ranges::find(current, key, &entity::value_type::first);
			return pair != current.end() ? std::string_view(pair->second) : std::string_view();
		}

		bool is_unported_entity(const entity& current) // TODO: narrow, error 5225 is in this set
		{
			const auto classname = entity_value(current, "classname");
			if (classname == "script_origin")
			{
				return entity_value(current, "targetname") != "minimap_corner";
			}

			return classname == "collmap_scriptable" || classname.starts_with("script_struct_infil");
		}

		std::vector<entity> parse_entities(const MapEnts* asset, unsigned int& dropped_keys, unsigned int& dropped_entities)
		{
			std::vector<entity> entities;
			if (!asset->entityString)
			{
				return entities;
			}

			const std::string_view source(asset->entityString, std::strlen(asset->entityString));
			std::size_t pos{};
			for (auto token = next_token(source, pos); !token.empty(); token = next_token(source, pos))
			{
				if (token != "{")
				{
					continue;
				}

				auto& current = entities.emplace_back();
				while (true)
				{
					auto peek = pos;
					const auto next = next_token(source, peek);
					if (next.empty() || next == "}")
					{
						pos = peek;
						break;
					}

					auto name = read_key(source, pos);
					const auto value = unquote(next_token(source, pos));
					if (name.starts_with("_id_"))
					{
						dropped_keys++;
						continue;
					}

					current.emplace_back(std::move(name), std::string(value));
				}

				std::ranges::sort(current, {}, &entity::value_type::first);
				if (is_unported_entity(current))
				{
					entities.pop_back();
					dropped_entities++;
				}
			}

			return entities;
		}

		enum entity_item_type : std::uint32_t
		{
			ENTITY_ITEM_STRING = 0,
			ENTITY_ITEM_VECTOR = 2,
		};

		void convert_entity_table(const MapEnts* asset, target::MapEntsEntityTable& table, utils::memory::allocator& allocator)
		{
			auto dropped_keys = 0u;
			auto dropped_entities = 0u;
			const auto entities = parse_entities(asset, dropped_keys, dropped_entities);
			if (dropped_entities)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u script_origin, collmap_scriptable and infil struct entities are dropped", asset->name, dropped_entities);
			}

			std::vector<std::uint32_t> items;
			std::vector<std::uint64_t> keys;
			std::unordered_map<std::string, std::uint32_t> key_indices;
			std::vector<std::array<float, 3>> vectors;
			std::string pool;
			std::unordered_map<std::string, std::uint32_t> pool_offsets;

			const auto add_string = [&](const std::string& value)
			{
				const auto [entry, inserted] = pool_offsets.try_emplace(value, static_cast<std::uint32_t>(pool.size()));
				if (inserted)
				{
					pool.append(value);
					pool.push_back('\0');
				}
				return entry->second;
			};

			for (const auto& current : entities)
			{
				auto first = true;
				for (const auto& [name, value] : current)
				{
					const auto [key, inserted] = key_indices.try_emplace(name, static_cast<std::uint32_t>(keys.size()));
					if (inserted)
					{
						keys.emplace_back(entity_key_hash(name));
					}

					vec3_t vector{};
					std::uint32_t type = ENTITY_ITEM_STRING;
					std::uint32_t data{};
					if (is_vector_key(name) && parse_vector(value, vector))
					{
						type = ENTITY_ITEM_VECTOR;
						data = static_cast<std::uint32_t>(vectors.size());
						vectors.push_back({vector[0], vector[1], vector[2]});
					}
					else
					{
						data = add_string(value);
					}

					items.emplace_back((first ? 0x80000000u : 0u) | (type << 28) | (key->second << 20) | data);
					first = false;
				}
			}

			if (keys.size() > 0x100 || pool.size() > 0x100000 || vectors.size() > 0x100000)
			{
				ZONETOOL_FATAL("mapents \"%s\": %zu keys, %zu string bytes and %zu vectors do not fit the IW9 entity items", asset->name,
					keys.size(), pool.size(), vectors.size());
			}

			if (dropped_keys)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u entity keys have no IW8 name", asset->name, dropped_keys);
			}

			table.itemCount = static_cast<unsigned int>(items.size());
			table.keyCount = static_cast<unsigned int>(keys.size());
			table.vectorCount = static_cast<unsigned int>(vectors.size());
			table.stringPoolSize = static_cast<unsigned int>(pool.size());
			table.items = allocator.allocate_array<unsigned int>(items.size());
			std::memcpy(table.items, items.data(), items.size() * sizeof(std::uint32_t));
			table.keys = allocator.allocate_array<std::uint64_t>(keys.size());
			std::memcpy(table.keys, keys.data(), keys.size() * sizeof(std::uint64_t));
			table.vectors = allocator.allocate_array<vec3_t>(vectors.size());
			std::memcpy(table.vectors, vectors.data(), vectors.size() * sizeof(vec3_t));
			table.stringPool = allocator.allocate_array<char>(pool.size());
			std::memcpy(table.stringPool, pool.data(), pool.size());
		}

		target::PhysicsAsset* physics_reference(const PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto converted = allocator.allocate<target::PhysicsAsset>();
			converted->name = target::xhash_named(asset->name);
			return converted;
		}

		int convert_trigger_contents(const int contents)
		{
			return contents ? 0x2C73B6C0 : 0; // stock IW9 trigger contents
		}

		void convert_triggers(const MapTriggers& source, target::MapEntsUnknown48& converted, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::MapEntsPhysicsRecord) == sizeof(TriggerModel));
			static_assert(sizeof(TriggerHull) == 0x20 && sizeof(TriggerSlab) == 0x14 && sizeof(TriggerWinding) == 0x14 && sizeof(TriggerWindingPoint) == 0xC);

			converted.unknown0 = source.count;
			converted.unknown8 = allocator.allocate_array<target::MapEntsPhysicsRecord>(source.count);
			for (auto i = 0u; i < source.count; i++)
			{
				auto model = source.models[i];
				model.contents = convert_trigger_contents(model.contents);
				std::memcpy(&converted.unknown8[i], &model, sizeof(TriggerModel));
				converted.unknown8[i].physicsAsset = physics_reference(source.models[i].physicsAsset, allocator);
			}

			const auto hulls = allocator.allocate_array<TriggerHull>(source.hullCount);
			for (auto i = 0u; i < source.hullCount; i++)
			{
				hulls[i] = source.hulls[i];
				hulls[i].contents = convert_trigger_contents(hulls[i].contents);
			}

			converted.unknown10 = source.hullCount;
			converted.unknown18 = reinterpret_cast<char*>(hulls);
			converted.unknown20 = source.slabCount;
			converted.unknown28 = reinterpret_cast<char*>(source.slabs);
			converted.unknown30 = source.windingCount;
			converted.unknown38 = reinterpret_cast<char*>(source.windings);
			converted.unknown40 = source.windingPointCount;
			converted.unknown48 = reinterpret_cast<char*>(source.windingPoints);
		}

		void convert_splines(const MapEnts* asset, target::MapEntsSplineList& converted, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::MapEntsSplinePoint) == sizeof(SplinePointEntityRecord));

			const auto& source = asset->splineList;
			converted.count = source.splineCount;
			converted.splines = allocator.allocate_array<target::MapEntsSpline>(source.splineCount);
			for (auto i = 0u; i < source.splineCount; i++)
			{
				converted.splines[i].pointCount = source.splines[i].splinePointCount;
				converted.splines[i].points = reinterpret_cast<target::MapEntsSplinePoint*>(source.splines[i].splinePoints);
			}

			if (source.splineCount)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u splines lose their spline length", asset->name, source.splineCount);
			}
		}

		void convert_cmodels(const MapEnts* asset, target::MapEnts& converted, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::cmodel_t) == sizeof(cmodel_t));

			converted.numSubModels = asset->numSubModels;
			converted.cmodels = allocator.allocate_array<target::cmodel_t>(asset->numSubModels);
			for (auto i = 0u; i < asset->numSubModels; i++)
			{
				std::memcpy(&converted.cmodels[i], &asset->cmodels[i], sizeof(cmodel_t));
				converted.cmodels[i].physicsAsset = physics_reference(asset->cmodels[i].physicsAsset, allocator);
			}
		}

		void convert_edge_lists(const MapEnts* asset, target::MapEnts& converted, utils::memory::allocator& allocator)
		{
			const auto slot_count = 1024u;
			if (asset->numEdgeLists > slot_count)
			{
				ZONETOOL_FATAL("mapents \"%s\": %u edge lists do not fit the %u IW9 slots", asset->name, asset->numEdgeLists, slot_count);
			}

			std::memcpy(converted.unknown110, &asset->edgeListUsedQueryTypes, sizeof(converted.unknown110));
			converted.numEdgeLists = slot_count;
			converted.edgeLists = allocator.allocate_array<target::MapEdgeList*>(slot_count);
			for (auto i = 0u; i < asset->numEdgeLists; i++)
			{
				if (asset->edgeLists[i])
				{
					converted.edgeLists[i] = allocator.allocate<target::MapEdgeList>();
					converted.edgeLists[i]->name = target::xhash_named(asset->edgeLists[i]->name);
				}
			}

			if (!asset->edgeListSpatialTree)
			{
				return;
			}

			converted.edgeListSpatialTree = allocator.allocate<target::SpatialPartition_Tree>();
			converted.edgeListSpatialTree->alwaysListLength = asset->numEdgeLists;
			converted.edgeListSpatialTree->alwaysList = allocator.allocate_array<unsigned int>(asset->numEdgeLists);
			for (auto i = 0u; i < asset->numEdgeLists; i++)
			{
				converted.edgeListSpatialTree->alwaysList[i] = i;
			}

			if (asset->edgeListSpatialTree->treeSize)
			{
				ZONETOOL_WARNING("mapents \"%s\": the edge list spatial tree nodes are replaced by an always list of all %u edge lists", asset->name,
					asset->numEdgeLists);
			}
		}

		target::MapEntsUnknown18* convert_spatial_tree(const SpatialPartition_Population_Tree* source_tree, utils::memory::allocator& allocator)
		{
			const auto tree = allocator.allocate<target::MapEntsUnknown18>();
			const auto count = source_tree && source_tree->partitionCount ? source_tree->partitionCount : 1u;

			tree->unknown10 = count;
			tree->unknown0 = allocator.allocate_array<char>(8 * count);
			tree->unknown8 = allocator.allocate_array<char>(0x18 * count);
			if (source_tree && source_tree->partitionCount)
			{
				if (source_tree->partitions)
				{
					std::memcpy(tree->unknown0, source_tree->partitions, 8 * count);
				}

				if (source_tree->extents)
				{
					std::memcpy(tree->unknown8, source_tree->extents, 0x18 * count);
				}
			}

			return tree;
		}

		void convert_dynent_spatial(const MapEnts* asset, target::MapEnts& converted, utils::memory::allocator& allocator)
		{
			for (std::size_t i = 0; i < std::size(converted.unknown368); i++)
			{
				const auto population = allocator.allocate<target::MapEntsUnknown38>();
				const auto source = asset->dynEntSpatialPopulation[i];
				const auto tree = convert_spatial_tree(source ? source->tree : nullptr, allocator);

				population->unknown0 = tree;
				population->unknown28 = tree->unknown10;
				population->unknown8 = allocator.allocate_array<unsigned int>(tree->unknown10);
				std::fill_n(population->unknown8, tree->unknown10, 0xFFFFFFFFu);
				converted.unknown368[i] = population;
			}

			converted.unknown3C0.unknown100 = convert_spatial_tree(asset->scriptableMapEnts.spatialPopulationTree, allocator); // 0x34485d6
		}

		void convert_havok_shapes(const MapEnts* asset, target::MapEnts& converted, utils::memory::allocator& allocator)
		{
			auto data = asset->havokEntsShapeData && asset->havokEntsShapeDataSize
				? havok::convert_tagfile(std::string_view(asset->havokEntsShapeData, asset->havokEntsShapeDataSize), asset->name, havok::type_storage::inline_types)
				: std::nullopt;
			if (!data)
			{
				ZONETOOL_WARNING("mapents \"%s\": the Havok entity shapes are written as an empty shape list", asset->name);
				data = havok::empty_shape_list(asset->name, havok::type_storage::inline_types);
			}

			if (!data)
			{
				return;
			}

			converted.havokEntsShapeDataSize = static_cast<unsigned int>(data->size());
			converted.havokEntsShapeData = allocator.allocate_array<char>(data->size());
			std::memcpy(converted.havokEntsShapeData, data->data(), data->size());
		}

		target::ParticleSystemDef* vfx_reference(const FxCombinedDef& effect, utils::memory::allocator& allocator)
		{
			if (!effect.particleSystemDef)
			{
				return nullptr;
			}

			const auto reference = allocator.allocate<target::ParticleSystemDef>();
			reference->name = target::xhash_named(effect.particleSystemDef->name);
			return reference;
		}

		void convert_oneshot_effects(const MapEnts* asset, target::MapEntsEffects& effects, utils::memory::allocator& allocator)
		{
			const auto& source = asset->clientSideEffects;
			if (!source.oneshotEffectCount || !source.oneshotEffects)
			{
				return;
			}

			auto dropped_sounds = 0u;
			effects.oneshotEffectCount = source.oneshotEffectCount;
			effects.oneshotEffects = allocator.allocate_array<target::MapEntsEffectRecord40>(source.oneshotEffectCount);
			for (auto i = 0u; i < source.oneshotEffectCount; i++)
			{
				const auto& oneshot = source.oneshotEffects[i];
				auto& record = effects.oneshotEffects[i];
				std::memcpy(record.origin, oneshot.origin, sizeof(vec3_t));
				std::memcpy(record.angles, oneshot.angles, sizeof(vec3_t));
				record.radius = oneshot.radius;
				record.delayMsec = oneshot.delayMsec;
				record.vfx = vfx_reference(oneshot.effect, allocator);
				record.unknown38 = 0xFF0000; // stock 592 of 601
				dropped_sounds += oneshot.aliasList ? 1 : 0;
			}

			effects.oneshotEffectsTree = allocator.allocate<target::SpatialPartition_Tree>();
			effects.oneshotEffectsTree->alwaysListLength = source.oneshotEffectCount;
			effects.oneshotEffectsTree->alwaysList = allocator.allocate_array<unsigned int>(source.oneshotEffectCount);
			for (auto i = 0u; i < source.oneshotEffectCount; i++)
			{
				effects.oneshotEffectsTree->alwaysList[i] = i;
			}

			if (dropped_sounds)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u oneshot effects lose their sound", asset->name, dropped_sounds);
			}
		}

		void convert_reserved_dynents(const ScriptableReservedDynents& reserved, target::MapEntsByteList& converted, utils::memory::allocator& allocator)
		{
			converted.unknown0 = static_cast<unsigned short>(reserved.freeHead);
			converted.unknown4 = reserved.numReservedDynents ? reserved.numReservedDynents : 64; // stock 2 of 2
			converted.unknown8 = allocator.allocate_array<char>(sizeof(ScriptableReservedDynent) * converted.unknown4);
			if (reserved.reservedDynents && reserved.numReservedDynents)
			{
				std::memcpy(converted.unknown8, reserved.reservedDynents, sizeof(ScriptableReservedDynent) * reserved.numReservedDynents);
			}
		}

		bool has_loaded_def(const ScriptableInstance& instance)
		{
			const auto* def = instance.initialDef;
			return def && def->name && def->parts;
		}

		void convert_scriptables(const MapEnts* asset, target::MapEntsUnknown3C0& converted, utils::memory::allocator& allocator)
		{
			const auto& source = asset->scriptableMapEnts;
			static_assert(sizeof(converted.physicsLimits) == sizeof(ScriptablePhysicsLimits));
			std::memcpy(converted.physicsLimits, &source.physicsLimits, sizeof(converted.physicsLimits));
			convert_reserved_dynents(source.reservedDynents[0], converted.unknownE0, allocator);
			convert_reserved_dynents(source.reservedDynents[1], converted.unknownF0, allocator);

			if (!source.mapInstances || !source.mapInstanceCount)
			{
				return;
			}

			converted.instances = allocator.allocate_array<target::MapEntsScriptableInstance>(source.mapInstanceCount);
			auto dropped = 0u;
			for (auto i = 0u; i < source.mapInstanceCount; i++)
			{
				const auto& instance = source.mapInstances[i];
				const auto* def = instance.initialDef;
				if (!has_loaded_def(instance))
				{
					dropped++;
					continue;
				}

				if (!has_csv_row("scriptable", def->name))
				{
					scriptable::dump(def);
				}

				auto& result = converted.instances[converted.instanceCount++];
				result.def = allocator.allocate<target::ScriptableDef>();
				result.def->name = target::xhash_named(def->name);
				std::memcpy(result.initialOrigin, instance.initialOrigin, sizeof(vec3_t));
				std::memcpy(result.initialAngles, instance.initialAngles, sizeof(vec3_t));
				result.classname = instance.classname;
				result.target = instance.target;
				result.targetname = instance.targetname;
				result.script_linkname = instance.script_linkname;
				result.script_linkto = instance.script_linkto;
				result.script_noteworthy = instance.script_noteworthy;
				result.unknown40 = 0xFFFFFFFF; // TODO: re-verify, stock tail
				result.unknown44 = 0xFF0000;

				if (def->serverInstancedPartCount)
				{
					converted.serverInstanceCount++;
					converted.serverFixedPartCount += def->serverInstancedPartCount;
				}
				converted.serverUsablePartCount += def->usablePartCount; // TODO: re-verify
			}

			converted.unknown20 = converted.serverFixedPartCount;
			if (dropped)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u scriptable instances have no loaded def and are dropped", asset->name, dropped);
			}
		}

		std::vector<unsigned int> converted_instance_indices(const MapEnts* asset)
		{
			const auto& source = asset->scriptableMapEnts;
			std::vector<unsigned int> indices(source.mapInstances ? source.mapInstanceCount : 0, 0xFFFFFFFF);
			auto next = 0u;
			for (auto i = 0u; i < indices.size(); i++)
			{
				if (has_loaded_def(source.mapInstances[i]))
				{
					indices[i] = next++;
				}
			}

			return indices;
		}

		unsigned short dyn_entity_list_id(const DynEntityList* list) // 0x2D27510
		{
			return static_cast<unsigned short>(list->index[0] | list->index[1] << 8);
		}

		std::vector<const DynEntityList*> find_dyn_entity_lists(const MapEnts* asset)
		{
			std::vector<const DynEntityList*> lists;
			for (auto i = 0u; asset->dynEntListIds && i < asset->dynEntityListsCount; i++)
			{
				const DynEntityList* found = nullptr;
				db_enum_assets(ASSET_TYPE_DYN_ENTITY_LIST, [&](void* header)
				{
					const auto list = static_cast<const DynEntityList*>(header);
					if (!found && dyn_entity_list_id(list) == asset->dynEntListIds[i])
					{
						found = list;
					}
				});

				if (!found)
				{
					ZONETOOL_WARNING("mapents \"%s\": dynent list %u is not loaded", asset->name, asset->dynEntListIds[i]);
					continue;
				}

				lists.emplace_back(found);
			}

			return lists;
		}

		void convert_dyn_entity_header(const MapEnts* asset, target::MapEnts& converted, utils::memory::allocator& allocator)
		{
			std::memcpy(converted.dynEntCount, asset->dynEntCount, sizeof(converted.dynEntCount));
			converted.dynEntCountTotal = asset->dynEntCountTotal;
			std::memcpy(converted.dynEntPhysicsSetupHead, asset->dynEntPhysicsSetupHead, sizeof(converted.dynEntPhysicsSetupHead));
			std::memcpy(converted.dynEntPhysicsSetupTail, asset->dynEntPhysicsSetupTail, sizeof(converted.dynEntPhysicsSetupTail));
			std::memcpy(converted.dynEntNoSpatialCount, asset->dynEntNoSpatialCount, sizeof(converted.dynEntNoSpatialCount));
			converted.dynEntMaxClientHistoryCount = asset->dynEntMaxClientHistoryCount;

			if (asset->dynEntListIds && asset->dynEntityListsCount)
			{
				converted.dynEntityListsCount = asset->dynEntityListsCount;
				converted.dynEntListIds = allocator.allocate_array<target::DynEntityListId>(asset->dynEntityListsCount);
				for (auto i = 0u; i < asset->dynEntityListsCount; i++)
				{
					converted.dynEntListIds[i] = static_cast<target::DynEntityListId>(asset->dynEntListIds[i]);
				}
			}

			for (const auto* list : find_dyn_entity_lists(asset))
			{
				for (auto basis = 0u; basis < std::size(list->dynEntDefList); basis++)
				{
					for (auto i = 0u; list->dynEntDefList[basis] && i < list->dynEntCount[basis]; i++)
					{
						const auto parts = static_cast<unsigned char>(list->dynEntDefList[basis][i].scriptableMaxPartCount);
						if (parts)
						{
							converted.dynEntPosePartCounts[parts - 1]++; // stock 539 of 539
						}
					}
				}
			}
		}

		std::optional<target::DynEntityType> convert_dyn_entity_type(const DynEntityType type)
		{
			switch (type)
			{
			case DYNENT_TYPE_CLUTTER:
				return target::DYNENT_TYPE_CLUTTER;
			case DYNENT_TYPE_SCRIPTABLEINST:
				return target::DYNENT_TYPE_SCRIPTABLEINST;
			case DYNENT_TYPE_SCRIPTABLEPHYSICS:
				return target::DYNENT_TYPE_SCRIPTABLEPHYSICS; // 0x4A4800F
			default:
				return {};
			}
		}

		std::optional<unsigned char> convert_dyn_entity_priority(const unsigned char priority)
		{
			switch (priority)
			{
			case 0:
			case 0xFF:
				return priority;
			case 3:
				return 4; // TODO: re-verify, stock 181 of 181
			case 4:
				return 5; // 0x4A33C08
			default:
				return {};
			}
		}

		template <typename T, typename S>
		T* copy_array(const S* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(T) == sizeof(S));
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return result;
		}

		target::SpatialPartition_TransientPopulation* convert_transient_population(const SpatialPartition_TransientPopulation* source,
			utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::SpatialPartition_TransientPopulation>();
			result->partitionCount = source->partitionCount;
			result->currentPopulation = source->currentPopulation;
			result->buckets = copy_array<target::SpatialPartition_Population_Node>(source->buckets, source->partitionCount, allocator);
			result->bucketTails = copy_array<target::SpatialPartition_Population_Node>(source->bucketTails, source->partitionCount, allocator);
			result->partitionIds = copy_array<unsigned int>(source->partitionIds, source->partitionCount, allocator);
			return result;
		}

		bool convert_dyn_entity_def(const DynEntityDef& source, target::DynEntityDef& result, const std::vector<unsigned int>& instance_indices,
			utils::memory::allocator& allocator)
		{
			static_assert(sizeof(result.initialPose) == sizeof(source.initialPose));

			result.baseModel = xmodel::reference(source.baseModel, allocator);
			if (source.linkTo)
			{
				result.linkTo = allocator.allocate<target::ClientEntityLinkToDef>();
				result.linkTo->anchorIndex = source.linkTo->anchorIndex;
				std::memcpy(result.linkTo->originOffset, source.linkTo->originOffset, sizeof(vec3_t));
				std::memcpy(result.linkTo->angleOffset, source.linkTo->angleOffset, sizeof(vec3_t));
			}

			std::memcpy(&result.initialPose, &source.initialPose, sizeof(result.initialPose));
			result.spatialNode.spatialNodeNext = source.spatialNode.spatialNodeNext;
			result.clientActiveMask = source.clientActiveMask;
			result.basis = source.basis;

			const auto type = convert_dyn_entity_type(source.type);
			const auto priority = convert_dyn_entity_priority(source.priority);
			result.type = type.value_or(target::DYNENT_TYPE_INVALID);
			result.priority = priority.value_or(0);

			result.spatialPartitionIndex = source.spatialPartitionIndex;
			std::memcpy(result.clientId, source.clientId, sizeof(result.clientId));
			result.scriptableMapIndex = source.scriptableMapIndex;
			auto instance_found = true;
			const auto scriptable = source.type == DYNENT_TYPE_SCRIPTABLEINST || source.type == DYNENT_TYPE_SCRIPTABLEPHYSICS;
			if (scriptable && source.scriptableMapIndex < instance_indices.size())
			{
				const auto index = instance_indices[source.scriptableMapIndex];
				instance_found = index != 0xFFFFFFFF;
				result.scriptableMapIndex = instance_found ? index : source.scriptableMapIndex;
			}

			std::memcpy(result.dynEntityListId, source.dynEntityListId, sizeof(result.dynEntityListId));
			result.brushModel = source.brushModel;
			result.scriptableSubIndex = source.scriptableSubIndex;
			result.transientIndexStored = source.transientIndexStored;
			result.scriptableMaxPartCount = source.scriptableMaxPartCount;
			result.spawnActive = source.spawnActive;
			result.noPhysics = source.noPhysics;
			result.distantShadows = source.distantShadows;
			result.noSpotShadows = source.noSpotShadows;
			result.collisionFlags = source.collisionFlags;
			result.isTransient = source.isTransient;
			result.transientZoneLoaded = source.transientZoneLoaded;
			return type && priority && instance_found;
		}

		target::DynEntityList* convert_dyn_entity_list(const DynEntityList* list, const std::vector<unsigned int>& instance_indices,
			utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::DynEntityList>();
			result->name = target::xhash_named(list->name);
			std::memcpy(result->index, list->index, sizeof(result->index));
			result->dynEntCountTotal = list->dynEntCountTotal;
			result->dynEntNoSpatialList.spatialNodeNext = list->dynEntNoSpatialList.spatialNodeNext;
			result->dynEntNoSpatialListTail.spatialNodeNext = list->dynEntNoSpatialListTail.spatialNodeNext;

			auto lossy = 0u;
			for (auto basis = 0u; basis < std::size(list->dynEntDefList); basis++)
			{
				result->dynEntSpatialPopulation[basis] = convert_transient_population(list->dynEntSpatialPopulation[basis], allocator);
				if (!list->dynEntDefList[basis] || !list->dynEntCount[basis])
				{
					continue;
				}

				result->dynEntCount[basis] = list->dynEntCount[basis];
				result->dynEntDefList[basis] = allocator.allocate_array<target::DynEntityDef>(list->dynEntCount[basis]);
				for (auto i = 0u; i < list->dynEntCount[basis]; i++)
				{
					lossy += convert_dyn_entity_def(list->dynEntDefList[basis][i], result->dynEntDefList[basis][i], instance_indices, allocator) ? 0 : 1;
				}
			}

			if (lossy)
			{
				ZONETOOL_WARNING("dynentitylist \"%s\": %u dynents have an unknown type, an unknown priority or a dropped scriptable instance", list->name, lossy);
			}

			return result;
		}

		void dump_dyn_entity_lists(const MapEnts* asset)
		{
			utils::memory::allocator allocator;
			const auto instance_indices = converted_instance_indices(asset);
			for (const auto* list : find_dyn_entity_lists(asset))
			{
				zonetool::iw9::dyn_entity_list::dump(convert_dyn_entity_list(list, instance_indices, allocator));
				add_csv_row("dynentitylist", list->name);
			}
		}

		void collect_map_sounds(const MapEnts* asset)
		{
			const auto& effects = asset->clientSideEffects;
			for (auto i = 0u; effects.loopSounds && i < effects.loopSoundCount; i++)
			{
				const auto& entry = effects.loopSounds[i];
				if (entry.effectSound.name && *entry.effectSound.name)
				{
					sound::require_alias(entry.effectSound.name);
					scriptfile::add_loop_sound(entry.origin, entry.effectSound.name);
				}
			}

			for (auto i = 0u; effects.intervalSounds && i < effects.intervalSoundCount; i++)
			{
				const auto& entry = effects.intervalSounds[i];
				if (entry.effectSound.name && *entry.effectSound.name)
				{
					sound::require_alias(entry.effectSound.name);
					scriptfile::add_interval_sound(entry.origin, entry.effectSound.name, entry.delayMinMsec, entry.delayMaxMsec);
				}
			}
		}

		template <typename T>
		T* copied_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return result;
		}

		template <typename T>
		void move_water_heights(char* records, const unsigned int count, const float offset)
		{
			auto* typed = reinterpret_cast<T*>(records);
			for (auto i = 0u; i < count; i++)
			{
				typed[i].height += offset;
			}
		}

		void copy_stock_water(const target::MapEnts& stock, const float offset, target::MapEnts& result, utils::memory::allocator& allocator)
		{
			const auto bodies = stock.unknown898;
			result.unknown898 = bodies;
			result.unknown8A8 = allocator.allocate_array<unsigned int>(bodies);
			std::memset(result.unknown8A8, 0xFF, sizeof(unsigned int) * bodies); // no water vis (0x2E4ACBB)
			result.waterDynamics = copied_array(stock.waterDynamics, bodies, allocator);
			result.unknown8E8 = copied_array(stock.unknown8E8, 8 * bodies, allocator);
			result.unknownB40 = copied_array(stock.unknownB40, 0x1C * bodies, allocator);

			result.unknown8BC = stock.unknown8BC;
			result.unknown8F0 = copied_array(stock.unknown8F0, 0x24 * stock.unknown8BC, allocator);
			result.unknown8F8 = copied_array(stock.unknown8F8, 0x10 * stock.unknown8BC, allocator);

			result.unknown8C0 = stock.unknown8C0;
			result.unknown8C4 = stock.unknown8C4;
			result.unknown8C8 = stock.unknown8C8;
			result.unknown900 = copied_array(stock.unknown900, stock.unknown8C0 + stock.unknown8C4, allocator);
			result.unknown908 = copied_array(stock.unknown908, stock.unknown8C8, allocator);

			result.unknown8B0 = stock.unknown8B0;
			result.unknown910 = copied_array(stock.unknown910, 0x18 * stock.unknown8B0, allocator);

			result.unknown8D0 = stock.unknown8D0;
			result.unknown8D4 = stock.unknown8D4;
			result.unknown8D8 = stock.unknown8D8;
			result.unknownB38 = copied_array(stock.unknownB38, 0x24 * stock.unknown8D0, allocator);
			result.unknownB48 = copied_array(stock.unknownB48, 0x10 * stock.unknown8D4, allocator);
			result.unknownB50 = copied_array(stock.unknownB50, stock.unknown8D8, allocator);

			move_water_heights<target::MapEntsWaterBody>(result.unknownB40, bodies, offset);
			move_water_heights<target::MapEntsWaterRegion>(result.unknownB38, result.unknown8D0, offset);
			move_water_heights<target::MapEntsWaterPoint>(result.unknownB48, result.unknown8D4, offset);
		}

		void convert_water(const MapEnts* asset, target::MapEnts& result, utils::memory::allocator& allocator)
		{
			const auto* world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFXWORLD, asset->name));
			const auto sea_level = world ? gfxworld::find_sea_level(world) : std::nullopt;
			if (!sea_level)
			{
				return;
			}

			with_stock_ocean([&](const target::loaded_zone& zone)
			{
				const auto* stock = static_cast<const target::MapEnts*>(find_zone_asset(zone, target::ASSET_TYPE_MAP_ENTS));
				const auto* stock_world = static_cast<const target::GfxWorld*>(find_zone_asset(zone, target::ASSET_TYPE_GFXWORLD));
				const auto* water = stock_world ? stock_world->unknown24C8.unknown18 : nullptr;
				if (!stock || !water)
				{
					ZONETOOL_WARNING("mapents \"%s\": the donor zone has no water data", asset->name);
					return;
				}

				copy_stock_water(*stock, *sea_level - water->world.mins[2], result, allocator);
				ZONETOOL_INFO("mapents \"%s\": stock water data, %u bodies, %u cells", asset->name, result.unknown898, result.unknown8BC);
			});
		}

		void warn_dropped(const MapEnts* asset)
		{
			const auto& effects = asset->clientSideEffects;
			if (effects.exploderCount || effects.reactiveEntCount)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u exploders and %u reactive ents are dropped", asset->name,
					effects.exploderCount, effects.reactiveEntCount);
			}

			if (asset->clientTrigger.trigger.count)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u client triggers are dropped", asset->name, asset->clientTrigger.trigger.count);
			}

			if (asset->numClientModels)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u client models are dropped", asset->name, asset->numClientModels);
			}
		}
	}

	zonetool::iw9::MapEnts* convert(MapEnts* asset, utils::memory::allocator& allocator)
	{
		static_assert(sizeof(target::MapEntsSpawnRecord) == sizeof(SpawnPointEntityRecord));

		const auto converted = allocator.allocate<target::MapEnts>();
		converted->name = target::xhash_named(map_name(asset->name));
		convert_entity_table(asset, converted->entityTable, allocator);
		convert_triggers(asset->trigger, converted->unknown48, allocator);
		converted->spawnList.count = asset->spawnList.spawnsCount;
		converted->spawnList.records = reinterpret_cast<target::MapEntsSpawnRecord*>(asset->spawnList.spawns);
		convert_splines(asset, converted->splineList, allocator);
		convert_cmodels(asset, *converted, allocator);
		convert_edge_lists(asset, *converted, allocator);
		convert_dynent_spatial(asset, *converted, allocator);
		convert_dyn_entity_header(asset, *converted, allocator);
		convert_havok_shapes(asset, *converted, allocator);
		convert_oneshot_effects(asset, converted->effects, allocator);
		convert_scriptables(asset, converted->unknown3C0, allocator);
		converted->effectCount = converted->effects.oneshotEffectCount; // client effects gate (0x298ec82)
		std::memset(converted->unknown388, 0xFF, 4);
		convert_water(asset, *converted, allocator);
		collect_map_sounds(asset);
		warn_dropped(asset);
		return converted;
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::map_ents::dump(converted);
		add_csv_row("map_ents", map_name(asset->name));
		dump_dyn_entity_lists(asset);
	}
}
