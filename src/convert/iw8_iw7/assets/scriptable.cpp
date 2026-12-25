#include <std_include.hpp>

#include "../converter.hpp"
#include "scriptable.hpp"

#include "mapents.hpp"
#include "vfx.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <iw7/assets/scriptabledef.hpp>

namespace zonetool::iw8::converter::iw7::scriptable
{
	namespace
	{
		namespace target = zonetool::iw7;

		std::set<std::string> animations;

		std::string get_tree_name(const std::string& map)
		{
			return map + "_scriptables";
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
				ZONETOOL_WARNING("Scriptable team filter %d has no IW7 value", static_cast<int>(filter));
				return target::Scriptable_Team_Filter_Bad;
			}
		}

		std::optional<target::Scriptable_EventType> convert_event_type(const Scriptable_EventType type)
		{
			switch (type)
			{
			case Scriptable_EventType_StateChange:
				return target::Scriptable_EventType_StateChange;
			case Scriptable_EventType_Wait:
				return target::Scriptable_EventType_Wait;
			case Scriptable_EventType_Random:
				return target::Scriptable_EventType_Random;
			case Scriptable_EventType_Script:
				return target::Scriptable_EventType_Script;
			case Scriptable_EventType_Model:
				return target::Scriptable_EventType_Model;
			case Scriptable_EventType_Collision:
				return target::Scriptable_EventType_Collision;
			case Scriptable_EventType_Animation:
				return target::Scriptable_EventType_Animation;
			case Scriptable_EventType_HideShowBone:
				return target::Scriptable_EventType_HideShowBone;
			case Scriptable_EventType_NoteTrack:
				return target::Scriptable_EventType_NoteTrack;
			case Scriptable_EventType_SpawnDynent:
				return target::Scriptable_EventType_SpawnDynent;
			case Scriptable_EventType_PFX:
				return target::Scriptable_EventType_PFX;
			case Scriptable_EventType_Sound:
				return target::Scriptable_EventType_Sound;
			case Scriptable_EventType_Explosion:
				return target::Scriptable_EventType_Explosion;
			case Scriptable_EventType_Sun:
				return target::Scriptable_EventType_Sun;
			case Scriptable_EventType_Screenshake:
				return target::Scriptable_EventType_Screenshake;
			case Scriptable_EventType_ClientViewSelector:
				return target::Scriptable_EventType_ClientViewSelector;
			case Scriptable_EventType_TeamSelector:
				return target::Scriptable_EventType_TeamSelector;
			case Scriptable_EventType_AddModel:
				return target::Scriptable_EventType_AddModel;
			case Scriptable_EventType_ApplyForce:
				return target::Scriptable_EventType_ApplyForce;
			default:
				return std::nullopt; // TODO: rumble, lights, chunk dynents, part damage, mayhem, viewmodel events
			}
		}

		template <typename Callback>
		void for_each_child_list(const ScriptableEventDef& event, const Callback& callback)
		{
			switch (event.type)
			{
			case Scriptable_EventType_Random:
				callback(event.data.random.eventsA, event.data.random.eventACount);
				callback(event.data.random.eventsB, event.data.random.eventBCount);
				break;
			case Scriptable_EventType_Animation:
				callback(event.data.animation.eventsAtEnd, event.data.animation.eventAtEndCount);
				break;
			case Scriptable_EventType_NoteTrack:
				for (auto i = 0u; i < event.data.noteTrack.noteTrackCount; i++)
				{
					callback(event.data.noteTrack.noteTracks[i].events, event.data.noteTrack.noteTracks[i].numEvents);
				}
				break;
			case Scriptable_EventType_ClientViewSelector:
				callback(event.data.clientViewSelector.events1p, event.data.clientViewSelector.event1pCount);
				callback(event.data.clientViewSelector.events3p, event.data.clientViewSelector.event3pCount);
				break;
			case Scriptable_EventType_TeamSelector:
				callback(event.data.teamSelector.eventsPass, event.data.teamSelector.eventPassCount);
				callback(event.data.teamSelector.eventsFail, event.data.teamSelector.eventFailCount);
				break;
			default:
				break;
			}
		}

