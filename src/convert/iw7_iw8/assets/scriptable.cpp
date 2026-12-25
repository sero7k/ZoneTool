#include <std_include.hpp>

#include "../include.hpp"
#include "scriptable.hpp"
#include "sound.hpp"
#include "vfx.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <iw8/assets/scriptable.hpp>

namespace zonetool::iw7::converter::iw8::scriptable
{
	namespace
	{
		namespace target = zonetool::iw8;

		bool is_supported(const ScriptableEventDef* events, unsigned int count);

		bool is_supported(const ScriptableEventDef& event)
		{
			switch (event.type)
			{
			case Scriptable_EventType_Model:
			case Scriptable_EventType_Wait:
			case Scriptable_EventType_Sound:
			case Scriptable_EventType_ApplyForce:
				return true;
			case Scriptable_EventType_PFX:
				return !event.data.particleFX.effectDef.u.data || event.data.particleFX.effectDef.type == FX_COMBINED_VFX;
			case Scriptable_EventType_TeamSelector:
				return is_supported(event.data.teamSelector.eventsPass, event.data.teamSelector.eventPassCount)
					&& is_supported(event.data.teamSelector.eventsFail, event.data.teamSelector.eventFailCount);
			case Scriptable_EventType_StateChange:
				return event.data.stateChange.partReference.type == type_1453E1C00; // TODO: other part reference types
			case Scriptable_EventType_Animation:
				return is_supported(event.data.animation.eventsAtEnd, event.data.animation.eventAtEndCount);
			default:
				return false;
			}
		}

		bool is_supported(const ScriptableEventDef* events, const unsigned int count)
		{
			for (auto i = 0u; i < count; i++)
			{
				if (!is_supported(events[i]))
				{
					return false;
				}
			}

			return true;
		}

		bool is_supported(const ScriptablePartDef* parts, const unsigned int count)
		{
			for (auto i = 0u; i < count; i++)
			{
				const auto& part = parts[i];
				for (auto j = 0u; j < part.numStates; j++)
				{
					const auto& state = part.states[j];
					if (state.type != Scriptable_StateType_Simple && state.type != Scriptable_StateType_Scripted && state.type != Scriptable_StateType_Health)
					{
						return false;
					}

					if (!is_supported(state.base.events, state.base.numEvents))
					{
						return false;
					}
				}

				if (!is_supported(part.childParts, part.numChildParts))
				{
					return false;
				}
			}

			return true;
		}

		bool is_supported(const ScriptableDef& asset)
		{
			return asset.numParts && is_supported(asset.parts, asset.numParts);
		}

		template <typename T>
		T* make_named(const char* name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<T>();
			result->name = name;
			return result;
		}

		target::XModel* convert_model(const XModel* model, utils::memory::allocator& allocator)
		{
			if (!model)
			{
				return nullptr;
			}

			if (const auto loaded = static_cast<XModel*>(db_find_asset(ASSET_TYPE_XMODEL, model->name)); loaded && loaded->numsurfs)
			{
				xmodel::dump(loaded);
			}

			return make_named<target::XModel>(model->name, allocator);
		}

		target::XAnimParts* convert_animation(const XAnimParts* animation, utils::memory::allocator& allocator)
		{
			if (!animation)
			{
				return nullptr;
			}

			xanim::dump(static_cast<XAnimParts*>(db_find_asset(ASSET_TYPE_XANIMPARTS, animation->name)));
			return make_named<target::XAnimParts>(animation->name, allocator);
		}

		int convert_flags(const int flags)
		{
			return (flags & target::SCRIPTABLE_FLAG_ANIMATION) ? flags | target::SCRIPTABLE_FLAG_CLIENT_ANIMATION : flags;
		}

