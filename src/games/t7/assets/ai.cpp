#include <std_include.hpp>
#include "ai.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_models(auto& reader, XModel** models, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, models[i]);
			}
		}

		void read_destructible_stage(auto& reader, DestructibleStage& stage)
		{
			reader.read_script_string(stage.unknown0);
			reader.read_script_strings(stage.unknown4, 4);
			reader.read_asset(ASSET_TYPE_FX, stage.fx20);
			reader.read_script_string(stage.unknown28);
			reader.read_script_string(stage.unknown2C);
			reader.read_asset(ASSET_TYPE_FX, stage.fx30);
			reader.read_script_string(stage.unknown38);
			reader.read_string(stage.string40);
			reader.read_string(stage.string48);
			reader.read_string(stage.string50);
			read_models(reader, stage.models, 3);
			reader.read_asset(ASSET_TYPE_PHYSPRESET, stage.physPreset);
		}

		void read_model_pair(auto& reader, CharacterModelPair& pair)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, pair.model);
			reader.read_asset(ASSET_TYPE_XMODELALIAS, pair.alias);
		}

		void read_anim_state(auto& reader, AnimState& state)
		{
			reader.read_script_string(state.name);
			reader.read_script_string(state.unknown4);
			reader.read_script_strings(state.unknown14, 7);
			reader.read_array(state.values, 3, state.valueCount);
		}

		void read_behavior_state(auto& reader, BehaviorState& state)
		{
			reader.read_script_strings(state.unknown0, 7);
			if (const auto events = reader.read_array(state.events, 3, state.eventCount))
			{
				for (auto i = 0u; i < state.eventCount; i++)
				{
					reader.read_script_string(events[i].unknown4);
				}
			}
		}

		void read_cosmetic_model(auto& reader, CosmeticVariantModel& model)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, model.model);
			reader.read_asset(ASSET_TYPE_XMODEL, model.modelAds);
			reader.read_string(model.tag);
		}

		void read_nav_data(auto& reader, HavokBlob& data)
		{
			reader.read_array(data.data, 31, data.size);
		}

		void read_attachment_unique_cosmetic(auto& reader, AttachmentUniqueCosmetic& cosmetic)
		{
			reader.read_asset(ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT, cosmetic.cosmeticVariant);
			for (auto& model : cosmetic.viewModels)
			{
				read_cosmetic_model(reader, model);
			}
			for (auto& model : cosmetic.worldModels)
			{
				read_cosmetic_model(reader, model);
			}
			reader.read_string(cosmetic.stringD0);
			reader.read_string(cosmetic.stringD8);
			reader.read_string(cosmetic.stringE0);
			reader.read_asset(ASSET_TYPE_IMAGE, cosmetic.imageE8);
		}

		void read_weapon_def(auto& reader, WeaponDef* asset)
		{
			reader.read_string(asset->szOverlayName);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->gunModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->viewDamagedModel1);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->viewDamagedModel2);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->viewDamagedModel3);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->frontendModel);
			reader.read_script_string(asset->viewmodelTag);
			reader.read_script_string(asset->persistentViewModelTag1);
			reader.read_script_string(asset->persistentWorldModelTag1);
			reader.read_script_string(asset->stowedModelTag);
			reader.read_script_string(asset->worldModelTagRight);
			reader.read_script_string(asset->worldModelTagLeft);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->handModel);
			reader.read_string(asset->modeName);
			reader.read_asset_array(ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT, asset->attachmentCosmeticVariants, 44);
			reader.read_asset(ASSET_TYPE_XCAM, asset->cacWeaponXCam);
			reader.read_asset(ASSET_TYPE_XCAM, asset->cacAttachmentsXCam);
			reader.read_asset(ASSET_TYPE_XCAM, asset->weaponIconXCam);
			reader.read_string(asset->parentWeaponName);
			reader.read_asset(ASSET_TYPE_FX, asset->viewFlashEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->worldFlashEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->barrelCooldownEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->viewPersistentEffect1);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->viewPersistentEffectSet);
			reader.read_asset(ASSET_TYPE_FX, asset->worldPersistentEffect1);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->worldPersistentEffectSet);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->enemyDeathFxSet);
			reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->sharedWeaponSounds);
			reader.read_string(asset->projectileSound);
			reader.read_string(asset->projectileFireSound);
			reader.read_string(asset->pullbackSound);
			reader.read_string(asset->pullbackSoundPlayer);
			reader.read_string(asset->fireSound);
			reader.read_string(asset->fireSoundPlayer);
			reader.read_string(asset->fireBurstSound);
			reader.read_string(asset->fireBurstSoundPlayer);
			reader.read_string(asset->suppressedRapidFireBurstSound);
			reader.read_string(asset->suppressedRapidFireBurstSoundPlayer);
			reader.read_string(asset->loopFireSound);
			reader.read_string(asset->loopFireSoundPlayer);
			reader.read_string(asset->loopFireSoundLeft);
			reader.read_string(asset->loopFireSoundPlayerLeft);
			reader.read_string(asset->loopFireEndSound);
			reader.read_string(asset->loopFireEndSoundPlayer);
			reader.read_string(asset->suppressedRapidLoopFireSound);
			reader.read_string(asset->suppressedRapidLoopFireSoundPlayer);
			reader.read_string(asset->startFireSound);
			reader.read_string(asset->stopFireSound);
			reader.read_string(asset->killcamStartFireSound);
			reader.read_string(asset->startFireSoundPlayer);
			reader.read_string(asset->stopFireSoundPlayer);
			reader.read_string(asset->killcamStartFireSoundPlayer);
			reader.read_string(asset->lastShotSound);
			reader.read_string(asset->lastShotSoundPlayer);
			reader.read_string(asset->emptyFireSound);
			reader.read_string(asset->emptyFireSoundPlayer);
			reader.read_string(asset->crackSound);
			reader.read_string(asset->whizbySound);
			reader.read_string(asset->holdFireSound);
			reader.read_string(asset->holdFireSoundPlayer);
			reader.read_string(asset->chargeShotMaxSound);
			reader.read_string(asset->chargeShotMaxSoundPlayer);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXFirstPersonOn);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXFirstPersonOnAlt);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXFirstPersonLoop);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXFirstPersonOff);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXThirdPersonOn);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXThirdPersonOnAlt);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXThirdPersonLoop);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFXThirdPersonOff);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->gadgetIconUnavailable);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->gadgetIconAvailable);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->gadgetEnemyTypeIcon);
			reader.read_string(asset->fireDelayStartSound);
			reader.read_string(asset->fireDelayStartSoundPlayer);
			reader.read_string(asset->rechamberSound);
			reader.read_string(asset->rechamberSoundPlayer);
			reader.read_string(asset->reloadSound);
			reader.read_string(asset->reloadSoundPlayer);
			reader.read_string(asset->reloadEmptySound);
			reader.read_string(asset->reloadEmptySoundPlayer);
			reader.read_string(asset->reloadStartSound);
			reader.read_string(asset->reloadStartSoundPlayer);
			reader.read_string(asset->reloadEndSound);
			reader.read_string(asset->reloadEndSoundPlayer);
			reader.read_string(asset->rotateLoopSound);
			reader.read_string(asset->rotateLoopSoundPlayer);
			reader.read_string(asset->rotateStopSound);
			reader.read_string(asset->rotateStopSoundPlayer);
			reader.read_string(asset->deploySound);
			reader.read_string(asset->deploySoundPlayer);
			reader.read_string(asset->finishDeploySound);
			reader.read_string(asset->finishDeploySoundPlayer);
			reader.read_string(asset->breakdownSound);
			reader.read_string(asset->breakdownSoundPlayer);
			reader.read_string(asset->finishBreakdownSound);
			reader.read_string(asset->finishBreakdownSoundPlayer);
			reader.read_string(asset->detonateSound);
			reader.read_string(asset->detonateSoundPlayer);
			reader.read_string(asset->overheatSound);
			reader.read_string(asset->overheatSoundPlayer);
			reader.read_string(asset->adsZoomSound);
			reader.read_string(asset->adsZoomOutSound);
			reader.read_string(asset->shellCasing);
			reader.read_string(asset->shellCasingPlayer);
			reader.read_string(asset->lockOnStartSound);
			reader.read_string(asset->lockOnFinishSound);
			reader.read_string(asset->lockOnLostSound);
			reader.read_string(asset->lockOnNeededFireSound);
			reader.read_string(asset->weaponSwitchCancelSound);
			reader.read_string(asset->standMountedWeapdef);
			reader.read_string(asset->crouchMountedWeapdef);
			reader.read_string(asset->proneMountedWeapdef);
			reader.read_asset(ASSET_TYPE_FX, asset->viewShellEjectEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->worldShellEjectEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->viewLastShotEjectEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->worldLastShotEjectEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->viewFireDelayStartEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->worldFireDelayStartEffect);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->reticleCenter);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->reticleSide);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldDamagedModel1);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldDamagedModel2);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldDamagedModel3);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->stowedModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldClipModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->rocketModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->mountedModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->worldGlowingModel);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->fireTypeIcon);
			reader.read_string(asset->fireTypeString);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->hudIcon);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->ammoCounterIcon);
			reader.read_string(asset->sharedAmmoCapName);
			reader.read_script_string(asset->explosionTag);
			reader.read_string(asset->spinLoopSound);
			reader.read_string(asset->spinLoopSoundPlayer);
			reader.read_string(asset->startSpinSound);
			reader.read_string(asset->startSpinSoundPlayer);
			reader.read_string(asset->stopSpinSound);
			reader.read_string(asset->stopSpinSoundPlayer);
			reader.read_string(asset->reticleWidget);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->reticleSeekingLockOn);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->reticleLockOn);
			reader.read_string(asset->luigiLockOnWidget);
			reader.read_string(asset->lockonSeekerSearchSound);
			reader.read_string(asset->lockonSeekerLockedSound);
			reader.read_string(asset->lockonTargetLockedSound);
			reader.read_string(asset->lockonTargetFiredOnSound);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->reticleGrapple);
			reader.read_script_string(asset->grappleStartTag);
			reader.read_string(asset->stackSound);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->killIcon);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->impactKillIcon);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->indicatorIcon);
			reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->weaponHeadObjective);
			reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->crateObjective);
			reader.read_string(asset->grenadeWeapon);
			reader.read_string(asset->DualWieldWeapon);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->projectileModel);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->projectileModelEnemy);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffectPlayer);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffect2);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffect3);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffect4);
			reader.read_asset(ASSET_TYPE_FX, asset->projExplosionEffect5);
			reader.read_asset(ASSET_TYPE_FX, asset->projDudEffect);
			reader.read_string(asset->projExplosionSound);
			reader.read_string(asset->projExplosionSoundPlayer);
			reader.read_string(asset->projSmokeStartSound);
			reader.read_string(asset->projSmokeLoopSound);
			reader.read_string(asset->projSmokeEndSound);
			reader.read_string(asset->projDudSound);
			reader.read_string(asset->mortarShellSound);
			reader.read_string(asset->tankShellSound);
			reader.read_string(asset->splitWeapon);
			reader.read_stream(asset->parallelBounce, 3, 0xA0);
			reader.read_stream(asset->perpendicularBounce, 3, 0xA0);
			reader.read_asset(ASSET_TYPE_FX, asset->projTrailEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->projIgnitionEffect);
			reader.read_string(asset->projIgnitionSound);
			reader.read_string(asset->projtileRepulsedSound);
			reader.read_string(asset->aiVsAiAccuracyGraph);
			reader.read_stream(asset->accuracyGraphKnots0, 3, 0x8, asset->accuracyGraphKnotCount0);
			reader.read_stream(asset->originalAccuracyGraphKnots0, 3, 0x8, asset->accuracyGraphKnotCount0);
			reader.read_string(asset->aiVsPlayerAccuracyGraph);
			reader.read_stream(asset->accuracyGraphKnots1, 3, 0x8, asset->accuracyGraphKnotCount1);
			reader.read_stream(asset->originalAccuracyGraphKnots1, 3, 0x8, asset->accuracyGraphKnotCount1);
			reader.read_string(asset->useHintString);
			reader.read_string(asset->dropHintString);
			reader.read_string(asset->script);
			reader.read_stream(asset->locationDamageMultipliers, 3, 0x54);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->fireRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->fireDelayRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->meleeImpactRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->reloadRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->explosionRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->holdFireRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->chargeShotMaxLoopRumble);
			reader.read_asset(ASSET_TYPE_TRACER, asset->tracerType);
			reader.read_asset(ASSET_TYPE_TRACER, asset->enemyTracerType);
			reader.read_asset(ASSET_TYPE_TRACER, asset->underwaterTracerType);
			reader.read_asset(ASSET_TYPE_LASER, asset->laserType);
			reader.read_asset(ASSET_TYPE_LASER, asset->laserTypeWorld);
			reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->flameTableFirstPerson);
			reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->flameTableThirdPerson);
			reader.read_asset(ASSET_TYPE_BEAM, asset->flameBeamFirstPerson);
			reader.read_asset(ASSET_TYPE_BEAM, asset->flameBeamThirdPerson);
			reader.read_asset(ASSET_TYPE_BEAM, asset->flameBeamFirstPersonUnderWater);
			reader.read_asset(ASSET_TYPE_BEAM, asset->flameBeamThirdPersonUnderWater);
			reader.read_asset(ASSET_TYPE_FX, asset->tagFx_preparationEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->tagFlash_preparationEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->underwaterExplosionSurfaceFX0);
			reader.read_asset(ASSET_TYPE_FX, asset->underwaterExplosionSurfaceFX1);
			reader.read_asset(ASSET_TYPE_FX, asset->underwaterExplosionSurfaceFX2);
			reader.read_asset(ASSET_TYPE_FX, asset->meleeSwipeEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->meleePowerEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->meleePowerEffectLeft);
			reader.read_asset(ASSET_TYPE_FX, asset->meleeJukeViewEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->meleeJukeWorldEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->meleeImpactEffect);
			reader.read_asset(ASSET_TYPE_FX, asset->meleeImpactNoBloodEffect);
			reader.read_string(asset->throwBackType);
			reader.read_asset(ASSET_TYPE_WEAPON_CAMO, asset->camo);
			reader.read_asset(ASSET_TYPE_FX, asset->movementDirectionFinalImpactEffect);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->normalImpactsFxTable);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->exitImpactsFxTable);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->bounceImpactsFXTable);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->dudImpactsFXTable);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->normalImpactsSoundsTable);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->exitImpactsSoundsTable);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->bounceImpactsSoundsTable);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->dudImpactsSoundsTable);
			reader.read_string(asset->hackerTriggerOriginTag);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->aiTurretAnims);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->playerTurretAnims);
			reader.read_string(asset->spawnInfluencer);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->killcambundle);
		}
	}

	void xmodel_alias::read(auto& reader, XModelAlias* asset)
	{
		reader.read_string(asset->name);
		read_models(reader, asset->models, 50);
	}

	void destructibledef::read(auto& reader, DestructibleDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->model8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->model10);

		if (const auto pieces = reader.read_array(asset->pieces, 7, asset->pieceCount))
		{
			for (auto i = 0u; i < asset->pieceCount; i++)
			{
				auto& piece = pieces[i];
				for (auto& stage : piece.stages)
				{
					read_destructible_stage(reader, stage);
				}

				reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, piece.physConstraints);
				reader.read_string(piece.string378);
				reader.read_asset(ASSET_TYPE_FX, piece.fx380);
				reader.read_string(piece.string388);
				reader.read_script_string(piece.unknown390);
			}
		}
	}

	void character::read(auto& reader, Character* asset)
	{
		reader.read_string(asset->name);
		for (auto& bundle : asset->bundles)
		{
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, bundle);
		}

		read_model_pair(reader, asset->pair60);
		read_model_pair(reader, asset->pair70);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->alias80);
		read_model_pair(reader, asset->pair88);
		read_model_pair(reader, asset->pair98);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelA8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelB0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelB8);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->aliasC0);
		for (auto& pair : asset->pairsC8)
		{
			read_model_pair(reader, pair);
		}

		for (auto& entry : asset->models148)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, entry.model);
		}

		reader.read_string(asset->string258);
		reader.read_string(asset->string260);
	}

	void aimtable::read(auto& reader, AimTable* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->unknown8);
		for (auto& entry : asset->entries)
		{
			reader.read_string(entry.string);
			reader.read_script_string(entry.unknown8);
		}
	}

	void anim_selector_table_set::read(auto& reader, AnimSelectorTableSet* asset)
	{
		reader.read_string(asset->name);
		const auto tables = reader.read_array(asset->tables, 7, asset->tableCount);
		if (!tables)
		{
			return;
		}

		for (auto i = 0u; i < asset->tableCount; i++)
		{
			auto& table = tables[i];
			reader.read_script_string(table.name);

			if (const auto columns = reader.read_array(table.columns, 3, table.columnCount))
			{
				for (auto c = 0u; c < table.columnCount; c++)
				{
					reader.read_script_string(columns[c].unknown0);
					reader.read_script_string(columns[c].unknown4);
				}
			}

			if (const auto rows = reader.read_array(table.rows, 7, table.rowCount))
			{
				for (auto r = 0u; r < table.rowCount; r++)
				{
					if (const auto values = reader.read_array(rows[r].values, 3, rows[r].valueCount))
					{
						for (auto v = 0u; v < rows[r].valueCount; v++)
						{
							reader.read_script_string(values[v].unknown0);
						}
					}
				}
			}
		}
	}

	void anim_mapping_table::read(auto& reader, AnimMappingTable* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				reader.read_script_string(entries[i].name);
				reader.read_script_string_array(entries[i].animNames, entries[i].animCount);
			}
		}
	}

	void anim_state_machine::read(auto& reader, AnimStateMachine* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->unknown8, 7, asset->unknown8Count))
		{
			for (auto i = 0u; i < asset->unknown8Count; i++)
			{
				reader.read_script_string(entries[i].name);
				reader.read_array(entries[i].values, 3, entries[i].valueCount);
			}
		}

		if (const auto states = reader.read_array(asset->states, 7, asset->stateCount))
		{
			for (auto i = 0u; i < asset->stateCount; i++)
			{
				read_anim_state(reader, states[i]);
			}
		}

		if (const auto transitions = reader.read_array(asset->transitions, 3, asset->transitionCount))
		{
			for (auto i = 0u; i < asset->transitionCount; i++)
			{
				reader.read_script_string(transitions[i].name);
				reader.read_script_string(transitions[i].unknown4);
				reader.read_script_strings(transitions[i].unknown14, 7);
			}
		}
	}

	void behavior_state_machine::read(auto& reader, BehaviorStateMachine* asset)
	{
		reader.read_string(asset->name);
		if (const auto states = reader.read_array(asset->states, 7, asset->stateCount))
		{
			for (auto i = 0u; i < asset->stateCount; i++)
			{
				read_behavior_state(reader, states[i]);
			}
		}

		if (const auto state = reader.read_single(asset->unknown18, 7))
		{
			read_behavior_state(reader, *state);
		}
	}

	void behavior_tree::read(auto& reader, BehaviorTree* asset)
	{
		reader.read_string(asset->name);
		if (const auto nodes = reader.read_array(asset->nodes, 7, asset->nodeCount))
		{
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				auto& node = nodes[i];
				reader.read_script_string(node.name);
				reader.read_array(node.values, 3, node.valueCount);
				reader.read_asset(ASSET_TYPE_BEHAVIORSTATEMACHINE, node.stateMachine);
				reader.read_script_strings(node.unknown28, 6);
			}
		}

		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
	}

	void aitype::read(auto& reader, AIType* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		reader.read_string(asset->string10);
		reader.read_script_strings(asset->unknown20, asset->unknown20Count);
		reader.read_script_string(asset->unknown34);
		reader.read_script_strings(asset->unknown158, 100);
		reader.read_script_strings(asset->unknown2E8, 4);
		reader.read_script_string(asset->unknown2FC);
		reader.read_script_string(asset->unknown31C);
		reader.read_script_string(asset->unknown320);
		reader.read_script_string(asset->unknown328);
		reader.read_script_string(asset->unknown32C);
		reader.read_asset(ASSET_TYPE_FOOTSTEP_TABLE, asset->footstepTable);
		reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, asset->surfaceFxTable);
		reader.read_script_string(asset->unknown3C0);
		for (auto i = 0u; i < asset->characterCount; i++)
		{
			reader.read_asset(ASSET_TYPE_CHARACTER, asset->characters[i]);
		}

		reader.read_asset(ASSET_TYPE_BEHAVIORTREE, asset->behaviorTree);
		reader.read_asset(ASSET_TYPE_ANIMSTATEMACHINE, asset->animStateMachine);
		reader.read_asset(ASSET_TYPE_ANIMSELECTORTABLESET, asset->animSelectorTableSet);
		for (auto& table : asset->animMappingTables)
		{
			reader.read_asset(ASSET_TYPE_ANIMMAPPINGTABLE, table);
		}

		reader.read_asset(ASSET_TYPE_AIMTABLE, asset->aimTable);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle540);
		for (auto& bundle : asset->bundles548)
		{
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, bundle);
		}

		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle570);
		reader.read_script_string(asset->unknown578);
		reader.read_script_string(asset->unknown57C);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle580);
		reader.read_script_strings(asset->unknown588, 128);
		reader.read_script_strings(asset->unknown78C, 32);
		reader.read_script_string(asset->unknown810);
		reader.read_string(asset->string818);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image);
		reader.read_script_strings(asset->unknown828.names, 64);
	}

	void attachment_cosmetic_variant::read(auto& reader, AttachmentCosmeticVariant* asset)
	{
		reader.read_string(asset->name);
		if (const auto variants = reader.read_array(asset->variants, 7, asset->variantCount))
		{
			for (auto i = 0u; i < asset->variantCount; i++)
			{
				auto& variant = variants[i];
				for (auto& model : variant.models)
				{
					read_cosmetic_model(reader, model);
				}

				for (auto& model : variant.models60)
				{
					read_cosmetic_model(reader, model);
				}

				reader.read_string(variant.stringC0);
				reader.read_string(variant.stringC8);
				reader.read_string(variant.stringD0);
				reader.read_asset(ASSET_TYPE_IMAGE, variant.image);
			}
		}
	}

	void navmesh::read(auto& reader, NavMeshData* asset)
	{
		reader.read_string(asset->name);
		for (auto& blob : asset->blobs)
		{
			read_nav_data(reader, blob);
		}
	}

	void navvolume::read(auto& reader, NavVolume* asset)
	{
		reader.read_string(asset->name);
		for (auto& blob : asset->data)
		{
			read_nav_data(reader, blob);
		}
	}

	void shared_weapon_sounds::read(auto& reader, SharedWeaponSounds* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSound8);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSound10);
		for (auto& impacts : asset->impacts)
		{
			reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, impacts);
		}
	}

	void tagfx::read(auto& reader, TagFxSet* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				auto& entry = entries[i];
				reader.read_asset(ASSET_TYPE_FX, entry.fx0);
				for (auto& fx : entry.fx8)
				{
					reader.read_asset(ASSET_TYPE_FX, fx);
				}
				reader.read_script_string(entry.scr60);
			}
		}
	}

	void attachment::read(auto& reader, WeaponAttachment* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->displayName);
		reader.read_string(asset->reticleWidget);
	}

	void attachment_unique::read(auto& reader, WeaponAttachmentUnique* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		reader.read_string(asset->string10);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image18);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image20);
		reader.read_string(asset->string40);
		reader.read_string(asset->string50);
		reader.read_script_string_array(asset->hideTags, 32);
		for (auto& cosmetic : asset->cosmetics)
		{
			read_attachment_unique_cosmetic(reader, cosmetic);
		}
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->attachViewModel, 5);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->attachWorldModel, 5);
		if (const auto strings = reader.read_array(asset->attachViewModelTag, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		if (const auto strings = reader.read_array(asset->attachWorldModelTag, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_asset(ASSET_TYPE_WEAPON_CAMO, asset->camo);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image380);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image388);
		if (const auto strings = reader.read_array(asset->szXAnims, 7, 197))
		{
			for (auto i = 0; i < 197; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_stream(asset->locationDamageMultipliers, 3, 0x54);
		reader.read_string(asset->fireSound);
		reader.read_string(asset->fireSoundPlayer);
		reader.read_string(asset->fireBurstSound);
		reader.read_string(asset->fireBurstSoundPlayer);
		reader.read_string(asset->loopFireSound);
		reader.read_string(asset->loopFireSoundPlayer);
		reader.read_string(asset->string450);
		reader.read_string(asset->string458);
		reader.read_string(asset->string460);
		reader.read_string(asset->string468);
		reader.read_string(asset->string470);
		reader.read_string(asset->string478);
		reader.read_string(asset->string480);
		reader.read_string(asset->string488);
		reader.read_string(asset->string490);
		reader.read_string(asset->string498);
		reader.read_string(asset->killcamStartFireSound);
		reader.read_string(asset->killcamStartFireSoundPlayer);
		reader.read_string(asset->crackSound);
		reader.read_string(asset->string4B8);
		reader.read_string(asset->string500);
		reader.read_string(asset->string508);
		reader.read_string(asset->string510);
		reader.read_string(asset->string518);
		reader.read_string(asset->string4C0);
		reader.read_string(asset->string4C8);
		reader.read_string(asset->string4D0);
		reader.read_string(asset->string4D8);
		reader.read_string(asset->string4E0);
		reader.read_string(asset->string4E8);
		reader.read_string(asset->string4F0);
		reader.read_string(asset->string4F8);
		reader.read_asset(ASSET_TYPE_FX, asset->viewFlashEffect);
		reader.read_asset(ASSET_TYPE_FX, asset->worldFlashEffect);
		reader.read_asset(ASSET_TYPE_TRACER, asset->tracerType);
		reader.read_asset(ASSET_TYPE_TRACER, asset->enemyTracerType);
		reader.read_asset(ASSET_TYPE_LASER, asset->laserType);
		reader.read_asset(ASSET_TYPE_LASER, asset->laserTypeWorld);
	}

	void weapon::read(auto& reader, WeaponVariantDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->baseName);
		if (const auto def = reader.read_single(asset->weapDef, 7))
		{
			read_weapon_def(reader, def);
		}
		reader.read_string(asset->displayName);
		reader.read_string(asset->altWeapon);
		reader.read_string(asset->attachmentUnique);
		reader.read_asset_array(ASSET_TYPE_ATTACHMENT, asset->attachments, 64);
		reader.read_asset_array(ASSET_TYPE_ATTACHMENT_UNIQUE, asset->attachmentUniques, 128);
		if (const auto strings = reader.read_array(asset->szXAnims, 7, 197))
		{
			for (auto i = 0; i < 197; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_script_string_array(asset->hideTags, 32);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->attachViewModel, 5);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->attachWorldModel, 5);
		if (const auto strings = reader.read_array(asset->attachViewModelTag, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		if (const auto strings = reader.read_array(asset->attachWorldModelTag, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_string(asset->ammoDisplayName);
		reader.read_string(asset->ammoName);
		reader.read_string(asset->clipName);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->adsOverlayShader);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->adsOverlayShaderLowRes);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->dpadIcon);
	}
}

namespace zonetool::t7
{
	template void xmodel_alias::read(zone_reader&, XModelAlias*);
	template void xmodel_alias::read(zone_script_writer&, XModelAlias*);
	template void destructibledef::read(zone_reader&, DestructibleDef*);
	template void destructibledef::read(zone_script_writer&, DestructibleDef*);
	template void character::read(zone_reader&, Character*);
	template void character::read(zone_script_writer&, Character*);
	template void aimtable::read(zone_reader&, AimTable*);
	template void aimtable::read(zone_script_writer&, AimTable*);
	template void anim_selector_table_set::read(zone_reader&, AnimSelectorTableSet*);
	template void anim_selector_table_set::read(zone_script_writer&, AnimSelectorTableSet*);
	template void anim_mapping_table::read(zone_reader&, AnimMappingTable*);
	template void anim_mapping_table::read(zone_script_writer&, AnimMappingTable*);
	template void anim_state_machine::read(zone_reader&, AnimStateMachine*);
	template void anim_state_machine::read(zone_script_writer&, AnimStateMachine*);
	template void behavior_state_machine::read(zone_reader&, BehaviorStateMachine*);
	template void behavior_state_machine::read(zone_script_writer&, BehaviorStateMachine*);
	template void behavior_tree::read(zone_reader&, BehaviorTree*);
	template void behavior_tree::read(zone_script_writer&, BehaviorTree*);
	template void aitype::read(zone_reader&, AIType*);
	template void aitype::read(zone_script_writer&, AIType*);
	template void attachment_cosmetic_variant::read(zone_reader&, AttachmentCosmeticVariant*);
	template void attachment_cosmetic_variant::read(zone_script_writer&, AttachmentCosmeticVariant*);
	template void navmesh::read(zone_reader&, NavMeshData*);
	template void navmesh::read(zone_script_writer&, NavMeshData*);
	template void navvolume::read(zone_reader&, NavVolume*);
	template void navvolume::read(zone_script_writer&, NavVolume*);
	template void shared_weapon_sounds::read(zone_reader&, SharedWeaponSounds*);
	template void shared_weapon_sounds::read(zone_script_writer&, SharedWeaponSounds*);
	template void tagfx::read(zone_reader&, TagFxSet*);
	template void tagfx::read(zone_script_writer&, TagFxSet*);
	template void attachment::read(zone_reader&, WeaponAttachment*);
	template void attachment::read(zone_script_writer&, WeaponAttachment*);
	template void attachment_unique::read(zone_reader&, WeaponAttachmentUnique*);
	template void attachment_unique::read(zone_script_writer&, WeaponAttachmentUnique*);
	template void weapon::read(zone_reader&, WeaponVariantDef*);
	template void weapon::read(zone_script_writer&, WeaponVariantDef*);
}