		template <typename Callback>
		void for_each_event(const ScriptableEventDef* events, const unsigned int count, const Callback& callback)
		{
			for (auto i = 0u; events && i < count; i++)
			{
				callback(events[i]);
				for_each_child_list(events[i], [&](const ScriptableEventDef* children, const unsigned int child_count)
				{
					for_each_event(children, child_count, callback);
				});
			}
		}

		template <typename Callback>
		void for_each_state(const ScriptablePartDef* parts, const unsigned int count, const Callback& callback)
		{
			for (auto i = 0u; parts && i < count; i++)
			{
				for (auto j = 0u; j < parts[i].numStates; j++)
				{
					callback(parts[i], parts[i].states[j]);
				}

				for_each_state(parts[i].childParts, parts[i].numChildParts, callback);
			}
		}

		const char* find_unsupported(const ScriptableDef* asset)
		{
			const char* reason = nullptr;
			for_each_state(asset->parts, asset->numParts, [&](const ScriptablePartDef& part, const ScriptableStateDef& state)
			{
				if (state.type == Scriptable_StateType_Usable)
				{
					reason = "a usable state";
				}

				for_each_event(state.base.events, state.base.numEvents, [&](const ScriptableEventDef& event)
				{
					if (event.type == Scriptable_EventType_StateChange && event.data.stateChange.partReference.flatId != part.flatId)
					{
						reason = "a state change of another part"; // TODO: IW7 part reference types 2 and 3
					}
				});
			});

			return asset->numParts ? reason : "no parts";
		}

		const ScriptableDef* find_loaded(const ScriptableDef* asset)
		{
			const auto loaded = asset ? static_cast<const ScriptableDef*>(db_find_asset(ASSET_TYPE_SCRIPTABLE, asset->name)) : nullptr;
			return loaded ? loaded : asset;
		}

		target::scr_string_t convert_string(const scr_string_t string)
		{
			return static_cast<target::scr_string_t>(string);
		}

		class def_converter
		{
		public:
			def_converter(const ScriptableDef* asset, utils::memory::allocator& allocator)
				: asset_(asset), allocator_(allocator)
			{
			}

			target::ScriptableDef* convert()
			{
				const auto result = this->allocator_.allocate<target::ScriptableDef>();
				result->name = this->asset_->name;
				result->flags = this->asset_->flags & 0x3FF;
				result->numParts = this->asset_->numParts;
				result->parts = this->convert_parts(this->asset_->parts, this->asset_->numParts);
				result->maxNumDynEntsRequired = this->asset_->maxNumDynEntsRequired;
				result->partCount = this->asset_->partCount;
				result->serverInstancedPartCount = this->asset_->serverInstancedPartCount;
				result->serverControlledPartCount = this->asset_->serverControlledPartCount;
				result->maxNumDynEntPartsBase = this->asset_->maxNumDynEntPartsBase;
				result->maxNumDynEntPartsForSpawning = this->asset_->maxNumDynEntPartsForSpawning;
				result->eventStreamSizeRequiredServer = this->asset_->eventStreamSizeRequiredServer;
				result->eventStreamSize = this->asset_->eventStreamSizeRequiredClient;
				result->ffMemCost = this->asset_->ffMemCost;
				if (this->asset_->animationTreeName)
				{
					result->animationTreeName = static_cast<target::scr_string_t>(SL_GetString(get_tree_name(filesystem::get_fastfile()).data()));
				}

				result->numXModels = this->asset_->numXModels;
				result->models = this->allocator_.allocate_array<target::XModel*>(this->asset_->numXModels);
				for (auto i = 0u; i < this->asset_->numXModels; i++)
				{
					result->models[i] = this->convert_model(this->asset_->models[i]);
				}

				return result;
			}

		private:
			const ScriptableDef* asset_;
			utils::memory::allocator& allocator_;

			template <typename T>
			T* make_reference(const char* name)
			{
				const auto result = this->allocator_.allocate<T>();
				result->name = name;
				return result;
			}