		target::Scriptable_TeamFilter convert_team_filter(const Scriptable_TeamFilter filter)
		{
			switch (filter)
			{
			case Scriptable_Team_Filter_Bad:
				return target::Scriptable_Team_Filter_Bad;
			case Scriptable_Team_Filter_Axis:
				return target::Scriptable_Team_Filter_Axis;
			case Scriptable_Team_Filter_Allies:
				return target::Scriptable_Team_Filter_Allies;
			case Scriptable_Team_Filter_Three:
				return target::Scriptable_Team_Filter_Three;
			case Scriptable_Team_Filter_Neutral:
				return target::Scriptable_Team_Filter_Neutral;
			case Scriptable_Team_Filter_Dead:
				return target::Scriptable_Team_Filter_Dead;
			case Scriptable_Team_Filter_My_Team:
				return target::Scriptable_Team_Filter_My_Team;
			case Scriptable_Team_Filter_Enemy_Team:
				return target::Scriptable_Team_Filter_Enemy_Team;
			case Scriptable_Team_Filter_All_But_My_Team:
				return target::Scriptable_Team_Filter_All_But_My_Team;
			case Scriptable_Team_Filter_All_But_Enemy_Team:
				return target::Scriptable_Team_Filter_All_But_Enemy_Team;
			case Scriptable_Team_Filter_Enemy_Team_And_Me:
				return target::Scriptable_Team_Filter_Enemy_Team_And_Me;
			case Scriptable_Team_Filter_Just_Me:
				return target::Scriptable_Team_Filter_Just_Me;
			default:
				return target::Scriptable_Team_Filter_All;
			}
		}

		target::ParticleSystemDef* convert_effect(const FxCombinedDef& effect, utils::memory::allocator& allocator)
		{
			if (!effect.u.vfx)
			{
				return nullptr;
			}

			vfx::dump(effect.u.vfx);
			return make_named<target::ParticleSystemDef>(effect.u.vfx->name, allocator);
		}

		target::scr_string_t* convert_strings(const scr_string_t* strings, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!strings || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::scr_string_t>(count);
			std::transform(strings, strings + count, result, [](const scr_string_t string) { return static_cast<target::scr_string_t>(string); });
			return result;
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, unsigned int count, unsigned int part_flat_id,
			utils::memory::allocator& allocator);

		void convert_model_event(const ScriptableEventModelDef& event, target::ScriptableEventDef& result, utils::memory::allocator& allocator)
		{
			result.type = target::Scriptable_EventType_Model;

			auto& model = result.data.model;
			model.base = &result.base;
			model.dataType = target::SCRIPTABLE_MODEL_DATA_MODEL;
			model.data.model = convert_model(event.model, allocator);
			model.neverMoves = event.neverMoves;
			model.dynamicSimulation = event.dynamicSimulation;
			model.activatePhysics = event.activatePhysics;
		}

		void convert_wait_event(const ScriptableEventWaitDef& event, target::ScriptableEventDef& result)
		{
			result.type = target::Scriptable_EventType_Wait;

			auto& wait = result.data.wait;
			wait.base = &result.base;
			wait.delayMin = event.delayMin;
			wait.delayMax = event.delayMax;
			wait.eventStreamBufferOffsetServer = static_cast<unsigned short>(event.eventStreamBufferOffsetServer);
			wait.eventStreamBufferOffsetClient = static_cast<unsigned short>(event.eventStreamBufferOffsetClient);
		}

		void convert_sound_event(const ScriptableEventSoundDef& event, target::ScriptableEventDef& result)
		{
			auto& converted = result.data.sound;
			converted.looping = event.soundAlias && sound::is_looping(event.soundAlias);

			result.type = target::Scriptable_EventType_Sound;
			result.base.flags = converted.looping ? 0x200 : 0;

			converted.base = &result.base;
			converted.stateful = event.stateful;
			converted.tagName = event.tagName;
			converted.scrTagName = static_cast<target::scr_string_t>(event.scrTagName);
			converted.soundAlias = event.soundAlias;
			converted.groundTraceLength = 40.0f; // TODO: stock value
		}

