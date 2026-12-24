#include <std_include.hpp>
#include "scriptable.hpp"

namespace zonetool::t10::converter::sat::scriptable
{
	namespace
	{
		void convert_events(ScriptableEventDef* source, unsigned int source_count,
			target::ScriptableEventDef*& events, unsigned int& count, convert_context& context);

		void convert_event(const ScriptableEventConditionDef& source, target::ScriptableEventConditionDef& result, convert_context& context)
		{
			copy_field(result, source);
			convert_events(source.eventsA, source.eventACount, result.eventsA, result.eventACount, context);
			convert_events(source.eventsB, source.eventBCount, result.eventsB, result.eventBCount, context);
		}

		void convert_event(const ScriptableEventRandomDef& source, target::ScriptableEventRandomDef& result, convert_context& context)
		{
			copy_field(result, source);
			convert_events(source.eventsA, source.eventACount, result.eventsA, result.eventACount, context);
			convert_events(source.eventsB, source.eventBCount, result.eventsB, result.eventBCount, context);
		}

		void convert_event(const ScriptableEventCollisionDef& source, target::ScriptableEventCollisionDef& result, convert_context&)
		{
			copy_field(result.unknown0, source.unknown0);
			copy_field(result.unknown5, source.unknown4);
			result.physicsAsset = reference<target::PhysicsAsset>(source.physicsAsset);
			result.aiObstacle = reference<target::AIObstacle>(source.aiObstacle);
			result.dataType = target::SCRIPTABLE_MODEL_DATA_MODEL;
			result.model = reference<target::XModel>(source.model);
		}

		void convert_event(const ScriptableEventUnknown9Def& source, target::ScriptableEventUnknown9Def& result, convert_context&)
		{
			copy_field(result.unknown0, source.unknown0);
			copy_field(result.unknown5, source.unknown4);
			result.physicsAsset = reference<target::PhysicsAsset>(source.physicsAsset);
			result.aiObstacle = reference<target::AIObstacle>(source.aiObstacle);
		}

		void convert_event(const ScriptableEventSpawnModelDef& source, target::ScriptableEventSpawnModelDef& result, convert_context&)
		{
			copy_field(result.unknown0, source.unknown0);
			copy_field(result.unknown5, source.unknown4);
			result.dataType = target::SCRIPTABLE_MODEL_DATA_MODEL;
			result.model = reference<target::XModel>(source.model);
		}

		void convert_event(const ScriptableEventAnimationDef& source, target::ScriptableEventAnimationDef& result, convert_context& context)
		{
			copy_field(result, source);
			convert_events(source.eventsAtEnd, source.eventAtEndCount, result.eventsAtEnd, result.eventAtEndCount, context);
		}

		void convert_event(const ScriptableEventUnknownEDef& source, target::ScriptableEventUnknownEDef& result, convert_context&)
		{
			result.unknown0 = -1;
			result.unknown8 = source.unknown0;
			copy_field(result.unknown10, source.unknown8);
		}

		void convert_event(const ScriptableEventNoteTrackDef& source, target::ScriptableEventNoteTrackDef& result, convert_context& context)
		{
			result.noteTrackCount = source.noteTrackCount;
			result.noteTracks = convert_array<target::ScriptableEventNoteTrack>(source.noteTracks, source.noteTrackCount, context.allocator,
				[&](const ScriptableEventNoteTrack& from, target::ScriptableEventNoteTrack& to)
				{
					to.notetrack = static_cast<target::scr_string_t>(from.notetrack);
					convert_events(from.events, from.numEvents, to.events, to.numEvents, context);
				});
		}

		void convert_event(const ScriptableEventPFXDef& source, target::ScriptableEventPFXDef& result, convert_context&)
		{
			std::memcpy(&result, &source, offsetof(ScriptableEventPFXDef, unknownB4));
			copy_field(result.unknownB8, source.unknownB4);
		}

		void convert_event(const ScriptableEventSoundDef& source, target::ScriptableEventSoundDef& result, convert_context&)
		{
			std::memcpy(&result, &source, offsetof(ScriptableEventSoundDef, unknown70));
			result.weapon = reference<target::WeaponCompleteDef>(source.weapon);
			result.unknown84 = source.unknown8C;
			result.unknown94 = source.unknown98;
			result.unknownA0 = source.unknownA4;
			result.unknownA4 = source.unknownA8;
		}