			target::XModel* convert_model(const XModel* model)
			{
				if (!model)
				{
					return nullptr;
				}

				auto loaded = static_cast<XModel*>(db_find_asset(ASSET_TYPE_XMODEL, model->name));
				if (!loaded || !loaded->numsurfs)
				{
					loaded = find_transient_model(model->name);
				}

				if (loaded)
				{
					xmodel::dump(loaded);
				}
				else
				{
					ZONETOOL_WARNING("Model \"%s\" of scriptable \"%s\" is not loaded", model->name, this->asset_->name);
				}

				return this->make_reference<target::XModel>(model->name);
			}

			target::scr_string_t* convert_strings(const scr_string_t* strings, const unsigned int count)
			{
				const auto result = this->allocator_.allocate_array<target::scr_string_t>(count);
				std::ranges::transform(std::span(strings, count), result, convert_string);
				return result;
			}

			target::FxCombinedDef convert_effect(const FxCombinedDef& effect)
			{
				target::FxCombinedDef result{};
				if (effect.particleSystemDef)
				{
					vfx::dump(const_cast<ParticleSystemDef*>(effect.particleSystemDef));
					result.u.vfx = this->allocator_.manual_allocate<target::ParticleSystemDef>(sizeof(target::ParticleSystemDef));
					result.u.vfx->name = effect.particleSystemDef->name;
					result.type = target::FX_COMBINED_VFX;
				}

				return result;
			}

			void convert_animation(const ScriptableEventAnimationDef& event, target::ScriptableEventAnimationDef& result)
			{
				if (event.animation)
				{
					xanim::dump(static_cast<XAnimParts*>(db_find_asset(ASSET_TYPE_XANIMPARTS, event.animation->name)));
					animations.emplace(event.animation->name);
					result.animation = this->make_reference<target::XAnimParts>(event.animation->name);
				}

				result.stateful = event.stateful;
				result.overrideAnimation = event.overrideAnimation;
				result.pauseOnExit = event.pauseOnExit;
				result.clientOnlyInMP = event.clientOnlyInMP;
				result.startTimeMin = event.startTimeMin;
				result.startTimeMax = event.startTimeMax;
				result.startTimeNormalized = event.startTimeNormalized;
				result.playbackRateMin = event.playbackRateMin;
				result.playbackRateMax = event.playbackRateMax;
				result.blendTime = event.blendTime;
				result.eventStreamBufferOffsetClient = event.eventStreamBufferOffsetClient;
				result.eventStreamBufferOffsetServer = event.eventStreamBufferOffsetServer;
				this->convert_events(event.eventsAtEnd, event.eventAtEndCount, result.eventsAtEnd, result.eventAtEndCount);
			}

			void convert_note_tracks(const ScriptableEventNoteTrackDef& event, target::ScriptableEventNoteTrackDef& result)
			{
				result.noteTrackCount = event.noteTrackCount;
				result.noteTracks = this->allocator_.allocate_array<target::ScriptableNoteTrackDef>(event.noteTrackCount);
				for (auto i = 0u; i < event.noteTrackCount; i++)
				{
					const auto& track = event.noteTracks[i];
					auto& converted = result.noteTracks[i];
					converted.flags = track.flags & 0x3FF;
					converted.noteTrackName = track.noteTrackName;
					converted.scrNoteTrackName = convert_string(track.scrNoteTrackName);
					this->convert_events(track.events, track.numEvents, converted.events, converted.numEvents);
				}
			}

			void convert_spawn_dynent(const ScriptableEventSpawnDynentDef& event, target::ScriptableEventSpawnDynentDef& result)
			{
				result.stateful = event.stateful;
				result.model = this->convert_model(event.model);
				result.tagName = event.tagName;
				result.scrTagName = convert_string(event.scrTagName);
				result.allowCauseVelocity = event.allowCauseVelocity;
				result.allowNearestVehicleVelocity = event.allowNearestVehicleVelocity;
				result.worldSpaceLinVel = event.worldSpaceLinVel;
				result.worldSpaceAngVel = event.worldSpaceAngVel;
				result.randomRangeLinVel = event.randomRangeLinVel;
				result.randomRangeAngVel = event.randomRangeAngVel;
				std::ranges::copy(event.launchLinVel, result.launchLinVel);
				std::ranges::copy(event.launchAngVel, result.launchAngVel);
				result.eventStreamBufferOffsetClient = event.eventStreamBufferOffsetClient;
				result.allowMissingTag = event.allowMissingTag;
				result.useRootOnMissingTag = event.useRootOnMissingTag;
			}