		void convert_state_change_event(const ScriptableEventStateChangeDef& event, target::ScriptableEventDef& result, const unsigned int part_flat_id)
		{
			result.type = target::Scriptable_EventType_StateChange;

			auto& state_change = result.data.stateChange;
			state_change.base = &result.base;
			state_change.partReference.flatId = part_flat_id;
			state_change.stateIdx = event.stateIdx;
		}

		void convert_animation_event(const ScriptableEventAnimationDef& event, target::ScriptableEventDef& result, const unsigned int part_flat_id,
			utils::memory::allocator& allocator)
		{
			result.type = target::Scriptable_EventType_Animation;

			auto& animation = result.data.animation;
			animation.base = &result.base;
			animation.animation = convert_animation(event.animation, allocator);
			animation.stateful = event.stateful;
			animation.overrideAnimation = event.overrideAnimation;
			animation.pauseOnExit = event.pauseOnExit;
			animation.clientOnlyInMP = event.clientOnlyInMP;
			animation.startTimeMin = event.startTimeMin;
			animation.startTimeMax = event.startTimeMax;
			animation.startTimeNormalized = event.startTimeNormalized;
			animation.playbackRateMin = event.playbackRateMin;
			animation.playbackRateMax = event.playbackRateMax;
			animation.blendTime = event.blendTime;
			animation.eventAtEndCount = event.eventAtEndCount;
			animation.eventsAtEnd = convert_events(event.eventsAtEnd, event.eventAtEndCount, part_flat_id, allocator);
			animation.eventStreamBufferOffsetClient = event.eventStreamBufferOffsetClient;
			animation.eventStreamBufferOffsetServer = event.eventStreamBufferOffsetServer;
		}

		void convert_effect_event(const ScriptableEventPFXDef& event, target::ScriptableEventDef& result, utils::memory::allocator& allocator)
		{
			result.type = target::Scriptable_EventType_PFX;

			auto& effect = result.data.particleFX;
			effect.base = &result.base;
			effect.stateful = event.stateful;
			effect.scrTagNames = convert_strings(event.scrTagNames, event.scrTagCount, allocator);
			effect.scrTagCount = event.scrTagCount;
			effect.scrEndTagNames = convert_strings(event.scrEndTagNames, event.scrEndTagCount, allocator);
			effect.scrEndTagCount = event.scrEndTagCount;
			effect.useTagAngles = event.useTagAngles;
			effect.effectAlias = event.effectAlias;
			effect.effectDef.particleSystemDef = convert_effect(event.effectDef, allocator);
			effect.loopRate = event.loopRate;
			effect.oneshotLooping = event.oneshotLooping;
			effect.eventStreamBufferOffsetClient = static_cast<unsigned short>(event.eventStreamBufferOffsetClient);
			effect.allowMissingTag = event.allowMissingTag;
			effect.useRootOnMissingTag = event.useRootOnMissingTag;
			effect.isViewmodel = event.isViewmodel;
			effect.killOnExit = event.killOnExit;
			effect.useDynamicScriptedBeamLength = event.useDynamicScriptedBeamLength;
			effect.beamBoneAxis = event.beamBoneAxis;
			effect.beamLength = event.beamLength;
		}

		void convert_team_selector_event(const ScriptableEventTeamSelectorDef& event, target::ScriptableEventDef& result, const unsigned int part_flat_id,
			utils::memory::allocator& allocator)
		{
			result.type = target::Scriptable_EventType_TeamSelector;

			auto& selector = result.data.teamSelector;
			selector.base = &result.base;
			selector.teamFilter = convert_team_filter(event.teamFilter);
			selector.testLocalPlayer = event.testLocalPlayer;
			selector.eventPassCount = event.eventPassCount;
			selector.eventsPass = convert_events(event.eventsPass, event.eventPassCount, part_flat_id, allocator);
			selector.eventFailCount = event.eventFailCount;
			selector.eventsFail = convert_events(event.eventsFail, event.eventFailCount, part_flat_id, allocator);
			selector.eventStreamBufferOffsetClient = event.eventStreamBufferOffsetClient;
			selector.eventStreamBufferOffsetServer = event.eventStreamBufferOffsetServer;
		}

