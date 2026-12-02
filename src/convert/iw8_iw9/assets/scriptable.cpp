#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "scriptable.hpp"
#include "sound.hpp"
#include "xmodel.hpp"

namespace zonetool::iw8::converter::iw9::scriptable
{
	namespace target = zonetool::iw9;

	namespace
	{
		struct convert_context
		{
			const ScriptableDef* asset;
			std::vector<const ScriptablePartDef*> flat_parts;
			std::map<int, unsigned int> dropped_events;
			unsigned int dropped_health_filters;
			unsigned int dropped_weapons;
			unsigned int dropped_explosion_weapons;
			unsigned int dropped_hold_durations;
			unsigned short client_stream_size;
			utils::memory::allocator& allocator;
		};

		target::XHash hash_name(const char* name)
		{
			return name ? target::xhash_named(name) : target::XHash{};
		}

		target::XAnimParts* xanim_reference(const XAnimParts* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::XAnimParts>();
			result->name = target::xhash_named(asset->name);
			result->debugName = asset->name;
			return result;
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

		scr_string_t* copy_script_strings(const scr_string_t* strings, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!strings || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<scr_string_t>(count);
			std::memcpy(result, strings, sizeof(scr_string_t) * count);
			return result;
		}

		void collect_flat_parts(const ScriptablePartDef* parts, const unsigned int count, std::vector<const ScriptablePartDef*>& flat_parts)
		{
			for (auto i = 0u; i < count; i++)
			{
				const auto& part = parts[i];
				if (part.flatId >= flat_parts.size())
				{
					flat_parts.resize(part.flatId + 1);
				}

				flat_parts[part.flatId] = &part;
				collect_flat_parts(part.childParts, part.numChildParts, flat_parts);
			}
		}

		std::optional<target::ScriptableEventType> convert_event_type(const Scriptable_EventType type)
		{
			switch (type)
			{
			case Scriptable_EventType_StateChange:
				return target::SCRIPTABLE_EVENT_STATE_CHANGE;
			case Scriptable_EventType_Wait:
				return target::SCRIPTABLE_EVENT_WAIT;
			case Scriptable_EventType_Random:
				return target::SCRIPTABLE_EVENT_RANDOM;
			case Scriptable_EventType_Script:
				return target::SCRIPTABLE_EVENT_SCRIPT;
			case Scriptable_EventType_Model:
				return target::SCRIPTABLE_EVENT_MODEL;
			case Scriptable_EventType_Collision:
				return target::SCRIPTABLE_EVENT_COLLISION;
			case Scriptable_EventType_Animation:
				return target::SCRIPTABLE_EVENT_ANIMATION;
			case Scriptable_EventType_HideShowBone:
				return target::SCRIPTABLE_EVENT_HIDE_SHOW_BONE;
			case Scriptable_EventType_SpawnDynent:
				return target::SCRIPTABLE_EVENT_SPAWN_DYNENT;
			case Scriptable_EventType_PFX:
				return target::SCRIPTABLE_EVENT_PFX;
			case Scriptable_EventType_Sound:
				return target::SCRIPTABLE_EVENT_SOUND;
			case Scriptable_EventType_Explosion:
				return target::SCRIPTABLE_EVENT_EXPLOSION;
			case Scriptable_EventType_Light:
				return target::SCRIPTABLE_EVENT_LIGHT;
			case Scriptable_EventType_Screenshake:
				return target::SCRIPTABLE_EVENT_SCREENSHAKE;
			case Scriptable_EventType_PartDamage:
				return target::SCRIPTABLE_EVENT_PART_DAMAGE;
			case Scriptable_EventType_ApplyForce:
				return target::SCRIPTABLE_EVENT_APPLY_FORCE;
			case Scriptable_EventType_ApplyAngularForce:
				return target::SCRIPTABLE_EVENT_APPLY_ANGULAR_FORCE;
			case Scriptable_EventType_Move:
				return target::SCRIPTABLE_EVENT_MOVE;
			default:
				return {};
			}
		}

		bool is_convertible(const ScriptableEventDef& event)
		{
			if (!convert_event_type(event.type))
			{
				return false;
			}

			return event.type != Scriptable_EventType_Model || event.data.model.dataType == SCRIPTABLE_MODEL_DATA_MODEL;
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, unsigned int count, unsigned int& converted_count, convert_context& context);

		void convert_event_data(const ScriptableEventDef& event, target::ScriptableEventDef& converted, convert_context& context)
		{
			auto& allocator = context.allocator;
			switch (event.type)
			{
			case Scriptable_EventType_StateChange:
			{
				const auto& data = event.data.stateChange;
				auto& result = converted.data.stateChange;
				const auto* part = data.part;
				if (!part && data.partReference.flatId < context.flat_parts.size())
				{
					part = context.flat_parts[data.partReference.flatId];
				}

				if (part)
				{
					result.partReference = (target::xhash(part->name).value & ~0xFFull) | (part->flatId & 0xFF);
				}
				result.stateIdx = data.stateIdx;
				break;
			}
			case Scriptable_EventType_Wait:
			{
				const auto& data = event.data.wait;
				auto& result = converted.data.wait;
				result.delayMin = data.delayMin;
				result.delayMax = data.delayMax;
				result.eventStreamBufferOffsetServer = data.eventStreamBufferOffsetServer;
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				break;
			}
			case Scriptable_EventType_Random:
			{
				const auto& data = event.data.random;
				auto& result = converted.data.random;
				result.threshold = data.threshold;
				result.eventsA = convert_events(data.eventsA, data.eventACount, result.eventACount, context);
				result.eventsB = convert_events(data.eventsB, data.eventBCount, result.eventBCount, context);
				result.eventStreamBufferOffsetServer = data.eventStreamBufferOffsetServer;
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				break;
			}
			case Scriptable_EventType_Script:
			{
				const auto& data = event.data.script;
				auto& result = converted.data.script;
				result.notification = data.notification;
				result.scrNotification = data.scrNotification;
				result.param = data.param;
				result.doNotifyCallback = data.doNotifyCallback;
				break;
			}
			case Scriptable_EventType_Model:
			{
				const auto& data = event.data.model;
				auto& result = converted.data.model;
				result.dataType = target::SCRIPTABLE_MODEL_DATA_MODEL;
				result.model = xmodel::reference(data.data.model, allocator);
				result.neverMoves = data.neverMoves;
				result.dynamicSimulation = data.dynamicSimulation;
				result.activatePhysics = data.activatePhysics;
				break;
			}
			case Scriptable_EventType_Collision:
			{
				const auto& data = event.data.collision;
				auto& result = converted.data.collision;
				result.aiObstacle = data.aiObstacle;
				result.neverMoves = data.neverMoves;
				result.canPush = data.canPush;
				result.canTouch = data.canTouch;
				result.destroyOnExit = data.destroyOnExit;
				const auto has_collmap = data.collmapName && *data.collmapName;
				result.collmapName = has_collmap ? data.collmapName : "";
				result.clipmapCModelIndex = has_collmap ? data.clipmapCModelIndex : -1;
				result.model = xmodel::reference(data.model, allocator);
				break;
			}
			case Scriptable_EventType_Animation:
			{
				const auto& data = event.data.animation;
				auto& result = converted.data.animation;
				result.animation = xanim_reference(data.animation, allocator);
				result.stateful = data.stateful;
				result.overrideAnimation = data.overrideAnimation;
				result.pauseOnExit = data.pauseOnExit;
				result.clientOnlyInMP = data.clientOnlyInMP;
				result.startTimeMin = data.startTimeMin;
				result.startTimeMax = data.startTimeMax;
				result.startTimeNormalized = data.startTimeNormalized;
				result.playbackRateMin = data.playbackRateMin;
				result.playbackRateMax = data.playbackRateMax;
				result.blendTime = data.blendTime;
				result.eventsAtEnd = convert_events(data.eventsAtEnd, data.eventAtEndCount, result.eventAtEndCount, context);
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				result.eventStreamBufferOffsetServer = data.eventStreamBufferOffsetServer;
				break;
			}
			case Scriptable_EventType_HideShowBone:
			{
				const auto& data = event.data.hideShowBone;
				auto& result = converted.data.hideShowBone;
				result.tagName = data.tagName;
				result.scrTagName = data.scrTagName;
				result.unknown18 = "";
				result.hide = data.hide;
				result.allowMissingTag = data.allowMissingTag;
				result.hideShowChildren = data.hideShowChildren;
				result.unknown28 = -1.0f;
				break;
			}
			case Scriptable_EventType_SpawnDynent:
			{
				const auto& data = event.data.spawnDynent;
				auto& result = converted.data.spawnDynent;
				result.stateful = data.stateful;
				result.model = xmodel::reference(data.model, allocator);
				result.tagName = data.tagName ? data.tagName : "";
				result.scrTagName = data.scrTagName;
				result.unknown30 = "";
				result.allowCauseVelocity = data.allowCauseVelocity;
				result.allowNearestVehicleVelocity = data.allowNearestVehicleVelocity;
				result.worldSpaceLinVel = data.worldSpaceLinVel;
				result.worldSpaceAngVel = data.worldSpaceAngVel;
				result.randomRangeLinVel = data.randomRangeLinVel;
				result.randomRangeAngVel = data.randomRangeAngVel;
				std::memcpy(result.launchLinVel, data.launchLinVel, sizeof(vec3_t));
				std::memcpy(result.launchAngVel, data.launchAngVel, sizeof(vec3_t));
				std::memcpy(result.launchLinVel2, data.launchLinVel2, sizeof(vec3_t));
				std::memcpy(result.launchAngVel2, data.launchAngVel2, sizeof(vec3_t));
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				result.allowMissingTag = data.allowMissingTag;
				result.useRootOnMissingTag = data.useRootOnMissingTag;
				result.effectAlias = data.effectAlias ? data.effectAlias : "";
				result.effectDef.particleSystemDef = vfx_reference(data.effectDef, allocator);
				break;
			}
			case Scriptable_EventType_PFX:
			{
				const auto& data = event.data.particleFX;
				auto& result = converted.data.particleFX;
				result.stateful = data.stateful;
				result.scrTagNames = copy_script_strings(data.scrTagNames, data.scrTagCount, allocator);
				result.scrTagCount = result.scrTagNames ? data.scrTagCount : 0;
				result.scrEndTagNames = copy_script_strings(data.scrEndTagNames, data.scrEndTagCount, allocator);
				result.scrEndTagCount = result.scrEndTagNames ? data.scrEndTagCount : 0;
				result.unknown40 = "";
				result.useTagAngles = data.useTagAngles;
				result.effectAlias = data.effectAlias;
				result.effectDef.particleSystemDef = vfx_reference(data.effectDef, allocator);
				result.loopRate = data.loopRate;
				result.oneshotLooping = data.oneshotLooping;
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				result.allowMissingTag = data.allowMissingTag;
				result.useRootOnMissingTag = data.useRootOnMissingTag;
				result.allowNearestVehicleVelocity = data.allowNearestVehicleVelocity;
				result.isViewmodel = data.isViewmodel;
				result.killOnExit = data.killOnExit;
				result.useDynamicScriptedBeamLength = data.useDynamicScriptedBeamLength;
				result.beamBoneAxis = data.beamBoneAxis;
				result.beamLength = data.beamLength;
				break;
			}
			case Scriptable_EventType_Sound:
			{
				const auto& data = event.data.sound;
				auto& result = converted.data.sound;
				result.stateful = data.stateful;
				result.looping = data.looping;
				result.externalPlay = data.externalPlay;
				result.allowMissingTag = data.allowMissingTag;
				result.useRootOnMissingTag = data.useRootOnMissingTag;
				result.groundTraceLength = data.groundTraceLength;
				result.scrTagName = data.scrTagName;
				if (data.soundAlias && *data.soundAlias)
				{
					sound::require_alias(data.soundAlias);
				}
				result.soundAliasHash = sound::alias_hash(data.soundAlias ? data.soundAlias : "");
				break;
			}
			case Scriptable_EventType_Explosion:
			{
				const auto& data = event.data.explosion;
				auto& result = converted.data.explosion;
				result.tagName = data.tagName ? data.tagName : "";
				result.scrTagName = data.scrTagName;
				result.radius = data.radius;
				result.unknown24 = -1.0f;
				result.dmgOuter = data.dmgOuter;
				result.unknown2C = -1.0f;
				result.dmgInner = data.dmgInner;
				result.unknown34 = -1.0f;
				result.unknown39 = true;
				result.unknown3A = true;
				result.allowMissingTag = data.allowMissingTag;
				result.useRootOnMissingTag = data.useRootOnMissingTag;
				context.dropped_explosion_weapons += data.weapon != nullptr;
				break;
			}
			case Scriptable_EventType_Light:
			{
				const auto& data = event.data.light;
				auto& result = converted.data.light;
				result.intensityScaleMin = data.intensityScaleMin;
				result.intensityScaleMax = data.intensityScaleMax;
				result.radiusMin = data.radiusMin;
				result.radiusMax = data.radiusMax;
				result.useColor = data.useColor;
				std::memcpy(result.colorLinearSrgb, data.colorLinearSrgb, sizeof(vec4_t));
				result.useStateTransitionTime = data.useStateTransitionTime;
				result.transitionMin = data.transitionMin;
				result.transitionMax = data.transitionMax;
				result.eventStreamBufferOffsetClient = static_cast<unsigned short>((context.client_stream_size + 3) & ~3);
				context.client_stream_size = static_cast<unsigned short>(result.eventStreamBufferOffsetClient + 0x38); // light record (0x3558660)
				break;
			}
			case Scriptable_EventType_Screenshake:
			{
				const auto& data = event.data.screenshake;
				auto& result = converted.data.screenshake;
				result.stateful = data.stateful;
				result.isEarthquake = data.isEarthquake;
				result.isScreenShake = data.isScreenShake;
				result.tagName = data.tagName ? data.tagName : "";
				result.scrTagName = data.scrTagName;
				result.duration = data.duration;
				result.durationFadeUp = data.durationFadeUp;
				result.durationFadeDown = data.durationFadeDown;
				result.radius = data.radius;
				result.scaleEarthquake = data.scaleEarthquake;
				result.scalePitch = data.scalePitch;
				result.scaleYaw = data.scaleYaw;
				result.scaleRoll = data.scaleRoll;
				result.frequencyPitch = data.frequencyPitch;
				result.frequencyYaw = data.frequencyYaw;
				result.frequencyRoll = data.frequencyRoll;
				result.allowMissingTag = data.allowMissingTag;
				result.useRootOnMissingTag = data.useRootOnMissingTag;
				break;
			}
			case Scriptable_EventType_PartDamage:
			{
				const auto& data = event.data.partDamage;
				auto& result = converted.data.partDamage;
				const auto* part = data.part;
				if (!part && data.partReference.flatId < context.flat_parts.size())
				{
					part = context.flat_parts[data.partReference.flatId];
				}

				if (part)
				{
					result.partReference = (target::xhash(part->name).value & ~0xFFull) | (part->flatId & 0xFF);
				}
				result.amount = data.amount;
				result.destroy = data.destroy;
				result.amountDoT = data.amountDoT;
				result.intervalDoT = data.intervalDoT;
				result.eventStreamBufferOffsetServer = data.eventStreamBufferOffsetServer;
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				break;
			}
			case Scriptable_EventType_ApplyForce:
			{
				const auto& data = event.data.applyForce;
				auto& result = converted.data.applyForce;
				result.worldSpace = data.worldSpace;
				result.randomRange = data.randomRange;
				std::memcpy(result.forcePos, data.forcePos, sizeof(vec3_t));
				std::memcpy(result.forceVector, data.forceVector, sizeof(vec3_t));
				std::memcpy(result.forcePos2, data.forcePos2, sizeof(vec3_t));
				std::memcpy(result.forceVector2, data.forceVector2, sizeof(vec3_t));
				break;
			}
			case Scriptable_EventType_ApplyAngularForce:
			{
				const auto& data = event.data.applyAngularForce;
				auto& result = converted.data.applyAngularForce;
				result.worldSpace = data.worldSpace;
				result.randomRange = data.randomRange;
				std::memcpy(result.forceVector, data.forceVector, sizeof(vec3_t));
				std::memcpy(result.forceVector2, data.forceVector2, sizeof(vec3_t));
				break;
			}
			case Scriptable_EventType_Move:
			{
				const auto& data = event.data.move;
				auto& result = converted.data.move;
				std::memcpy(result.originOffset, data.originOffset, sizeof(vec3_t));
				std::memcpy(result.angleOffset, data.angleOffset, sizeof(vec3_t));
				result.seconds = data.seconds;
				result.secondsAccel = data.secondsAccel;
				result.secondsDecel = data.secondsDecel;
				result.eventStreamBufferOffsetServer = data.eventStreamBufferOffsetServer;
				result.eventStreamBufferOffsetClient = data.eventStreamBufferOffsetClient;
				break;
			}
			default:
				break;
			}
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, const unsigned int count, unsigned int& converted_count, convert_context& context)
		{
			converted_count = 0;
			if (!events)
			{
				return nullptr;
			}

			for (auto i = 0u; i < count; i++)
			{
				if (is_convertible(events[i]))
				{
					converted_count++;
				}
				else
				{
					context.dropped_events[events[i].type]++;
				}
			}

			if (!converted_count)
			{
				return nullptr;
			}

			const auto result = context.allocator.allocate_array<target::ScriptableEventDef>(converted_count);
			auto index = 0u;
			for (auto i = 0u; i < count; i++)
			{
				const auto& event = events[i];
				if (!is_convertible(event))
				{
					continue;
				}

				auto& converted = result[index++];
				converted.base.name = hash_name(event.base.name);
				converted.base.flags = event.base.flags;
				converted.type = *convert_event_type(event.type);
				converted.data.base = context.allocator.allocate<target::ScriptableEventBaseDef>();
				*converted.data.base = converted.base;
				convert_event_data(event, converted, context);
			}

			return result;
		}

		unsigned int convert_hold_duration(const unsigned int duration, convert_context& context)
		{
			switch (duration)
			{
			case SCRIPTABLE_HINT_HOLD_SHORT:
				return 250;
			case SCRIPTABLE_HINT_HOLD_NONE:
				return 0;
			default:
				context.dropped_hold_durations++;
				return 0;
			}
		}

		void convert_state_data(const ScriptableStateDef& state, target::ScriptableStateDef& converted, convert_context& context)
		{
			switch (state.type)
			{
			case Scriptable_StateType_Health:
			{
				const auto& data = state.data.health;
				auto& result = converted.data.health;
				result.scriptId = hash_name(data.script_id);
				result.scrScriptId = data.scrScript_id;
				result.health = data.health;
				result.minimumDamage = data.minimumDamage;
				result.damagePropagationToParent = data.damagePropagationToParent;
				result.damagePropagationToChild = data.damagePropagationToChild;
				result.damagePropagationFromParent = data.damagePropagationFromParent;
				result.damagePropagationFromChild = data.damagePropagationFromChild;
				if (data.numWeaponClasses && data.weaponClasses)
				{
					result.numWeaponClasses = data.numWeaponClasses;
					result.weaponClasses = context.allocator.allocate_array<unsigned int>(data.numWeaponClasses);
					for (auto i = 0u; i < data.numWeaponClasses; i++)
					{
						result.weaponClasses[i] = static_cast<unsigned int>(data.weaponClasses[i]);
					}
				}

				context.dropped_weapons += data.numWeapons;
				context.dropped_health_filters += data.validDamageCause || data.validAttackers || data.validAttackerTeams ? 1 : 0;
				break;
			}
			case Scriptable_StateType_Scripted:
			{
				const auto& data = state.data.scripted;
				auto& result = converted.data.scripted;
				result.scriptId = hash_name(data.script_id);
				result.scrScriptId = data.scrScript_id;
				break;
			}
			case Scriptable_StateType_Usable:
			{
				const auto& data = state.data.usable;
				auto& result = converted.data.usable;
				result.scriptId = hash_name(data.script_id);
				result.scrScriptId = data.scrScript_id;
				result.faceFOV = data.faceFOV;
				result.useFOV = data.useFOV;
				result.useRadius = data.useRadius;
				result.useRadiusAuto = data.useRadiusAuto;
				result.unknown28 = -1.0f; // stock 60 of 60
				result.unknown2C = -1.0f;
				result.useRadiusDisplay = data.useRadiusDisplay;
				result.unknown38 = -1.0f;
				result.useRadiusMinimized = data.useRadiusMinimized;
				result.gotoNextStateOnUse = data.gotoNextStateOnUse;
				result.allowMissingTag = data.allowMissingTag;
				result.usableWhenObstructed = data.usableWhenObstructed;
				std::memcpy(result.useOffset, data.useOffset, sizeof(vec3_t));
				std::memcpy(result.angleOffset, data.angleOffset, sizeof(vec3_t));
				result.hintHoldMs = convert_hold_duration(data.hintHoldDuration, context);
				result.hintTag = data.hintTag;
				result.hintString = data.hintString;
				result.hintStringDisabled = data.hintStringDisabled;
				result.hintIcon = data.hintIcon;
				if (data.hintIconImage)
				{
					result.hintIconImage = context.allocator.allocate<target::GfxImage>();
					result.hintIconImage->name = material::name(data.hintIconImage->name);
				}
				result.unknownA4 = 2; // stock 60 of 60
				break;
			}
			default:
				break;
			}
		}

		target::ScriptableStateDef* convert_states(const ScriptableStateDef* states, const unsigned int count, convert_context& context)
		{
			if (!states || !count)
			{
				return nullptr;
			}

			const auto result = context.allocator.allocate_array<target::ScriptableStateDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& state = states[i];
				auto& converted = result[i];
				converted.base.name = hash_name(state.base.name);
				converted.base.flags = state.base.flags & ~target::SCRIPTABLE_FLAG_UNKNOWN_40;
				converted.base.events = convert_events(state.base.events, state.base.numEvents, converted.base.numEvents, context);
				converted.base.unknown10 = converted.base.numEvents;
				converted.type = static_cast<target::ScriptableStateType>(state.type);
				converted.data.base = context.allocator.allocate<target::ScriptableStateBaseDef>();
				*converted.data.base = converted.base;
				convert_state_data(state, converted, context);
			}

			return result;
		}