			void convert_particle_effect(const ScriptableEventPFXDef& event, target::ScriptableEventPFXDef& result)
			{
				result.stateful = event.stateful;
				result.scrTagNames = this->convert_strings(event.scrTagNames, event.scrTagCount);
				result.scrTagCount = event.scrTagCount;
				result.scrEndTagNames = this->convert_strings(event.scrEndTagNames, event.scrEndTagCount);
				result.scrEndTagCount = event.scrEndTagCount;
				result.useTagAngles = event.useTagAngles;
				result.effectAlias = event.effectAlias;
				result.effectDef = this->convert_effect(event.effectDef);
				result.loopRate = event.loopRate;
				result.oneshotLooping = event.oneshotLooping;
				result.eventStreamBufferOffsetClient = event.eventStreamBufferOffsetClient;
				result.allowMissingTag = event.allowMissingTag;
				result.useRootOnMissingTag = event.useRootOnMissingTag;
				result.isViewmodel = event.isViewmodel;
				result.killOnExit = event.killOnExit;
				result.useDynamicScriptedBeamLength = event.useDynamicScriptedBeamLength;
				result.beamBoneAxis = event.beamBoneAxis;
				result.beamLength = event.beamLength;
			}

			void convert_sound(const ScriptableEventSoundDef& event, target::ScriptableEventSoundDef& result)
			{
				result.stateful = event.stateful;
				result.tagName = event.tagName;
				result.scrTagName = convert_string(event.scrTagName);
				result.soundAlias = event.soundAlias;
				result.soundAliasCache = event.soundAlias;
			}

			void convert_sun(const ScriptableEventSunDef& event, target::ScriptableEventSunDef& result)
			{
				result.useIntensity = event.useIntensity;
				result.intensityOverrideMin = event.intensityOverrideMin;
				result.intensityOverrideMax = event.intensityOverrideMax;
				result.useColor = event.useColor;
				std::ranges::copy(event.colorLinearSrgb, result.colorLinearSrgb);
				result.useStateTransitionTime = event.useStateTransitionTime;
				result.transitionMin = event.transitionMin;
				result.transitionMax = event.transitionMax;
				result.pitchMin = event.pitchMin;
				result.pitchMax = event.pitchMax;
				result.headingMin = event.headingMin;
				result.headingMax = event.headingMax;
				result.useDirection = event.useDirection;
			}

			void convert_screenshake(const ScriptableEventScreenshakeDef& event, target::ScriptableEventScreenshakeDef& result)
			{
				result.stateful = event.stateful;
				result.isEarthquake = event.isEarthquake;
				result.isScreenShake = event.isScreenShake;
				result.tagName = event.tagName;
				result.scrTagName = convert_string(event.scrTagName);
				result.duration = event.duration;
				result.durationFadeUp = event.durationFadeUp;
				result.durationFadeDown = event.durationFadeDown;
				result.radius = event.radius;
				result.scaleEarthquake = event.scaleEarthquake;
				result.scalePitch = event.scalePitch;
				result.scaleYaw = event.scaleYaw;
				result.scaleRoll = event.scaleRoll;
				result.frequencyPitch = event.frequencyPitch;
				result.frequencyYaw = event.frequencyYaw;
				result.frequencyRoll = event.frequencyRoll;
				result.allowMissingTag = event.allowMissingTag;
				result.useRootOnMissingTag = event.useRootOnMissingTag;
			}