		void convert_event(const ScriptableEventExplosionDef& source, target::ScriptableEventExplosionDef& result, convert_context&)
		{
			result.tagName = source.tagName;
			result.unknown8 = source.unknown8;
			result.unknown10 = 0x1F;
			result.weapon = reference<target::WeaponCompleteDef>(source.weapon);
			copy_field(result.unknown28, source.unknown18);
			copy_field(result.unknown60, source.unknown50);
			copy_field(result.unknown74, source.unknown64);
			result.unknown78 = 1.f;
			std::ranges::fill(result.unknown84, 1.f);
			copy_field(result.unknown9D, source.unknown68);
		}

		void convert_event(const ScriptableEventClientViewSelectorDef& source, target::ScriptableEventClientViewSelectorDef& result, convert_context& context)
		{
			copy_field(result, source);
			convert_events(source.events1p, source.event1pCount, result.events1p, result.event1pCount, context);
			convert_events(source.events3p, source.event3pCount, result.events3p, result.event3pCount, context);
		}

		void convert_event(const ScriptableEventApplyForceDef& source, target::ScriptableEventApplyForceDef& result, convert_context&)
		{
			result.unknown4 = true;
			result.worldSpace = source.worldSpace;
			result.randomRange = source.randomRange;
			copy_field(result.forcePos, source.forcePos);
			copy_field(result.forceVector, source.forceVector);
			copy_field(result.forcePos2, source.forcePos2);
			copy_field(result.forceVector2, source.forceVector2);
		}

		void convert_event(const ScriptableEventApplyAngularForceDef& source, target::ScriptableEventApplyAngularForceDef& result, convert_context&)
		{
			result.unknown4 = true;
			result.worldSpace = source.worldSpace;
			result.randomRange = source.randomRange;
			copy_field(result.forceVector, source.forceVector);
			copy_field(result.forceVector2, source.forceVector2);
		}

		void convert_event(const ScriptableEventUnknown28Def& source, target::ScriptableEventUnknown28Def& result, convert_context&)
		{
			std::memcpy(&result, &source, sizeof(source));
		}

		template <typename T, typename S>
		std::uint8_t* convert_data(const std::uint8_t* data, convert_context& context)
		{
			context.memory_change += static_cast<std::int64_t>(sizeof(T)) - static_cast<std::int64_t>(sizeof(S));
			auto* result = context.allocator.allocate<T>();
			convert_event(*reinterpret_cast<const S*>(data), *result, context);
			return reinterpret_cast<std::uint8_t*>(result);
		}

		bool has_known_layout(const unsigned int type)
		{
			switch (type)
			{
			case 0x1F: case 0x25: case 0x26: case 0x2F: case 0x3B: case 0x40: case 0x44: case 0x4E: case 0x4F: case 0x50: case 0x53:
				return false;
			default:
				return type <= 0x54;
			}
		}

