#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "havok.hpp"
#include "material.hpp"
#include "rawfile.hpp"
#include "sound.hpp"

#include <iw7/assets/mapents.hpp>
#include <iw7/assets/physics_asset.hpp>
#include <iw7/assets/scriptfile.hpp>
#include <iw7/common/map_ents_builder.hpp>

#include <utils/compression.hpp>

#include <xsk/gsc/engine/iw7.hpp>
#include <xsk/gsc/engine/iw8.hpp>

namespace zonetool::iw8::converter::iw7::mapents
{
	namespace
	{
		namespace target = zonetool::iw7;

		const xsk::gsc::iw8::context& source_tokens()
		{
			static const xsk::gsc::iw8::context context{xsk::gsc::instance::server};
			return context;
		}

		xsk::gsc::iw7::context& target_context()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::iw7::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		std::string make_map_script(const std::string& map, const MapEnts* asset)
		{
			std::vector<std::pair<std::string, std::array<float, 3>>> loop_sounds;
			std::vector<std::tuple<std::string, std::array<float, 3>, float, float>> interval_sounds;
			std::set<std::string> precache_aliases;

			const auto& cse = asset->clientSideEffects;
			for (auto i = 0u; i < cse.loopSoundCount && cse.loopSounds; i++)
			{
				const auto& s = cse.loopSounds[i];
				if (const auto* alias = get_alias_name(s.effectSound, s.aliasList); alias && sound::is_alias_dumped(alias))
				{
					loop_sounds.push_back({alias, {s.origin[0], s.origin[1], s.origin[2]}});
					precache_aliases.emplace(alias);
				}
			}

			for (auto i = 0u; i < cse.intervalSoundCount && cse.intervalSounds; i++)
			{
				const auto& s = cse.intervalSounds[i];
				if (const auto* alias = get_alias_name(s.effectSound, s.aliasList); alias && sound::is_alias_dumped(alias))
				{
					precache_aliases.emplace(alias);
					if (sound::is_alias_looping(alias))
					{
						loop_sounds.push_back({alias, {s.origin[0], s.origin[1], s.origin[2]}}); // rejected by playsoundatpos (0x140B55F7A)
						continue;
					}

					const auto dmin = std::max(0.05f, static_cast<float>(s.delayMinMsec) / 1000.0f);
					const auto dmax = std::max(dmin, static_cast<float>(s.delayMaxMsec) / 1000.0f);
					interval_sounds.push_back({alias, {s.origin[0], s.origin[1], s.origin[2]}, dmin, dmax});
				}
			}

			std::string precache;
			for (const auto& alias : precache_aliases)
			{
				precache += std::format("\n    precachesound( \"{}\" );", alias);
			}

			std::string sound_body;
			for (const auto& [alias, origin] : loop_sounds)
			{
				sound_body += std::format("\n    e = spawn( \"script_origin\", ({}, {}, {}) );\n    e playloopsound( \"{}\" );",
					origin[0], origin[1], origin[2], alias);
			}
			for (const auto& [alias, origin, dmin, dmax] : interval_sounds)
			{
				sound_body += std::format("\n    level thread zt_interval_sound( ({}, {}, {}), \"{}\", {}, {} );",
					origin[0], origin[1], origin[2], alias, dmin, dmax);
			}

			std::string sound_func;
			if (!sound_body.empty())
			{
				sound_func = std::format("\nzt_play_map_sounds()\n{{{}\n}}\n", sound_body);
				if (!interval_sounds.empty())
				{
					sound_func += R"(
zt_interval_sound( origin, alias, min_delay, max_delay )
{
    for ( ;; )
    {
        wait( randomfloatrange( min_delay, max_delay ) );
        playsoundatpos( origin, alias );
    }
}
)";
				}
			}

			ZONETOOL_INFO("mapents \"%s\": wired %zu loopSounds and %zu intervalSounds into map GSC",
				asset->name, loop_sounds.size(), interval_sounds.size());

			const auto sound_call = sound_func.empty() ? std::string{} : "\n    level thread zt_play_map_sounds();";
			std::string shadow_call;
			std::string shadow_func;
			if (rawfile::find_spawn_vision(map))
			{
				shadow_call = "\n    level thread zt_refresh_sunshadow();"; // shadow tiles of frame 1 (sub_140E48FA0)
				shadow_func = std::format(R"(
zt_refresh_sunshadow()
{{
    for ( ;; )
    {{
        level waittill( "connected", player );
        player thread zt_refresh_player_sunshadow();
    }}
}}

zt_refresh_player_sunshadow()
{{
    self endon( "disconnect" );
    self waittill( "spawned_player" );
    wait( 0.5 );
    self visionsetnakedforplayer( "{}_zt", 0 );
    wait( 0.5 );
    self visionsetnakedforplayer( "", 0 );
}}
)", map);
			}