		void convert_part(const ScriptablePartDef& part, target::ScriptablePartDef& converted, convert_context& context)
		{
			auto& allocator = context.allocator;
			converted.name = hash_name(part.name);
			converted.scrName = part.scrName;
			converted.flags = part.flags & ~target::SCRIPTABLE_FLAG_UNKNOWN_40;
			converted.flatId = static_cast<unsigned char>(part.flatId);
			converted.unknown15 = converted.flatId;
			converted.serverInstanceFlatId = part.flags & target::SCRIPTABLE_PART_FLAG_SERVER_INSTANCED ? static_cast<unsigned short>(part.serverInstanceFlatId) : 0xFFFF;
			converted.serverControlledFlatId = part.flags & target::SCRIPTABLE_PART_FLAG_SERVER_CONTROLLED ? static_cast<unsigned short>(part.serverControlledFlatId) : 0xFFFF;
			converted.unknown1A = 1; // stock 311 of 311
			converted.tagName = part.tagName;
			converted.scrTagName = part.scrTagName;
			converted.numStates = part.numStates;
			converted.states = convert_states(part.states, part.numStates, context);
			converted.eventStreamBufferOffsetServer = part.eventStreamBufferOffsetServer;
			converted.eventStreamBufferOffsetClient = part.eventStreamBufferOffsetClient;

			if (part.childParts && part.numChildParts)
			{
				converted.numChildParts = part.numChildParts;
				converted.childParts = allocator.allocate_array<unsigned char>(part.numChildParts);
				for (auto i = 0u; i < part.numChildParts; i++)
				{
					converted.childParts[i] = static_cast<unsigned char>(part.childParts[i].flatId);
				}
			}

			if (part.damageTagOverrides && part.numDamageTagOverrides)
			{
				converted.numDamageTagOverrides = part.numDamageTagOverrides;
				converted.damageTagOverrides = allocator.allocate_array<target::ScriptableDamageTagOverride>(part.numDamageTagOverrides);
				for (auto i = 0u; i < part.numDamageTagOverrides; i++)
				{
					converted.damageTagOverrides[i].tag = part.damageTagOverrides[i].tag;
					converted.damageTagOverrides[i].scrTag = part.damageTagOverrides[i].scrTag;
				}
			}
		}

