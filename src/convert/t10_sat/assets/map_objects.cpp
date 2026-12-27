#include <std_include.hpp>
#include "map_objects.hpp"
#include "entity_table.hpp"
#include "mapents.hpp"
#include "sound.hpp"

namespace zonetool::t10::converter::sat::map_objects
{
	namespace
	{
		target::MapGameEntities* convert_entities(const MapGameEntities* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::MapGameEntities>();
			result->entityTable = entity_table::convert(source->entityTable, allocator);
			result->spawnerCount = source->spawnerCount;
			result->spawners = same_layout<target::MapGameSpawner>(source->spawners);
			result->scriptBrushModelCount = source->scriptBrushModelCount;
			result->scriptBrushModels = reference<target::ScriptBrushModelDef>(source->scriptBrushModels);
			return result;
		}

		target::MapEntsSoundList* convert_sounds(const MapEntsSoundList* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::MapEntsSoundList>();
			copy_field(result->unknown0, source->unknown0);
			result->records = convert_array<target::MapEntsSoundRecord>(source->records, source->count, allocator, [&](const MapEntsSoundRecord& from, target::MapEntsSoundRecord& to)
			{
				copy_field(to.unknown0, from.unknown0);
				to.data = reinterpret_cast<target::MapEntsSoundData*>(sound::convert_alias_data(reinterpret_cast<const SndAliasData*>(from.data), allocator));
				to.unknown10 = from.unknown10;
				std::memcpy(to.unknown18, from.unknown18, sizeof(to.unknown18));
				to.asset = reference<target::SndAsset>(from.asset);
				copy_field(to.unknown28, from.unknown30);
			});
			result->count = source->count;
			return result;
		}

		void convert_oneshot(const MapEntsOneshotEffect& source, target::MapEntsOneshotEffect& result, utils::memory::allocator& allocator)
		{
			copy_field(result.origin, source.origin);
			copy_field(result.angles, source.angles);
			copy_field(result.unknown18, source.unknown18);
			result.sounds = convert_sounds(source.sounds, allocator);
			result.radius = source.radius;
			result.delayMsec = source.delayMsec;
			result.vfx = reference<target::ParticleSystemDef>(source.vfx);
			result.unknown38 = source.unknown38;
			result.priority = source.priority;
			result.unknown3D = source.unknown3B;
			copy_field(result.areaSwap, source.areaSwap);
			result.unknown40[0] = source.unknown3E;
			result.unknown40[1] = source.unknown3F;
		}

		template <typename T, typename S>
		void convert_sound_user(const S& source, T& result, utils::memory::allocator& allocator)
		{
			if (source.priority || source.unknown29 || source.unknown2A)
			{
				throw std::runtime_error("map_fx_objects: sound priority has no known SAT offset");
			}

			copy_field(result.unknown0, source.unknown0);
			result.sounds = convert_sounds(source.sounds, allocator);
			copy_field(result.areaSwap, source.areaSwap);
		}