		std::uint8_t* convert_data(const ScriptableEventDef& source, convert_context& context)
		{
			if (!source.data)
			{
				return nullptr;
			}

			switch (source.type)
			{
			case SCRIPTABLE_EVENT_CONDITION:
				return convert_data<target::ScriptableEventConditionDef, ScriptableEventConditionDef>(source.data, context);
			case SCRIPTABLE_EVENT_RANDOM:
				return convert_data<target::ScriptableEventRandomDef, ScriptableEventRandomDef>(source.data, context);
			case SCRIPTABLE_EVENT_COLLISION:
				return convert_data<target::ScriptableEventCollisionDef, ScriptableEventCollisionDef>(source.data, context);
			case SCRIPTABLE_EVENT_UNKNOWN_9:
				return convert_data<target::ScriptableEventUnknown9Def, ScriptableEventUnknown9Def>(source.data, context);
			case SCRIPTABLE_EVENT_SPAWN_MODEL:
				return convert_data<target::ScriptableEventSpawnModelDef, ScriptableEventSpawnModelDef>(source.data, context);
			case SCRIPTABLE_EVENT_ANIMATION:
				return convert_data<target::ScriptableEventAnimationDef, ScriptableEventAnimationDef>(source.data, context);
			case SCRIPTABLE_EVENT_UNKNOWN_E:
				return convert_data<target::ScriptableEventUnknownEDef, ScriptableEventUnknownEDef>(source.data, context);
			case SCRIPTABLE_EVENT_NOTETRACK:
				return convert_data<target::ScriptableEventNoteTrackDef, ScriptableEventNoteTrackDef>(source.data, context);
			case SCRIPTABLE_EVENT_PFX:
				return convert_data<target::ScriptableEventPFXDef, ScriptableEventPFXDef>(source.data, context);
			case SCRIPTABLE_EVENT_SOUND:
				return convert_data<target::ScriptableEventSoundDef, ScriptableEventSoundDef>(source.data, context);
			case SCRIPTABLE_EVENT_EXPLOSION:
				return convert_data<target::ScriptableEventExplosionDef, ScriptableEventExplosionDef>(source.data, context);
			case SCRIPTABLE_EVENT_CLIENT_VIEW_SELECTOR:
				return convert_data<target::ScriptableEventClientViewSelectorDef, ScriptableEventClientViewSelectorDef>(source.data, context);
			case SCRIPTABLE_EVENT_APPLY_FORCE:
				return convert_data<target::ScriptableEventApplyForceDef, ScriptableEventApplyForceDef>(source.data, context);
			case SCRIPTABLE_EVENT_APPLY_ANGULAR_FORCE:
				return convert_data<target::ScriptableEventApplyAngularForceDef, ScriptableEventApplyAngularForceDef>(source.data, context);
			case SCRIPTABLE_EVENT_UNKNOWN_28:
				return convert_data<target::ScriptableEventUnknown28Def, ScriptableEventUnknown28Def>(source.data, context);
			default:
				return source.data;
			}
		}

		void convert_events(ScriptableEventDef* source, const unsigned int source_count,
			target::ScriptableEventDef*& events, unsigned int& count, convert_context& context)
		{
			count = 0;
			events = nullptr;
			if (!source || !source_count)
			{
				return;
			}

			events = context.allocator.allocate_array<target::ScriptableEventDef>(source_count);
			for (auto i = 0u; i < source_count; i++)
			{
				const auto type = source[i].type;
				if (!has_known_layout(type))
				{
					ZONETOOL_WARNING("scriptable \"%s\": event type 0x%X has no known SAT layout", context.name.data(), type);
					continue;
				}

				auto& event = events[count++];
				event.unknown0 = source[i].unknown0;
				event.unknown8 = source[i].unknown8;
				event.type = static_cast<unsigned short>(type >= 0x37 ? type + 1 : type);
				event.data = convert_data(source[i], context);
				context.memory_change += static_cast<std::int64_t>(sizeof(target::ScriptableEventDef)) - static_cast<std::int64_t>(sizeof(ScriptableEventDef));
			}
		}

		target::ScriptableStateHealthDef* convert_health(const ScriptableStateHealthDef* source, convert_context& context)
		{
			if (!source)
			{
				return nullptr;
			}

			context.memory_change += static_cast<std::int64_t>(sizeof(target::ScriptableStateHealthDef)) - static_cast<std::int64_t>(sizeof(ScriptableStateHealthDef));
			auto* result = context.allocator.allocate<target::ScriptableStateHealthDef>();
			copy_field(result->unknown0, source->unknown0);
			result->unknown8 = static_cast<target::scr_string_t>(source->unknown8);
			copy_field(result->unknownC, source->unknownC);
			copy_field(result->unknown34, source->unknown34);
			result->unknown4C = 5.f;
			result->unknown50 = source->unknown4C;
			result->unknown60Size = source->unknown58Size;
			result->unknown60 = source->unknown58;
			result->numWeapons = source->numWeapons;
			result->weapons = reference<target::WeaponCompleteDef>(source->weapons);
			result->numUnknown80 = source->numUnknown78;
			result->unknown80 = source->unknown78;
			copy_field(result->unknown88, source->unknown80);
			result->unknownAC = 1.f;
			return result;
		}