		void convert_parts(convert_context& context, target::ScriptableDef& converted)
		{
			const auto* asset = context.asset;
			collect_flat_parts(asset->parts, asset->numParts, context.flat_parts);
			const auto count = static_cast<unsigned int>(context.flat_parts.size());

			converted.numParts = static_cast<unsigned char>(count);
			converted.partCount = converted.numParts;
			converted.parts = context.allocator.allocate_array<target::ScriptablePartDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				if (context.flat_parts[i])
				{
					convert_part(*context.flat_parts[i], converted.parts[i], context);
				}
			}

			converted.numRootParts = asset->numParts;
			converted.rootParts = context.allocator.allocate_array<unsigned char>(asset->numParts);
			for (auto i = 0u; i < asset->numParts; i++)
			{
				converted.rootParts[i] = static_cast<unsigned char>(asset->parts[i].flatId);
			}

			if (asset->serverInstancedPartCount && asset->serverInstancedPartCount != count)
			{
				converted.serverParts = context.allocator.allocate_array<unsigned char>(asset->serverInstancedPartCount);
				for (auto i = 0u; i < count; i++)
				{
					const auto* part = context.flat_parts[i];
					if (part && part->flags & target::SCRIPTABLE_PART_FLAG_SERVER_INSTANCED && part->serverInstanceFlatId < asset->serverInstancedPartCount)
					{
						converted.serverParts[part->serverInstanceFlatId] = static_cast<unsigned char>(i);
					}
				}
			}
		}