			return std::format(R"(main()
{{{}
    scripts\mp\load::main();{}{}
    scripts\mp\compass::setupminimap( "compass_map_{}" );
    game["attackers"] = "allies";
    game["defenders"] = "axis";
    game["allies_outfit"] = "urban";
    game["axis_outfit"] = "woodland";
}}
{}{})", precache, sound_call, shadow_call, map, sound_func, shadow_func);
		}

		void dump_map_script(const std::string& map, const MapEnts* asset)
		{
			const auto name = std::format("scripts/mp/maps/{}/{}", map, map);
			const auto source = make_map_script(map, asset);
			std::vector<std::uint8_t> data(source.begin(), source.end());

			auto& context = target_context();
			const auto assembly = context.compiler().compile(name + ".gsc", data);
			const auto [bytecode, stack, devmap] = context.assembler().assemble(*assembly);
			const auto buffer = utils::compression::zlib::compress(std::string(reinterpret_cast<const char*>(stack.data), stack.size));

			target::ScriptFile script{};
			script.name = name.data();
			script.compressedLen = static_cast<int>(buffer.size());
			script.len = static_cast<int>(stack.size);
			script.bytecodeLen = static_cast<int>(bytecode.size);
			script.buffer = buffer.data();
			script.bytecode = reinterpret_cast<char*>(const_cast<std::uint8_t*>(bytecode.data));
			target::scriptfile::dump(&script);
			add_csv_row("scriptfile", name);

			for (const auto& compass_name : {std::format("compass_map_{}", map), std::format("codcaster_compass_map_{}", map)})
			{
				if (auto* mat = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, compass_name)))
				{
					material::dump(mat);
				}
			}
		}

		std::string convert_key(const std::string_view key)
		{
			std::uint32_t id{};
			if (std::from_chars(key.data(), key.data() + key.size(), id).ptr != key.data() + key.size())
			{
				return std::string(key);
			}

			const auto name = source_tokens().token_name(id);
			if (const auto target_id = target_context().token_id(name); target_id && !name.starts_with("_id_"))
			{
				return std::to_string(target_id);
			}

			return std::format("\"{}\"", name);
		}

		std::string convert_entity_string(const MapEnts* asset)
		{
			std::string converted;
			converted.reserve(asset->numEntityChars);

			for (const auto& line : utils::string::split(asset->entityString, '\n'))
			{
				const auto separator = line.find(' ');
				if (separator == std::string::npos)
				{
					converted.append(line);
				}
				else
				{
					converted.append(convert_key(std::string_view(line).substr(0, separator)));
					converted.append(line, separator);
				}

				converted.push_back('\n');
			}

			return converted;
		}

		template <typename T, typename S>
		T* convert_array(const S* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			auto* converted = allocator.allocate_array<T>(count);
			for (auto i = 0u; i < count; i++)
			{
				converted[i] = std::bit_cast<T>(source[i]);
			}

			return converted;
		}

		void convert_client_triggers(const MapEnts* asset, target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			const auto& src = asset->clientTrigger;
			auto& dst = converted->clientTrigger;
			const auto count = src.trigger.count;
			dst.trigger.count = count;
			if (!count)
			{
				return;
			}

			const auto contents = target::PHYSICS_CONTENTS_SOLID | target::PHYSICS_CONTENTS_DETAIL | target::PHYSICS_CONTENTS_TRANSLUCENT;
			std::vector<target::TriggerHull> hulls;
			dst.trigger.models = allocator.allocate_array<target::TriggerModel>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& source_model = src.trigger.models[i];
				auto& model = dst.trigger.models[i];
				model.contents = contents;
				model.hullCount = source_model.hullCount;
				model.firstHull = static_cast<unsigned short>(hulls.size());
				model.flags = source_model.flags;

				for (auto j = 0u; j < source_model.hullCount; j++)
				{
					const auto& source_hull = src.trigger.hulls[source_model.firstHull + j];
					auto& hull = hulls.emplace_back();
					hull.bounds = std::bit_cast<target::Bounds>(source_hull.triggerSpaceBounds);
					hull.contents = contents;
					hull.slabCount = source_hull.slabCount;
					hull.firstSlab = static_cast<unsigned short>(source_hull.firstSlab);
					for (auto axis = 0; axis < 3; axis++)
					{
						hull.bounds.midPoint[axis] += src.origins[i][axis]; // world space (0x140877A80)
					}
				}
			}

			dst.trigger.hullCount = static_cast<unsigned int>(hulls.size());
			dst.trigger.hulls = allocator.allocate_array<target::TriggerHull>(hulls.size());
			std::ranges::copy(hulls, dst.trigger.hulls);

			dst.trigger.slabCount = src.trigger.slabCount;
			dst.trigger.slabs = convert_array<target::TriggerSlab>(src.trigger.slabs, src.trigger.slabCount, allocator);

			dst.triggerStringLength = src.triggerStringLength;
			dst.triggerString = convert_array<char>(src.triggerString, src.triggerStringLength, allocator);
			dst.visionSetTriggers = convert_array<short>(src.visionSetTriggers, count, allocator);
			dst.triggerType = allocator.allocate_array<unsigned char>(count);
			for (auto i = 0u; i < count && src.triggerType; i++)
			{
				dst.triggerType[i] = static_cast<unsigned char>(src.triggerType[i] & 0x7Fu);
			}
			dst.origins = allocator.allocate_array<vec3_t>(count);
			if (src.origins)
			{
				std::memcpy(dst.origins, src.origins, count * sizeof(vec3_t));
			}
			dst.scriptDelay = convert_array<float>(src.scriptDelay, count, allocator);
			dst.audioTriggers = convert_array<short>(src.audioTriggers, count, allocator);
			dst.blendLookup = convert_array<short>(src.blendLookup, count, allocator);
			dst.npcTriggers = convert_array<short>(src.npcTriggers, count, allocator);
			dst.audioStateIds = convert_array<short>(src.audioStateIds, count, allocator);
			dst.audioRvbPanInfo = convert_array<target::CTAudRvbPanInfo>(src.audioRvbPanInfo, count, allocator);
			dst.transientIndex = allocator.allocate_array<short>(count);
			if (src.linkTo)
			{
				dst.linkTo = allocator.allocate_array<target::ClientEntityLinkToDef*>(count);
				for (auto i = 0u; i < count; i++)
				{
					if (src.linkTo[i])
					{
						dst.linkTo[i] = allocator.allocate<target::ClientEntityLinkToDef>();
						*dst.linkTo[i] = std::bit_cast<target::ClientEntityLinkToDef>(*src.linkTo[i]);
					}
				}
			}

			converted->clientTriggerBlend.numClientTriggerBlendNodes = asset->clientTriggerBlend.numClientTriggerBlendNodes;
			converted->clientTriggerBlend.blendNodes = convert_array<target::ClientTriggerBlendNode>(
				asset->clientTriggerBlend.blendNodes, asset->clientTriggerBlend.numClientTriggerBlendNodes, allocator);

			ZONETOOL_INFO("mapents \"%s\": converted %u clientTriggers and %u blend nodes",
				asset->name, count, converted->clientTriggerBlend.numClientTriggerBlendNodes);
		}

		void dump_dummy_physics(const PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			std::string body_name(asset->name);
			body_name.resize(body_name.find("dummy") + 5);
			const auto is_static = body_name.contains("static");
			if (is_static)
			{
				body_name.erase(body_name.find("static"), 6);
			}

			target::physics_asset::dump(target::map_ents_builder::generate_physics_asset(asset->name, body_name.data(), allocator,
				is_static ? 0xD0452309 : 0x7923E35C)); // PBQ_Static, PBQ_Dynamic
			add_csv_row("physicsasset", asset->name);
		}

		target::PhysicsAsset* convert_dummy_physics(const PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			if (!std::string_view(asset->name).contains("dummy"))
			{
				ZONETOOL_WARNING("Physics asset \"%s\" is not a dummy, it is not converted", asset->name);
				return nullptr;
			}

			if (mark_dumped(ASSET_TYPE_PHYSICSASSET, asset->name))
			{
				dump_dummy_physics(asset, allocator);
			}

			const auto reference = allocator.allocate<target::PhysicsAsset>();
			reference->name = asset->name;
			return reference;
		}

		void convert_submodels(const MapEnts* asset, target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			converted->numSubModels = asset->numSubModels;
			converted->cmodels = allocator.allocate_array<target::cmodel_t>(asset->numSubModels);
			for (auto i = 0u; i < asset->numSubModels; i++)
			{
				const auto& model = asset->cmodels[i];
				auto& cmodel = converted->cmodels[i];

				cmodel.bounds = std::bit_cast<target::Bounds>(model.bounds);
				cmodel.radius = model.radius;
				cmodel.physicsAsset = convert_dummy_physics(model.physicsAsset, allocator);
				cmodel.physicsShapeOverrideIdx = model.physicsShapeOverrideIdx;
				cmodel.navObstacleIdx = model.navObstacleIdx;
				cmodel.edgeFirstIndex = model.edgeFirstIndex;
			}
		}

		void reserve_scriptable_dynents(target::MapEnts* converted, utils::memory::allocator& allocator)
		{
			converted->dynEntCount[0] = 64; // TODO: dynents are not converted, reserve as v1 h1_iw7 does
			converted->dynEntCountTotal = converted->dynEntCount[0];
			converted->dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(converted->dynEntCount[0]);
			converted->dynEntPoseList[0][0] = allocator.allocate_array<target::DynEntityPose>(converted->dynEntCount[0]);
			converted->dynEntPoseList[1][0] = allocator.allocate_array<target::DynEntityPose>(converted->dynEntCount[0]);
			converted->dynEntGlobalIdList[0] = allocator.allocate_array<target::DynEntityGlobalId>(converted->dynEntCountTotal);
			converted->dynEntGlobalIdList[1] = allocator.allocate_array<target::DynEntityGlobalId>(converted->dynEntCountTotal);
			for (auto i = 0u; i < converted->dynEntCount[0]; i++)
			{
				auto& dynent = converted->dynEntDefList[0][i];
				dynent.type = target::DYNENT_TYPE_SCRIPTABLEINST;
				dynent.instanceIndex = 500;
				dynent.spawnEnabled = true;
			}

			auto& scriptables = converted->scriptableMapEnts;
			scriptables.totalInstanceCount = 500; // TODO: scriptables are not converted, reserve as v1 h1_iw7 does
			scriptables.runtimeInstanceCount = scriptables.totalInstanceCount;
			scriptables.reservedInstanceCount = scriptables.totalInstanceCount;
			scriptables.instances = allocator.allocate_array<target::ScriptableInstance>(scriptables.totalInstanceCount);
			for (auto& reserved : scriptables.reservedDynents)
			{
				reserved.numReservedDynents = converted->dynEntCount[0];
				reserved.reservedDynents = allocator.allocate_array<target::ScriptableReservedDynent>(reserved.numReservedDynents);
			}
		}
	}

	const char* get_alias_name(const SndAliasLookup& lookup, const SndAliasList* list)
	{
		if (lookup.name && *lookup.name)
		{
			return lookup.name;
		}

		return list && list->aliasName && *list->aliasName ? list->aliasName : nullptr;
	}

	void convert_triggers(const MapTriggers& source, target::MapTriggers& converted, utils::memory::allocator& allocator)
	{
		converted.count = source.count;
		converted.models = convert_array<target::TriggerModel>(source.models, source.count, allocator);
		for (auto i = 0u; i < source.count; i++)
		{
			converted.models[i].physicsAsset = convert_dummy_physics(source.models[i].physicsAsset, allocator);
		}

		converted.hullCount = source.hullCount;
		converted.hulls = convert_array<target::TriggerHull>(source.hulls, source.hullCount, allocator);
		converted.slabCount = source.slabCount;
		converted.slabs = convert_array<target::TriggerSlab>(source.slabs, source.slabCount, allocator);
		converted.windingCount = source.windingCount;
		converted.windings = convert_array<target::TriggerWinding>(source.windings, source.windingCount, allocator);
		converted.windingPointCount = source.windingPointCount;
		converted.windingPoints = convert_array<target::TriggerWindingPoint>(source.windingPoints, source.windingPointCount, allocator);
	}

	void dump(MapEnts* asset)
	{
		utils::memory::allocator allocator;

		auto* converted = allocator.allocate<target::MapEnts>();
		converted->name = asset->name;
		auto entity_string = convert_entity_string(asset);
		converted->entityString = entity_string.data();
		converted->numEntityChars = static_cast<int>(entity_string.size() + 1);

		convert_triggers(asset->trigger, converted->trigger, allocator);
		convert_client_triggers(asset, converted, allocator);

		converted->audioPASpeakerCount = asset->audioPASpeakerCount;
		converted->audioPASpeakers = convert_array<target::AudioPASpeaker>(asset->audioPASpeakers, asset->audioPASpeakerCount, allocator);

		converted->spawnList.spawnsCount = asset->spawnList.spawnsCount;
		converted->spawnList.spawns = convert_array<target::SpawnPointEntityRecord>(asset->spawnList.spawns, asset->spawnList.spawnsCount, allocator);

		convert_submodels(asset, converted, allocator);
		reserve_scriptable_dynents(converted, allocator);

		std::string ents_shapes;
		if (asset->havokEntsShapeData && asset->havokEntsShapeDataSize)
		{
			try
			{
				ents_shapes = havok::convert_ents_shapes(std::string_view(asset->havokEntsShapeData, asset->havokEntsShapeDataSize));
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("%s: %s", asset->name, e.what());
			}
		}

		converted->havokEntsShapeDataSize = static_cast<unsigned int>(ents_shapes.size());
		converted->havokEntsShapeData = ents_shapes.data();

		sound::ensure_map_banks_dumped();
		target::map_ents::dump(converted);
		add_csv_row("map_ents", asset->name);
		dump_map_script(filesystem::get_fastfile(), asset);
	}
}
