#include <std_include.hpp>

#include "../include.hpp"
#include "weapon.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <zone/database.hpp>
#include <zone/script_strings.hpp>
#include <utils/string.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace
	{
		std::unordered_set<std::string> dumped_models;
		std::unordered_set<std::string> dumped_anims;
		std::unordered_set<std::string> dumped_attachments;

		void write_json(const std::string& path, const nlohmann::ordered_json& data)
		{
			const auto text = data.dump(4);
			auto file = filesystem::file(path);
			file.open("wb");
			file.write(text.data(), text.size(), 1);
			file.close();
		}

		std::string text(const x86::pointer<const char>& value)
		{
			return value ? value.get() : "";
		}

		std::string sound_name(const zonetool::iw5::SndAliasCustom& sound)
		{
			return sound.name && sound.name->soundName ? sound.name->soundName.get() : "";
		}

		std::string script_string(const zonetool::iw5::scr_string_t value)
		{
			const auto result = SL_ConvertToString(value);
			return result ? result : "";
		}

		std::string dump_model(zonetool::iw5::XModel* model)
		{
			if (!model)
			{
				return "";
			}

			const std::string name = model->name.get();
			if (dumped_models.insert(name).second)
			{
				xmodel::dump(model);
			}

			return name;
		}

		std::string dump_anim(const std::string& requested)
		{
			if (requested.empty())
			{
				return requested;
			}

			auto name = requested;
			auto anim = static_cast<zonetool::iw5::XAnimParts*>(db_find_asset(zonetool::iw5::ASSET_TYPE_XANIMPARTS, name));
			if (!anim)
			{
				name = utils::string::to_lower(requested);
				anim = static_cast<zonetool::iw5::XAnimParts*>(db_find_asset(zonetool::iw5::ASSET_TYPE_XANIMPARTS, name));
			}

			if (!anim)
			{
				ZONETOOL_WARNING("xanim \"%s\" is not loaded", requested.data());
				return requested;
			}

			if (dumped_anims.insert(name).second)
			{
				xanim_parts::dump(anim);
			}

			return name;
		}

		nlohmann::ordered_json model_list(const x86::pointer<x86::pointer<zonetool::iw5::XModel>>& models, const std::size_t count,
			const std::size_t dump_count)
		{
			auto result = nlohmann::ordered_json::array();
			for (std::size_t i = 0; models && i < count; i++)
			{
				const auto model = models.get()[i].get();
				result.push_back(i < dump_count ? dump_model(model) : (model ? model->name.get() : ""));
			}

			return result;
		}

		nlohmann::ordered_json attachment_list(const x86::pointer<x86::pointer<zonetool::iw5::WeaponAttachment>>& list, const std::size_t count)
		{
			auto result = nlohmann::ordered_json::array();
			for (std::size_t i = 0; list && i < count; i++)
			{
				const auto entry = list.get()[i].get();
				result.push_back(entry ? entry->szInternalName.get() : "");
				if (entry)
				{
					attachment::dump(entry);
				}
			}

			return result;
		}

		nlohmann::ordered_json combination(const zonetool::iw5::WeaponAttachmentCombination value)
		{
			return {{"scope", value.scope}, {"underBarrel", value.underBarrel}, {"other", value.other}};
		}

		nlohmann::ordered_json string_map(const x86::pointer<zonetool::iw5::scr_string_t>& keys, const x86::pointer<zonetool::iw5::scr_string_t>& values,
			const std::size_t count)
		{
			auto result = nlohmann::ordered_json::array();
			for (std::size_t i = 0; keys && values && i < count; i++)
			{
				const auto key = script_string(keys.get()[i]);
				if (!key.empty())
				{
					result.push_back({key, script_string(values.get()[i])});
				}
			}

			return result;
		}

		nlohmann::ordered_json state_timers(const zonetool::iw5::StateTimers& timers)
		{
			nlohmann::ordered_json result;
			result["fireDelay"] = timers.iFireDelay;
			result["meleeDelay"] = timers.iMeleeDelay;
			result["rechamberTime"] = timers.iRechamberTime;
			result["rechamberBoltTime"] = timers.iRechamberBoltTime;
			result["holdFireTime"] = timers.iHoldFireTime;
			result["meleeTime"] = timers.iMeleeTime;
			result["reloadTime"] = timers.iReloadTime;
			result["reloadEmptyTime"] = timers.iReloadEmptyTime;
			result["reloadAddTime"] = timers.iReloadAddTime;
			result["reloadStartTime"] = timers.iReloadStartTime;
			result["reloadStartAddTime"] = timers.iReloadStartAddTime;
			result["reloadEndTime"] = timers.iReloadEndTime;
			result["dropTime"] = timers.iDropTime;
			result["raiseTime"] = timers.iRaiseTime;
			result["altDropTime"] = timers.iAltDropTime;
			result["quickDropTime"] = timers.quickDropTime;
			result["quickRaiseTime"] = timers.quickRaiseTime;
			result["breachRaiseTime"] = timers.iBreachRaiseTime;
			result["emptyRaiseTime"] = timers.iEmptyRaiseTime;
			result["emptyDropTime"] = timers.iEmptyDropTime;
			result["sprintInTime"] = timers.sprintInTime;
			result["sprintLoopTime"] = timers.sprintLoopTime;
			result["sprintOutTime"] = timers.sprintOutTime;
			return result;
		}

		nlohmann::ordered_json sounds(const zonetool::iw5::WeaponDef* def)
		{
			nlohmann::ordered_json result;
#define SOUND_FIELD(field) result[#field] = sound_name(def->field);
			SOUND_FIELD(pickupSound) SOUND_FIELD(pickupSoundPlayer) SOUND_FIELD(ammoPickupSound) SOUND_FIELD(ammoPickupSoundPlayer)
			SOUND_FIELD(projectileSound) SOUND_FIELD(pullbackSound) SOUND_FIELD(pullbackSoundPlayer) SOUND_FIELD(fireSound)
			SOUND_FIELD(fireSoundPlayer) SOUND_FIELD(fireSoundPlayerAkimbo) SOUND_FIELD(fireLoopSound) SOUND_FIELD(fireLoopSoundPlayer)
			SOUND_FIELD(fireStopSound) SOUND_FIELD(fireStopSoundPlayer) SOUND_FIELD(fireLastSound) SOUND_FIELD(fireLastSoundPlayer)
			SOUND_FIELD(emptyFireSound) SOUND_FIELD(emptyFireSoundPlayer) SOUND_FIELD(meleeSwipeSound) SOUND_FIELD(meleeSwipeSoundPlayer)
			SOUND_FIELD(meleeHitSound) SOUND_FIELD(meleeMissSound) SOUND_FIELD(rechamberSound) SOUND_FIELD(rechamberSoundPlayer)
			SOUND_FIELD(reloadSound) SOUND_FIELD(reloadSoundPlayer) SOUND_FIELD(reloadEmptySound) SOUND_FIELD(reloadEmptySoundPlayer)
			SOUND_FIELD(reloadStartSound) SOUND_FIELD(reloadStartSoundPlayer) SOUND_FIELD(reloadEndSound) SOUND_FIELD(reloadEndSoundPlayer)
			SOUND_FIELD(altSwitchSound) SOUND_FIELD(altSwitchSoundPlayer) SOUND_FIELD(raiseSound) SOUND_FIELD(raiseSoundPlayer)
			SOUND_FIELD(firstRaiseSound) SOUND_FIELD(firstRaiseSoundPlayer) SOUND_FIELD(putawaySound) SOUND_FIELD(putawaySoundPlayer)
			SOUND_FIELD(changeVariableZoomSound) SOUND_FIELD(projExplosionSound) SOUND_FIELD(projDudSound) SOUND_FIELD(projIgnitionSound)
#undef SOUND_FIELD
			return result;
		}
	}

	namespace weapon
	{
		void dump(zonetool::iw5::WeaponCompleteDef* asset)
		{
			const auto def = asset->weapDef.get();
			const std::string name = asset->szInternalName.get();

			nlohmann::ordered_json info;
			info["name"] = name;
			info["displayName"] = text(asset->szDisplayName);
			info["gunModel"] = model_list(def->gunXModel, 16, 1);
			info["worldModel"] = model_list(def->worldModel, 16, 1);
			info["worldClipModel"] = dump_model(def->worldClipModel.get());
			info["handModel"] = def->handXModel ? def->handXModel->name.get() : "";

			auto hide_tags = nlohmann::ordered_json::array();
			for (auto i = 0; asset->hideTags && i < 32; i++)
			{
				if (const auto tag = script_string(asset->hideTags.get()[i]); !tag.empty())
				{
					hide_tags.push_back(tag);
				}
			}
			info["hideTags"] = hide_tags;

			info["scopes"] = attachment_list(asset->scopes, 6);
			info["underBarrels"] = attachment_list(asset->underBarrels, 3);
			info["others"] = attachment_list(asset->others, 4);

			auto anims = nlohmann::ordered_json::object();
			for (auto i = 0; asset->szXAnims && i < zonetool::iw5::WEAP_ANIM_COUNT; i++)
			{
				const auto anim = text(asset->szXAnims.get()[i]);
				if (!anim.empty())
				{
					anims[std::to_string(i)] = dump_anim(anim);
				}
			}
			info["anims"] = anims;

			auto anim_overrides = nlohmann::ordered_json::array();
			for (auto i = 0u; i < asset->numAnimOverrides; i++)
			{
				const auto& entry = asset->animOverrides.get()[i];
				anim_overrides.push_back({{"attachment1", combination(entry.attachment1)}, {"attachment2", combination(entry.attachment2)},
					{"overrideAnim", dump_anim(text(entry.overrideAnim))}, {"altmodeAnim", dump_anim(text(entry.altmodeAnim))},
					{"animTreeType", entry.animTreeType}, {"animTime", entry.animTime}, {"altTime", entry.altTime}});
			}
			info["animOverrides"] = anim_overrides;

			auto sound_overrides = nlohmann::ordered_json::array();
			for (auto i = 0u; i < asset->numSoundOverrides; i++)
			{
				const auto& entry = asset->soundOverrides.get()[i];
				sound_overrides.push_back({{"attachment1", combination(entry.attachment1)}, {"attachment2", combination(entry.attachment2)},
					{"overrideSound", sound_name(entry.overrideSound)}, {"altmodeSound", sound_name(entry.altmodeSound)},
					{"soundType", entry.soundType}});
			}
			info["soundOverrides"] = sound_overrides;

			auto reload_overrides = nlohmann::ordered_json::array();
			for (auto i = 0u; i < asset->numReloadStateTimerOverrides; i++)
			{
				const auto& entry = asset->reloadOverrides.get()[i];
				reload_overrides.push_back({{"attachment", combination(entry.attachment)}, {"reloadAddTime", entry.reloadAddTime},
					{"reloadStartAddTime", entry.reloadStartAddTime}});
			}
			info["reloadOverrides"] = reload_overrides;

			auto notetrack_overrides = nlohmann::ordered_json::array();
			for (auto i = 0u; i < asset->numNotetrackOverrides; i++)
			{
				const auto& entry = asset->notetrackOverrides.get()[i];
				notetrack_overrides.push_back({{"attachment", combination(entry.attachment)},
					{"map", string_map(entry.notetrackSoundMapKeys, entry.notetrackSoundMapValues, 24)}});
			}
			info["notetrackOverrides"] = notetrack_overrides;
			info["notetrackSoundMap"] = string_map(def->notetrackSoundMapKeys, def->notetrackSoundMapValues, 24);
			info["sounds"] = sounds(def);

			info["playerAnimType"] = def->playerAnimType;
			info["weapType"] = def->weapType;
			info["weapClass"] = def->weapClass;
			info["penetrateType"] = def->penetrateType;
			info["inventoryType"] = def->inventoryType;
			info["fireType"] = def->fireType;
			info["adsZoomFov"] = asset->fAdsZoomFov;
			info["adsTransInTime"] = asset->iAdsTransInTime;
			info["adsTransOutTime"] = asset->iAdsTransOutTime;
			info["clipSize"] = asset->iClipSize;
			info["startAmmo"] = def->iStartAmmo;
			info["maxAmmo"] = def->iMaxAmmo;
			info["shotCount"] = def->shotCount;
			info["ammoName"] = text(def->szAmmoName);
			info["clipName"] = text(def->szClipName);
			info["fireTime"] = asset->iFireTime;
			info["fireAnimLength"] = asset->fireAnimLength;
			info["firstRaiseTime"] = asset->iFirstRaiseTime;
			info["damage"] = def->damage;
			info["playerDamage"] = def->playerDamage;
			info["minDamage"] = def->minDamage;
			info["minPlayerDamage"] = def->minPlayerDamage;
			info["maxDamageRange"] = def->fMaxDamageRange;
			info["minDamageRange"] = def->fMinDamageRange;
			info["meleeDamage"] = def->iMeleeDamage;
			info["penetrateMultiplier"] = asset->penetrateMultiplier;
			info["moveSpeedScale"] = def->moveSpeedScale;
			info["adsMoveSpeedScale"] = def->adsMoveSpeedScale;
			info["sprintDurationScale"] = def->sprintDurationScale;
			info["reloadAmmoAdd"] = def->iReloadAmmoAdd;
			info["reloadStartAdd"] = def->iReloadStartAdd;
			info["boltAction"] = def->bBoltAction;
			info["segmentedReload"] = def->bSegmentedReload;
			info["noPartialReload"] = def->bNoPartialReload;
			info["rechamberWhileAds"] = def->bRechamberWhileAds;
			info["canHoldBreath"] = def->canHoldBreath;
			info["canVariableZoom"] = def->canVariableZoom;
			info["isAirburstWeapon"] = def->isAirburstWeapon;
			info["aimDownSight"] = def->aimDownSight;
			info["rifleBullet"] = def->bRifleBullet;
			info["armorPiercing"] = def->armorPiercing;
			info["silenced"] = def->silenced;
			info["thermalScope"] = def->thermalScope;
			info["overlayMaterial"] = def->overlay.shader ? def->overlay.shader->info.name.get() : "";
			info["overlayReticle"] = def->overlay.reticle;
			info["overlayWidth"] = def->overlay.width;
			info["overlayHeight"] = def->overlay.height;
			info["stateTimers"] = state_timers(def->stateTimers);
			info["adsDofStart"] = asset->adsDofStart;
			info["adsDofEnd"] = asset->adsDofEnd;
			info["hipSpread"] = {def->fHipSpreadStandMin, def->fHipSpreadDuckedMin, def->fHipSpreadProneMin, def->hipSpreadStandMax,
				def->hipSpreadDuckedMax, def->hipSpreadProneMax, def->fHipSpreadDecayRate, def->fHipSpreadFireAdd,
				def->fHipSpreadTurnAdd, def->fHipSpreadMoveAdd, def->fHipSpreadDuckedDecay, def->fHipSpreadProneDecay};
			info["adsViewKick"] = {def->fAdsViewKickPitchMin, def->fAdsViewKickPitchMax, def->fAdsViewKickYawMin, def->fAdsViewKickYawMax,
				asset->fAdsViewKickCenterSpeed};
			info["hipViewKick"] = {def->fHipViewKickPitchMin, def->fHipViewKickPitchMax, def->fHipViewKickYawMin, def->fHipViewKickYawMax,
				asset->fHipViewKickCenterSpeed};
			info["projectileSpeed"] = def->iProjectileSpeed;
			info["projectileModel"] = dump_model(def->projectileModel.get());
			info["explosionRadius"] = def->iExplosionRadius;
			info["explosionInnerDamage"] = def->iExplosionInnerDamage;
			info["explosionOuterDamage"] = def->iExplosionOuterDamage;
			info["altWeapon"] = text(asset->szAltWeaponName);
			info["killIcon"] = asset->killIcon ? asset->killIcon->info.name.get() : "";
			info["hudIcon"] = def->hudIcon ? def->hudIcon->info.name.get() : "";
			info["viewFlashEffect"] = def->viewFlashEffect ? def->viewFlashEffect->name.get() : "";
			info["worldFlashEffect"] = def->worldFlashEffect ? def->worldFlashEffect->name.get() : "";
			info["viewShellEjectEffect"] = def->viewShellEjectEffect ? def->viewShellEjectEffect->name.get() : "";
			info["worldShellEjectEffect"] = def->worldShellEjectEffect ? def->worldShellEjectEffect->name.get() : "";
			info["stowTag"] = script_string(def->stowTag);

			write_json("m3info/weapons/" + name + ".json", info);
		}
	}

	namespace attachment
	{
		void dump(zonetool::iw5::WeaponAttachment* asset)
		{
			const std::string name = asset->szInternalName.get();
			if (!dumped_attachments.insert(name).second)
			{
				return;
			}

			nlohmann::ordered_json info;
			info["name"] = name;
			info["displayName"] = text(asset->szDisplayName);
			info["type"] = asset->type;
			info["weaponType"] = asset->weaponType;
			info["weapClass"] = asset->weapClass;
			info["worldModels"] = model_list(asset->worldModels, 16, 16);
			info["viewModels"] = model_list(asset->viewModels, 16, 16);
			info["reticleViewModels"] = model_list(asset->reticleViewModels, 8, 8);

			if (const auto sight = asset->sight.get())
			{
				info["sight"] = {{"aimDownSight", sight->aimDownSight}, {"adsFire", sight->adsFire},
					{"rechamberWhileAds", sight->rechamberWhileAds}, {"noAdsWhenMagEmpty", sight->noAdsWhenMagEmpty},
					{"canHoldBreath", sight->canHoldBreath}, {"canVariableZoom", sight->canVariableZoom},
					{"hideRailWithThisScope", sight->hideRailWithThisScope}};
			}

			if (const auto ads = asset->adsSettings.get())
			{
				info["adsSettings"] = {{"adsSpread", ads->adsSpread}, {"adsTransInTime", ads->adsTransInTime},
					{"adsTransOutTime", ads->adsTransOutTime}, {"adsZoomFov", ads->adsZoomFov},
					{"adsZoomInFrac", ads->adsZoomInFrac}, {"adsZoomOutFrac", ads->adsZoomOutFrac}};
			}

			if (const auto overlay = asset->adsOverlay.get())
			{
				info["adsOverlay"] = {{"shader", overlay->overlay.shader ? overlay->overlay.shader->info.name.get() : ""},
					{"reticle", overlay->overlay.reticle}, {"width", overlay->overlay.width}, {"height", overlay->overlay.height},
					{"thermalScope", overlay->thermalScope}};
			}

			if (const auto ammunition = asset->ammunition.get())
			{
				info["ammunition"] = {{"maxAmmo", ammunition->maxAmmo}, {"startAmmo", ammunition->startAmmo},
					{"clipSize", ammunition->clipSize}, {"shotCount", ammunition->shotCount}};
			}

			if (const auto add_ons = asset->addOns.get())
			{
				info["silenced"] = add_ons->silenced;
				info["motionTracker"] = add_ons->motionTracker;
			}

			if (const auto general = asset->general.get())
			{
				info["reticleCenter"] = general->reticleCenter ? general->reticleCenter->info.name.get() : "";
				info["moveSpeedScale"] = general->moveSpeedScale;
				info["adsMoveSpeedScale"] = general->adsMoveSpeedScale;
			}

			info["ammunitionScale"] = asset->ammunitionScale;
			info["damageScale"] = asset->damageScale;
			info["stateTimersScale"] = asset->stateTimersScale;
			info["fireTimersScale"] = asset->fireTimersScale;
			info["adsSettingsScale"] = asset->adsSettingsScale;
			info["hipSpreadScale"] = asset->hipSpreadScale;
			info["viewKickScale"] = asset->viewKickScale;
			info["hideIronSightsWithThisAttachment"] = asset->hideIronSightsWithThisAttachment;

			write_json("m3info/attachments/" + name + ".json", info);
		}
	}
}