		void convert_state(const ScriptableStateDef& source, target::ScriptableStateDef& result, convert_context& context)
		{
			result.unknown0 = source.unknown0;
			result.unknown8 = source.unknown8;
			result.unknownC = source.unknown10;
			convert_events(source.events, source.numEvents, result.events, result.numEvents, context);
			result.type = static_cast<target::ScriptableStateType>(source.type);
			if (source.type == SCRIPTABLE_STATE_HEALTH)
			{
				result.health = convert_health(source.health, context);
			}
			else
			{
				result.unknown4 = source.unknown4;
			}
		}

		void convert_part(const ScriptablePartDef& source, target::ScriptablePartDef& result, convert_context& context)
		{
			copy_field(result, source);
			result.states = convert_array<target::ScriptableStateDef>(source.states, source.numStates, context.allocator,
				[&](const ScriptableStateDef& from, target::ScriptableStateDef& to)
				{
					convert_state(from, to, context);
				});
		}

		unsigned char convert_unknown_1a(const unsigned char value)
		{
			switch (value)
			{
			case 0x04:
				return 0x03;
			case 0xFF:
				return 0x05;
			default:
				return value;
			}
		}

		target::ScriptableDef* convert(const ScriptableDef* asset, utils::memory::allocator& allocator)
		{
			convert_context context{allocator, xhash_name(asset->name)};
			auto* result = allocator.allocate<target::ScriptableDef>();
			result->name.value = asset->name.value;
			result->unknown8 = static_cast<target::scr_string_t>(asset->unknown8);
			result->unknown10Size = asset->unknown10Size;
			result->unknown10 = asset->unknown10;
			copy_field(result->unknown18, asset->unknown18);
			result->unknown1A = convert_unknown_1a(asset->unknown1A);
			copy_field(result->unknown1B, asset->unknown1B);
			result->nextScriptableDef = reference<target::ScriptableDef>(asset->nextScriptableDef);
			result->flags = asset->flags & ~0x2000u;
			copy_field(result->unknown2C, asset->unknown2C);
			result->parts = convert_array<target::ScriptablePartDef>(asset->parts, asset->numParts, allocator,
				[&](const ScriptablePartDef& from, target::ScriptablePartDef& to)
				{
					convert_part(from, to, context);
				});
			copy_field(result->unknown40, asset->unknown38);
			copy_field(result->unknown50, asset->unknown48);
			copy_field(result->unknown60, asset->unknown58);
			result->numParts = asset->numParts;
			result->unknown65 = asset->unknown5D;
			result->numServerParts = asset->numServerParts;
			result->unknown67 = asset->numServerParts;
			result->serverParts = asset->serverParts;
			result->maxNumDynEntPartsBase = asset->maxNumDynEntPartsBase;
			result->unknown74 = asset->unknown6C;
			result->eventStreamSizeRequiredServer = asset->eventStreamSizeRequiredServer;
			result->eventStreamSizeRequiredClient = asset->eventStreamSizeRequiredClient;
			result->usablePartCount = asset->usablePartCount;
			result->unknown7D = asset->unknown75;
			result->ffMemCost = static_cast<unsigned int>(asset->ffMemCost + context.memory_change
				+ static_cast<std::int64_t>(sizeof(target::ScriptableDef)) - static_cast<std::int64_t>(sizeof(ScriptableDef)));
			result->numUnknown88 = asset->numUnknown80;
			result->unknown88 = asset->unknown80;
			result->animationTreeName = static_cast<target::scr_string_t>(asset->animationTreeName);
			copy_field(result->unknown94, asset->unknown8C);
			result->numXModels = asset->numXModels;
			result->models = reference<target::XModel>(asset->models);
			result->soundBankTransient = reference<target::SndBankTransient>(asset->soundBankTransient);
			copy_field(result->unknownC8, asset->unknownC0);
			return result;
		}
	}

	void dump(ScriptableDef* asset)
	{
		utils::memory::allocator allocator;
		dump_target<target::scriptable_def>(target::ASSET_TYPE_SCRIPTABLE, convert(asset, allocator));
	}
}