		void convert_apply_force_event(const ScriptableEventApplyForceDef& event, target::ScriptableEventDef& result)
		{
			result.type = target::Scriptable_EventType_ApplyForce;

			auto& force = result.data.applyForce;
			force.base = &result.base;
			std::ranges::copy(event.forcePos, force.forcePos);
			std::ranges::copy(event.forceVector, force.forceVector);
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, const unsigned int count, const unsigned int part_flat_id,
			utils::memory::allocator& allocator)
		{
			if (!count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ScriptableEventDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& event = events[i];
				result[i].base.name = event.base.name;
				result[i].base.flags = convert_flags(event.base.flags);

				switch (event.type)
				{
				case Scriptable_EventType_Model:
					convert_model_event(event.data.model, result[i], allocator);
					break;
				case Scriptable_EventType_Wait:
					convert_wait_event(event.data.wait, result[i]);
					break;
				case Scriptable_EventType_Sound:
					convert_sound_event(event.data.sound, result[i]);
					break;
				case Scriptable_EventType_StateChange:
					convert_state_change_event(event.data.stateChange, result[i], part_flat_id);
					break;
				case Scriptable_EventType_PFX:
					convert_effect_event(event.data.particleFX, result[i], allocator);
					break;
				case Scriptable_EventType_TeamSelector:
					convert_team_selector_event(event.data.teamSelector, result[i], part_flat_id, allocator);
					break;
				case Scriptable_EventType_ApplyForce:
					convert_apply_force_event(event.data.applyForce, result[i]);
					break;
				default:
					convert_animation_event(event.data.animation, result[i], part_flat_id, allocator);
					break;
				}
			}

			return result;
		}

		target::ScriptableStateDef* convert_states(const ScriptableStateDef* states, const unsigned int count, const unsigned int part_flat_id,
			utils::memory::allocator& allocator)
		{
			if (!count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ScriptableStateDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& state = states[i];
				auto& converted = result[i];
				converted.base.name = state.base.name;
				converted.base.flags = convert_flags(state.base.flags);
				converted.base.numEvents = state.base.numEvents;
				converted.base.events = convert_events(state.base.events, state.base.numEvents, part_flat_id, allocator);

				if (state.type == Scriptable_StateType_Scripted)
				{
					converted.type = target::Scriptable_StateType_Scripted;
					converted.data.scripted.base = &converted.base;
					converted.data.scripted.script_id = state.data.scripted.script_id;
					converted.data.scripted.scrScript_id = static_cast<target::scr_string_t>(state.data.scripted.scrScript_id);
				}
				else if (state.type == Scriptable_StateType_Health)
				{
					const auto& source = state.data.health;
					auto& health = converted.data.health;
					converted.type = target::Scriptable_StateType_Health;
					health.base = &converted.base;
					health.health = source.health;
					health.validDamageCause = static_cast<target::Scriptable_DamageCause>(source.validDamageCause);
					health.validAttackers = target::Scriptable_Attackers_All;
					health.validAttackerTeams = target::Scriptable_Team_Filter_All;
					health.minimumDamage = source.minimumDamage;
					health.damagePropagationToParent = source.damagePropagationToParent;
					health.damagePropagationToChild = source.damagePropagationToChild;
					health.damagePropagationFromParent = source.damagePropagationFromParent;
					health.damagePropagationFromChild = source.damagePropagationFromChild;
					health.script_id = source.script_id;
					health.scrScript_id = static_cast<target::scr_string_t>(source.scrScript_id);
					health.localizeSplashDamage = source.localizeSplashDamage;
				}
				else
				{
					converted.type = target::Scriptable_StateType_Simple;
					converted.data.simple.base = &converted.base;
				}
			}

			return result;
		}

		target::ScriptableDamageTagOverride* convert_damage_tag_overrides(const ScriptableDamageTagOverride* overrides, const unsigned int count,
			utils::memory::allocator& allocator)
		{
			if (!count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ScriptableDamageTagOverride>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i].tag = overrides[i].tag;
				result[i].scrTag = static_cast<target::scr_string_t>(overrides[i].scrTag);
			}