			void convert_event(const ScriptableEventDef& event, const target::Scriptable_EventType type, target::ScriptableEventDef& result)
			{
				result.base.name = event.base.name;
				result.base.flags = event.base.flags & 0x3FF;
				result.type = type;
				result.data.anonymous.base = &result.base;

				switch (event.type)
				{
				case Scriptable_EventType_StateChange:
				{
					auto& state_change = result.data.stateChange;
					state_change.partReference.type = target::type_1453E1C00;
					state_change.partReference.u.__1.base = &state_change.partReference.base;
					state_change.stateIdx = event.data.stateChange.stateIdx;
					break;
				}
				case Scriptable_EventType_Wait:
					result.data.wait.delayMin = event.data.wait.delayMin;
					result.data.wait.delayMax = event.data.wait.delayMax;
					result.data.wait.eventStreamBufferOffsetServer = event.data.wait.eventStreamBufferOffsetServer;
					result.data.wait.eventStreamBufferOffsetClient = event.data.wait.eventStreamBufferOffsetClient;
					break;
				case Scriptable_EventType_Random:
					result.data.random.threshold = event.data.random.threshold;
					result.data.random.eventStreamBufferOffsetServer = event.data.random.eventStreamBufferOffsetServer;
					result.data.random.eventStreamBufferOffsetClient = event.data.random.eventStreamBufferOffsetClient;
					this->convert_events(event.data.random.eventsA, event.data.random.eventACount, result.data.random.eventsA, result.data.random.eventACount);
					this->convert_events(event.data.random.eventsB, event.data.random.eventBCount, result.data.random.eventsB, result.data.random.eventBCount);
					break;
				case Scriptable_EventType_Script:
					result.data.script.notification = event.data.script.notification;
					result.data.script.scrNotification = convert_string(event.data.script.scrNotification);
					result.data.script.param = event.data.script.param;
					break;
				case Scriptable_EventType_Model:
					result.data.model.model = this->convert_model(
						event.data.model.dataType == SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL ? nullptr : event.data.model.data.model);
					result.data.model.neverMoves = event.data.model.neverMoves;
					result.data.model.dynamicSimulation = event.data.model.dynamicSimulation;
					result.data.model.activatePhysics = event.data.model.activatePhysics;
					break;
				case Scriptable_EventType_Collision:
					result.data.collision.collmapName = event.data.collision.collmapName;
					result.data.collision.aiObstacle = event.data.collision.aiObstacle;
					result.data.collision.clipmapCModelIndex = event.data.collision.clipmapCModelIndex;
					result.data.collision.neverMoves = event.data.collision.neverMoves;
					result.data.collision.canPush = event.data.collision.canPush;
					result.data.collision.canTouch = event.data.collision.canTouch;
					result.data.collision.destroyOnExit = event.data.collision.destroyOnExit;
					break;
				case Scriptable_EventType_Animation:
					this->convert_animation(event.data.animation, result.data.animation);
					break;
				case Scriptable_EventType_HideShowBone:
					result.data.hideShowBone.tagName = event.data.hideShowBone.tagName;
					result.data.hideShowBone.scrTagName = convert_string(event.data.hideShowBone.scrTagName);
					result.data.hideShowBone.hide = event.data.hideShowBone.hide;
					result.data.hideShowBone.allowMissingTag = event.data.hideShowBone.allowMissingTag;
					result.data.hideShowBone.hideShowChildren = event.data.hideShowBone.hideShowChildren;
					break;
				case Scriptable_EventType_NoteTrack:
					this->convert_note_tracks(event.data.noteTrack, result.data.noteTrack);
					break;
				case Scriptable_EventType_SpawnDynent:
					this->convert_spawn_dynent(event.data.spawnDynent, result.data.spawnDynent);
					break;
				case Scriptable_EventType_PFX:
					this->convert_particle_effect(event.data.particleFX, result.data.particleFX);
					break;
				case Scriptable_EventType_Sound:
					this->convert_sound(event.data.sound, result.data.sound);
					break;
				case Scriptable_EventType_Explosion:
					result.data.explosion.tagName = event.data.explosion.tagName;
					result.data.explosion.scrTagName = convert_string(event.data.explosion.scrTagName);
					result.data.explosion.radius = event.data.explosion.radius;
					result.data.explosion.dmgOuter = event.data.explosion.dmgOuter;
					result.data.explosion.dmgInner = event.data.explosion.dmgInner;
					result.data.explosion.stateful = event.data.explosion.stateful;
					result.data.explosion.allowMissingTag = event.data.explosion.allowMissingTag;
					result.data.explosion.useRootOnMissingTag = event.data.explosion.useRootOnMissingTag;
					break;
				case Scriptable_EventType_Sun:
					this->convert_sun(event.data.sun, result.data.sun);
					break;
				case Scriptable_EventType_Screenshake:
					this->convert_screenshake(event.data.screenshake, result.data.screenshake);
					break;
				case Scriptable_EventType_ClientViewSelector:
				{
					const auto& source = event.data.clientViewSelector;
					auto& converted = result.data.clientViewSelector;
					this->convert_events(source.events1p, source.event1pCount, converted.events1p, converted.event1pCount);
					this->convert_events(source.events3p, source.event3pCount, converted.events3p, converted.event3pCount);
					converted.eventStreamBufferOffsetClient = source.eventStreamBufferOffsetClient;
					break;
				}
				case Scriptable_EventType_TeamSelector:
				{
					const auto& source = event.data.teamSelector;
					auto& converted = result.data.teamSelector;
					converted.teamFilter = convert_team_filter(source.teamFilter);
					converted.testLocalPlayer = source.testLocalPlayer;
					this->convert_events(source.eventsPass, source.eventPassCount, converted.eventsPass, converted.eventPassCount);
					this->convert_events(source.eventsFail, source.eventFailCount, converted.eventsFail, converted.eventFailCount);
					converted.eventStreamBufferOffsetClient = source.eventStreamBufferOffsetClient;
					converted.eventStreamBufferOffsetServer = source.eventStreamBufferOffsetServer;
					break;
				}
				case Scriptable_EventType_AddModel:
					result.data.addModel.tagName = event.data.addModel.tagName;
					result.data.addModel.scrTagName = convert_string(event.data.addModel.scrTagName);
					result.data.addModel.model = this->convert_model(event.data.addModel.model);
					break;
				case Scriptable_EventType_ApplyForce:
					std::ranges::copy(event.data.applyForce.forcePos, result.data.applyForce.forcePos);
					std::ranges::copy(event.data.applyForce.forceVector, result.data.applyForce.forceVector);
					break;
				default:
					break;
				}
			}