		void warn_dropped(const convert_context& context)
		{
			const auto* name = context.asset->name;
			for (const auto& [type, count] : context.dropped_events)
			{
				ZONETOOL_WARNING("scriptable \"%s\": %u events of IW8 type 0x%X are dropped", name, count, type);
			}

			if (context.dropped_weapons)
			{
				ZONETOOL_WARNING("scriptable \"%s\": %u health state weapons are dropped", name, context.dropped_weapons);
			}

			if (context.dropped_explosion_weapons)
			{
				ZONETOOL_WARNING("scriptable \"%s\": %u explosion event weapons are dropped", name, context.dropped_explosion_weapons);
			}

			if (context.dropped_health_filters)
			{
				ZONETOOL_WARNING("scriptable \"%s\": %u health states lose their damage cause, attacker and team filters", name, context.dropped_health_filters);
			}

			if (context.dropped_hold_durations)
			{
				ZONETOOL_WARNING("scriptable \"%s\": %u usable states lose their medium or long hint hold duration", name, context.dropped_hold_durations);
			}
		}
	}

	target::ScriptableDef* convert(const ScriptableDef* asset, utils::memory::allocator& allocator)
	{
		convert_context context{.asset = asset, .allocator = allocator};
		context.client_stream_size = asset->eventStreamSizeRequiredClient;

		const auto converted = allocator.allocate<target::ScriptableDef>();
		converted->name = target::xhash_named(asset->name);
		if (asset->nextScriptableDef)
		{
			converted->nextScriptableDef = allocator.allocate<target::ScriptableDef>();
			converted->nextScriptableDef->name = target::xhash_named(asset->nextScriptableDef->name);
		}

		converted->flags = asset->flags & ~target::SCRIPTABLE_FLAG_UNKNOWN_40;
		convert_parts(context, *converted);
		converted->serverInstancedPartCount = static_cast<unsigned char>(asset->serverInstancedPartCount);
		converted->serverControlledPartCount = static_cast<unsigned char>(asset->serverControlledPartCount);
		converted->unknown48 = converted->serverInstancedPartCount;
		converted->unknown49 = converted->serverControlledPartCount;
		converted->maxNumDynEntPartsBase = asset->maxNumDynEntPartsBase;
		converted->eventStreamSizeRequiredServer = asset->eventStreamSizeRequiredServer; // TODO: re-verify, stock doors 44 against 32
		converted->eventStreamSizeRequiredClient = context.client_stream_size;
		converted->usablePartCount = static_cast<unsigned char>(asset->usablePartCount);
		converted->ffMemCost = asset->ffMemCost; // TODO: re-verify
		converted->animationTreeName = asset->animationTreeName;
		converted->networkLODRangeOverrideDistance = asset->networkLODRangeOverrideDistance;

		if (asset->models && asset->numXModels)
		{
			converted->numXModels = asset->numXModels;
			converted->models = allocator.allocate_array<target::XModel*>(asset->numXModels);
			for (auto i = 0u; i < asset->numXModels; i++)
			{
				converted->models[i] = xmodel::reference(asset->models[i], allocator);
			}
		}

		warn_dropped(context);
		return converted;
	}

	void dump(const ScriptableDef* asset)
	{
		utils::memory::allocator allocator;
		zonetool::iw9::scriptable_def::dump(convert(asset, allocator));
		add_csv_row("scriptable", asset->name);
	}
}