		void convert_effects(const MapFxObjectsData& source, target::MapFxObjectsData& result, const unsigned int effect_count, utils::memory::allocator& allocator)
		{
			result.oneshotEffectCount = source.oneshotEffectCount;
			result.oneshotEffects = convert_array<target::MapEntsOneshotEffect>(source.oneshotEffects, source.oneshotEffectCount, allocator, [&](const auto& from, auto& to)
			{
				convert_oneshot(from, to, allocator);
			});
			result.oneshotEffectsTree = same_layout<target::SpatialPartition_Tree>(source.oneshotEffectsTree);
			result.unknown18 = source.unknown18;
			result.unknown20 = source.unknown20;
			result.unknown28 = source.unknown28;
			result.unknown30 = convert_array<target::MapEntsEffectRecord40>(source.unknown30, source.unknown28, allocator, [&](const auto& from, auto& to)
			{
				copy_field(to, from);
				to.sounds = convert_sounds(from.sounds, allocator);
			});
			result.unknown38 = source.unknown38;
			result.unknown40 = convert_array<target::MapEntsSoundUser38>(source.unknown40, source.unknown38, allocator, [&](const auto& from, auto& to)
			{
				convert_sound_user(from, to, allocator);
				copy_field(to.unknown30, from.unknown30);
			});
			result.unknown48 = source.unknown48;
			result.unknown50 = convert_array<target::MapEntsSoundUser30>(source.unknown50, source.unknown48, allocator, [&](const auto& from, auto& to)
			{
				convert_sound_user(from, to, allocator);
			});
			result.unknown58 = source.unknown58;
			result.unknown60 = convert_array<target::MapEntsSoundUser40>(source.unknown60, source.unknown58, allocator, [&](const auto& from, auto& to)
			{
				convert_sound_user(from, to, allocator);
				copy_field(to.unknown30, from.unknown30);
			});
			result.unknown68 = source.unknown68;
			result.unknown70 = convert_array<target::MapEntsSoundUser1D0>(source.unknown70, source.unknown68, allocator, [&](const auto& from, auto& to)
			{
				convert_sound_user(from, to, allocator);
				copy_field(to.unknown30, from.unknown30);
				to.unknown1BC = from.unknown1C0;
				copy_field(to.unknown1C0, from.unknown1C4);
				to.unknown1CC = from.unknown1BC;
			});
			result.unknown78 = same_layout<target::SpatialPartition_Tree>(source.unknown78);
			result.unknown80 = source.unknown80;
			result.unknown88 = convert_array<target::MapEntsVfxSoundRecord>(source.unknown88, source.unknown80, allocator, [&](const auto& from, auto& to)
			{
				if (from.unknown34 || from.priority || from.unknown37)
				{
					throw std::runtime_error("map_fx_objects: effect priority has no known SAT offset");
				}

				copy_field(to.unknown0, from.unknown0);
				to.sounds = convert_sounds(from.sounds, allocator);
				to.vfx = reference<target::ParticleSystemDef>(from.vfx);
				to.radius = from.radius;
				copy_field(to.areaSwap, from.areaSwap);
			});
			result.unknown90 = same_layout<target::SpatialPartition_Tree>(source.unknown90);
			result.unknown98 = source.unknown98;
			result.unknownA0 = same_layout<target::MapEntsScriptStringPair>(source.unknownA0);
			result.unknownA8 = source.unknownA8;
			result.unknownB0 = source.unknownB0;
			result.unknownB8 = same_layout<target::SpatialPartition_Tree>(source.unknownB8);
			result.unknownD8 = effect_count;
			result.unknownE0 = source.unknownC0 == effect_count ? source.unknownC8 : allocator.allocate_array<unsigned short>(effect_count);
			copy_field(result.unknownE8, source.unknownD0);
			result.unknownF0 = source.unknownD8;
			result.unknownF8 = source.unknownE0;
		}
	}

	void dump(ScriptBrushModelDef* asset)
	{
		utils::memory::allocator allocator;
		target::ScriptBrushModelDef result{};
		copy_field(result, *asset);
		result.entityTable = entity_table::convert(asset->entityTable, allocator);
		dump_target<target::script_brush_model>(target::ASSET_TYPE_SCRIPTBRUSHMODEL, &result);
	}

	void dump(MapGameObjects* asset)
	{
		utils::memory::allocator allocator;
		target::MapGameObjects result{};
		result.name.value = asset->name.value;
		result.entities = convert_entities(asset->entities, allocator);
		result.scriptables = convert_array<target::MapEntsScriptables>(asset->scriptables, 1, allocator, [&](const auto& from, auto& to)
		{
			mapents::convert_scriptables(from, to, allocator);
		});
		result.unknown20 = convert_array<target::MapEntsUnknown4A0>(asset->unknown18, 1, allocator, [&](const auto& from, auto& to)
		{
			mapents::convert_unknown_4a0(from, to, allocator);
		});
		result.unknown28 = same_layout<target::MapEntsUnknown438>(asset->unknown20);
		result.unknown30 = same_layout<target::MapEntsUnknown488>(asset->unknown28);
		result.dynEnts = same_layout<target::MapEntsDynEnts>(asset->dynEnts);
		copy_field(result.physics, asset->physics);
		copy_field(result.unknown88, asset->unknown80);
		dump_target<target::map_game_objects>(target::ASSET_TYPE_MAP_GAME_OBJECTS, &result);
	}

	void dump(MapFxObjects* asset)
	{
		utils::memory::allocator allocator;
		target::MapFxObjects result{};
		result.name.value = asset->name.value;
		convert_effects(asset->effects, result.effects, asset->effectCount, allocator);
		copy_field(result.unknown120, asset->unknownF0);
		result.unknown130 = asset->unknown100;
		result.unknown138 = asset->unknown108;
		copy_field(result.unknown140, asset->unknown110);
		result.effectCount = asset->effectCount;
		copy_field(result.unknown154, asset->unknown124);
		dump_target<target::map_fx_objects>(target::ASSET_TYPE_MAP_FX_OBJECTS, &result);
	}
}