			void convert_events(const ScriptableEventDef* events, const unsigned int count, target::ScriptableEventDef*& result, unsigned int& result_count)
			{
				result = this->allocator_.allocate_array<target::ScriptableEventDef>(count);
				result_count = 0;
				for (auto i = 0u; i < count; i++)
				{
					if (const auto type = convert_event_type(events[i].type))
					{
						this->convert_event(events[i], *type, result[result_count++]);
					}
					else
					{
						ZONETOOL_WARNING("Scriptable \"%s\": event type 0x%X has no IW7 conversion", this->asset_->name, events[i].type);
					}
				}
			}

			void convert_health(const ScriptableStateHealthDef& health, target::ScriptableStateHealthDef& result)
			{
				result.health = health.health;
				result.validDamageCause = health.validDamageCause <= Scriptable_DamageCause_None ? health.validDamageCause : Scriptable_DamageCause_All;
				result.minimumDamage = health.minimumDamage;
				result.damagePropagationToParent = health.damagePropagationToParent;
				result.damagePropagationToChild = health.damagePropagationToChild;
				result.damagePropagationFromParent = health.damagePropagationFromParent;
				result.damagePropagationFromChild = health.damagePropagationFromChild;
				result.script_id = health.script_id;
				result.scrScript_id = convert_string(health.scrScript_id);
				result.localizeSplashDamage = health.localizeSplashDamage;
			}

			target::ScriptableStateDef* convert_states(const ScriptablePartDef& part)
			{
				const auto result = this->allocator_.allocate_array<target::ScriptableStateDef>(part.numStates);
				for (auto i = 0u; i < part.numStates; i++)
				{
					const auto& state = part.states[i];
					auto& converted = result[i];
					converted.base.name = state.base.name;
					converted.base.flags = state.base.flags & 0x3FF;
					this->convert_events(state.base.events, state.base.numEvents, converted.base.events, converted.base.numEvents);
					converted.data.simple.base = &converted.base;

					switch (state.type)
					{
					case Scriptable_StateType_Health:
						converted.type = target::Scriptable_StateType_Health;
						this->convert_health(state.data.health, converted.data.health);
						break;
					case Scriptable_StateType_Scripted:
						converted.type = target::Scriptable_StateType_Scripted;
						converted.data.scripted.script_id = state.data.scripted.script_id;
						converted.data.scripted.scrScript_id = convert_string(state.data.scripted.scrScript_id);
						break;
					default:
						converted.type = target::Scriptable_StateType_Simple;
						break;
					}
				}

				return result;
			}