			return result;
		}

		target::ScriptablePartDef* convert_parts(const ScriptablePartDef* parts, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ScriptablePartDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& part = parts[i];
				auto& converted = result[i];
				converted.name = part.name;
				converted.scrName = static_cast<target::scr_string_t>(part.scrName);
				converted.flags = convert_flags(part.flags);
				converted.flatId = part.flatId;
				converted.serverInstanceFlatId = part.serverInstanceFlatId;
				converted.serverControlledFlatId = part.serverControlledFlatId;
				converted.tagName = part.tagName;
				converted.scrTagName = static_cast<target::scr_string_t>(part.scrTagName);
				converted.numStates = part.numStates;
				converted.states = convert_states(part.states, part.numStates, part.flatId, allocator);
				converted.numChildParts = part.numChildParts;
				converted.childParts = convert_parts(part.childParts, part.numChildParts, allocator);
				converted.numDamageTagOverrides = part.numDamageTagOverrides;
				converted.damageTagOverrides = convert_damage_tag_overrides(part.damageTagOverrides, part.numDamageTagOverrides, allocator);
				converted.eventStreamBufferOffsetServer = part.eventStreamBufferOffsetServer;
				converted.eventStreamBufferOffsetClient = part.eventStreamBufferOffsetClient;
			}

			return result;
		}

		target::ScriptableDef* convert(const ScriptableDef* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::ScriptableDef>();
			result->name = asset->name;
			result->flags = convert_flags(asset->flags) | 0x400000; // TODO: stock def bit
			result->numParts = asset->numParts;
			result->parts = convert_parts(asset->parts, asset->numParts, allocator);
			result->maxNumDynEntsRequired = asset->maxNumDynEntsRequired;
			result->partCount = asset->partCount;
			result->serverInstancedPartCount = asset->serverInstancedPartCount;
			result->serverControlledPartCount = asset->serverControlledPartCount;
			result->maxNumDynEntPartsBase = asset->maxNumDynEntPartsBase;
			result->maxNumDynEntPartsForSpawning = asset->maxNumDynEntPartsForSpawning;
			result->eventStreamSizeRequiredServer = asset->eventStreamSizeRequiredServer;
			result->eventStreamSizeRequiredClient = asset->eventStreamSize; // TODO: inferred from stock
			result->ffMemCost = asset->ffMemCost;
			result->animationTreeName = static_cast<target::scr_string_t>(asset->animationTreeName);
			result->networkLODRangeOverrideDistance = 8000.0f; // TODO: stock def value

			result->numXModels = asset->numXModels;
			if (asset->numXModels)
			{
				result->models = allocator.allocate_array<target::XModel*>(asset->numXModels);
				for (auto i = 0u; i < asset->numXModels; i++)
				{
					result->models[i] = convert_model(asset->models[i], allocator);
				}
			}

			return result;
		}
	}

	void dump(ScriptableDef* asset)
	{
		if (!asset)
		{
			return;
		}

		if (!is_supported(*asset))
		{
			ZONETOOL_WARNING("Scriptable \"%s\" has states or events that are not converted", asset->name);
			return;
		}

		if (!mark_dumped(ASSET_TYPE_SCRIPTABLE, asset->name))
		{
			return;
		}

		utils::memory::allocator allocator;
		zonetool::iw8::scriptable_def::dump(convert(asset, allocator));
		add_csv_row("scriptable", asset->name);
	}

	ScriptableDef* dump_used(const ScriptableDef* asset)
	{
		if (!asset)
		{
			return nullptr;
		}

		const auto loaded = static_cast<ScriptableDef*>(db_find_asset(ASSET_TYPE_SCRIPTABLE, asset->name));
		if (!loaded || !is_supported(*loaded))
		{
			return nullptr;
		}

		dump(loaded);
		return loaded;
	}
}