			target::ScriptablePartDef* convert_parts(const ScriptablePartDef* parts, const unsigned int count)
			{
				if (!count)
				{
					return nullptr;
				}

				const auto result = this->allocator_.allocate_array<target::ScriptablePartDef>(count);
				for (auto i = 0u; i < count; i++)
				{
					const auto& part = parts[i];
					auto& converted = result[i];
					converted.name = part.name;
					converted.scrName = convert_string(part.scrName);
					converted.flags = part.flags & 0x3FF;
					converted.flatId = part.flatId;
					converted.serverInstanceFlatId = part.serverInstanceFlatId;
					converted.serverControlledFlatId = part.serverControlledFlatId;
					converted.tagName = part.tagName;
					converted.scrTagName = convert_string(part.scrTagName);
					converted.numStates = part.numStates;
					converted.states = this->convert_states(part);
					converted.numChildParts = part.numChildParts;
					converted.childParts = this->convert_parts(part.childParts, part.numChildParts);
					converted.numDamageTagOverrides = part.numDamageTagOverrides;
					converted.damageTagOverrides = this->allocator_.allocate_array<target::ScriptableDamageTagOverride>(part.numDamageTagOverrides);
					for (auto j = 0u; j < part.numDamageTagOverrides; j++)
					{
						converted.damageTagOverrides[j].tag = part.damageTagOverrides[j].tag;
						converted.damageTagOverrides[j].scrTag = convert_string(part.damageTagOverrides[j].scrTag);
					}

					converted.eventStreamBufferOffsetServer = part.eventStreamBufferOffsetServer;
					converted.eventStreamSize = part.eventStreamBufferOffsetClient;
				}

				return result;
			}
		};
	}

	const ScriptableDef* find_supported(const ScriptableDef* asset)
	{
		const auto loaded = find_loaded(asset);
		return loaded && !find_unsupported(loaded) ? loaded : nullptr;
	}

	std::unordered_set<std::string> find_sound_aliases()
	{
		std::unordered_set<std::string> names;
		db_enum_assets(ASSET_TYPE_MAP_ENTS, [&](void* header)
		{
			const auto& scriptables = static_cast<const MapEnts*>(header)->scriptableMapEnts;
			for (auto i = 0u; i < scriptables.mapInstanceCount; i++)
			{
				const auto def = find_supported(scriptables.mapInstances[i].initialDef);
				if (!def)
				{
					continue;
				}

				for_each_state(def->parts, def->numParts, [&](const ScriptablePartDef&, const ScriptableStateDef& state)
				{
					for_each_event(state.base.events, state.base.numEvents, [&](const ScriptableEventDef& event)
					{
						if (event.type == Scriptable_EventType_Sound && event.data.sound.soundAlias)
						{
							names.emplace(event.data.sound.soundAlias);
						}
					});
				});
			}
		});

		return names;
	}

	target::ScriptableDef* dump(const ScriptableDef* asset, utils::memory::allocator& allocator)
	{
		asset = find_loaded(asset);
		if (!asset)
		{
			return nullptr;
		}

		if (const auto reason = find_unsupported(asset))
		{
			ZONETOOL_WARNING("Scriptable \"%s\" is not converted: it has %s", asset->name, reason);
			return nullptr;
		}

		const auto result = def_converter(asset, allocator).convert();
		if (mark_dumped(ASSET_TYPE_SCRIPTABLE, asset->name))
		{
			target::scriptable_def::dump(result);
			add_csv_row("scriptable", asset->name);
		}

		return result;
	}

	void dump_animation_tree(const std::string& map)
	{
		if (animations.empty())
		{
			return;
		}

		std::string tree;
		for (const auto& animation : animations)
		{
			tree += (tree.empty() ? "" : "\r\n") + animation;
		}

		const auto name = std::format("animtrees/{}.atr", get_tree_name(map));
		target::RawFile rawfile{};
		rawfile.name = name.data();
		rawfile.len = static_cast<int>(tree.size());
		rawfile.buffer = tree.data();
		target::rawfile::dump(&rawfile);
		add_csv_row("rawfile", name);
		animations.clear();
	}
}
