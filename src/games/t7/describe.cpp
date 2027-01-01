#include <std_include.hpp>
#include "t7.hpp"
#include "zone/loader.hpp"
#include "describe.hpp"

#include <io/filesystem.hpp>

namespace zonetool::t7
{
	namespace
	{
		template <typename T>
		json asset_name(const T* asset)
		{
			return asset && asset->name ? json(asset->name) : json(nullptr);
		}

		json text(const char* value)
		{
			return value ? json(value) : json(nullptr);
		}

		json script_string(const scr_string_t id)
		{
			const auto value = SL_ConvertToString(static_cast<std::uint32_t>(id));
			return value ? json(value) : json(nullptr);
		}

		json describe_model(const XModel* model)
		{
			const auto count = model->numBones + model->numCosmeticBones;
			json bones = json::array();
			for (auto i = 0; i < count; i++)
			{
				json bone;
				bone["name"] = script_string(model->boneNames[i]);
				const auto child = i - model->numRootBones;
				if (child >= 0)
				{
					const auto& angle = model->tagAngles[child];
					const auto* position = reinterpret_cast<const float*>(model->tagPositions) + child * 3;
					bone["parent"] = i - model->parentList[child];
					bone["angle"] = {angle.x, angle.y, angle.z, angle.w};
					bone["position"] = {position[0], position[1], position[2]};
				}
				if (model->baseMat)
				{
					const auto& base = model->baseMat[i];
					bone["base"] = {base.quat[0], base.quat[1], base.quat[2], base.quat[3], base.trans[0], base.trans[1], base.trans[2], base.transWeight};
				}
				bones.emplace_back(std::move(bone));
			}

			json result;
			result["roots"] = model->numRootBones;
			result["cosmetic"] = model->numCosmeticBones;
			result["lods"] = model->numLods;
			result["flags"] = model->flags;
			result["radius"] = model->radius;
			result["mins"] = {model->mins[0], model->mins[1], model->mins[2]};
			result["maxs"] = {model->maxs[0], model->maxs[1], model->maxs[2]};
			result["bones"] = std::move(bones);
			for (auto i = 0; i < model->numSubmodels; i++)
			{
				result["submodels"].push_back({asset_name(model->submodels[i].model), script_string(model->submodels[i].boneName)});
			}
			return result;
		}

		json describe_options(const CustomizationOption* options, const std::uint32_t count)
		{
			json result = json::array();
			for (auto i = 0u; options && i < count; i++)
			{
				const auto& option = options[i];
				json entry;
				entry["name"] = text(option.name);
				entry["text"] = text(option.unknown8);
				entry["image"] = asset_name(option.image);
				for (const auto* model : option.models)
				{
					entry["models"].push_back(asset_name(model));
				}
				entry["colorSets"] = option.colorSetCount;
				entry["bundle"] = asset_name(option.scriptBundle);
				entry["kvps"] = option.kvpCount;
				result.emplace_back(std::move(entry));
			}
			return result;
		}

		json describe_table(const CustomizationTable* table)
		{
			json result;
			for (auto i = 0u; i < table->characterCount; i++)
			{
				const auto& character = table->characters[i];
				json entry;
				for (const auto* value : character.unknown0)
				{
					entry["text0"].push_back(text(value));
				}
				for (const auto* value : character.unknown40)
				{
					entry["text40"].push_back(text(value));
				}
				entry["bundle"] = asset_name(character.scriptBundle);
				entry["female"] = character.unknownC8[0] != 0;
				entry["bodies"] = describe_options(character.unknownB0, character.unknownA8Count);
				entry["helmets"] = describe_options(character.unknownC0, character.unknownB8Count);
				entry["anim"] = asset_name(character.anim);
				entry["model"] = asset_name(character.unknownE8);
				entry["model138"] = asset_name(character.unknown138);
				entry["model140"] = asset_name(character.unknown140);
				result["characters"].emplace_back(std::move(entry));
			}
			for (auto i = 0u; i < table->headCount; i++)
			{
				result["heads"].push_back({text(table->heads[i].name), asset_name(table->heads[i].model)});
			}
			return result;
		}

		template <typename T>
		void describe_attached(json& result, const T* source) // the slots: sight, aimed sight, 2, 3, clip
		{
			for (auto i = 0; i < 5; i++)
			{
				if (source->attachViewModels && source->attachViewModels[i])
				{
					const auto* origin = source->attachViewModelOrigins[i];
					const auto* tags = source->attachViewModelTags;
					result["attached"].push_back({i, asset_name(source->attachViewModels[i]), text(tags ? tags[i] : nullptr), {origin[0], origin[1], origin[2]}});
				}
			}

			for (auto i = 0; source->hideTags && i < 32; i++)
			{
				if (const auto* tag = SL_ConvertToString(static_cast<std::uint32_t>(source->hideTags[i])); tag && *tag)
				{
					result["hidden"].push_back(tag);
				}
			}
		}

		json describe_anim(const XAnimParts* anim)
		{
			json result;
			result["ms"] = static_cast<int>(1000.0f * anim->numframes / anim->framerate);
			for (auto i = 0; anim->notify && i < anim->notifyCount; i++)
			{
				const auto& notify = anim->notify[i];
				result["notes"].push_back({script_string(static_cast<scr_string_t>(notify.type)), notify.time, script_string(static_cast<scr_string_t>(notify.param1))});
			}

			return result;
		}

		json describe_bank(const SndBank* bank)
		{
			json result;
			for (auto i = 0; i < bank->aliasCount; i++)
			{
				const auto& list = bank->alias[i];
				for (auto k = 0; k < list.count; k++)
				{
					const auto& alias = list.head[k];
					result[list.name].push_back({alias.assetId, alias.loopAssetId, alias.stopAssetId, alias.volMin, alias.volMax, text(alias.secondaryName)});
				}
			}

			return result;
		}

		json describe_zoom(const auto* zoom, const auto* blur)
		{
			return {zoom->adsZoom1_focalLength, zoom->adsZoom1_fStop, blur->adsScopeBlurAmount, blur->adsScopeBlurStart};
		}

		json describe_tracer(const TracerDef* tracer)
		{
			if (!tracer)
			{
				return {};
			}

			return {text(tracer->name), tracer->type, tracer->drawInterval, tracer->speed, tracer->beamLength, tracer->beamWidth, tracer->fadeTime, tracer->fadeScale, tracer->material ? text(tracer->material->info.name) : ""};
		}

		json describe_attachment(const WeaponAttachmentUnique* attachment)
		{
			json result;
			result["type"] = attachment->attachmentType;
			result["disables"] = {attachment->disableBaseWeaponAttachment, attachment->disableBaseWeaponClip};
			result["depth"] = {attachment->adsDofStart, attachment->adsDofEnd};
			describe_attached(result, attachment);
			for (const auto& cosmetic : attachment->cosmetics)
			{
				for (const auto& model : cosmetic.viewModels)
				{
					if (model.model || model.adsModel)
					{
						result["models"].push_back({asset_name(model.model), asset_name(model.adsModel), text(model.tag), {model.origin[0], model.origin[1], model.origin[2]}, cosmetic.modelAssociation});
					}
				}
			}

			return result;
		}

		json describe_attachment_numbers(const WeaponAttachment* attachment)
		{
			json result;
			result["type"] = attachment->attachmentType;
			result["infrared"] = attachment->infrared;
			result["aim"] = describe_zoom(attachment, attachment);
			result["reticle"] = text(attachment->luiReticle);
			return result;
		}

		json describe_weapon(const WeaponVariantDef* weapon)
		{
			json result;
			result["base"] = text(weapon->baseName);
			result["mode"] = weapon->sessionMode;
			result["display"] = text(weapon->displayName);
			result["alt"] = text(weapon->altWeapon);
			result["clip"] = weapon->clipSize;
			result["reload"] = weapon->reloadTime;
			result["adsIn"] = weapon->adsTransInTime;
			result["adsOut"] = weapon->adsTransOutTime;
			result["reloads"] = {weapon->reloadTime, weapon->reloadEmptyTime, weapon->reloadQuickTime, weapon->reloadQuickEmptyTime};
			result["zoom"] = {weapon->adsZoom1_focalLength, weapon->adsZoom2_focalLength, weapon->adsZoom3_focalLength};
			result["infrared"] = weapon->infrared;
			for (auto i = 0; weapon->attachments && i < 64; i++)
			{
				if (weapon->attachments[i])
				{
					result["attachments"].push_back(asset_name(weapon->attachments[i]));
				}
			}
			describe_attached(result, weapon);
			const auto* def = weapon->weapDef;
			if (!def)
			{
				return result;
			}
			result["def"] = text(def->name);
			result["view"] = asset_name(def->gunModel);
			result["world"] = asset_name(def->worldModel);
			result["frontend"] = asset_name(def->frontendModel);
			result["hands"] = asset_name(def->handModel);
			result["modeName"] = text(def->modeName);
			result["camo"] = asset_name(def->camo);
			result["dual"] = text(def->DualWieldWeapon);
			result["type"] = def->weaponType;
			result["class"] = def->weaponClass;
			result["animType"] = def->playerAnimType;
			result["inventory"] = def->inventoryType;
			result["fireType"] = def->fireType;
			result["damage"] = {def->damage, def->damage2, def->damage3, def->damage4, def->damage5, def->minDamage};
			result["ranges"] = {def->maxDamageRange, def->damageRange2, def->damageRange3, def->damageRange4, def->damageRange5, def->minDamageRange};
			result["playerDamage"] = {def->playerDamage, def->minPlayerDamage};
			result["melee"] = def->meleeDamage;
			result["shots"] = def->shotCount;
			result["ammo"] = {def->startAmmo, def->maxAmmo};
			result["fireTime"] = def->fireTime;
			result["burst"] = {def->burstCount, def->burstFireDelay};
			result["rechamber"] = {def->rechamberTime, def->rechamberBoltTime};
			result["reloadAdds"] = {def->reloadAddTime, def->reloadEmptyAddTime, def->reloadQuickAddTime, def->reloadQuickEmptyAddTime};
			result["reloadSteps"] = {def->reloadStartTime, def->reloadStartAddTime, def->reloadEndTime};
			result["segments"] = {def->segmentedReload, def->reloadAmmoAdd, def->reloadStartAdd, def->noPartialReload};
			result["raise"] = {def->raiseTime, def->firstRaiseTime, def->dropTime};
			result["meleeTime"] = def->meleeTime;
			result["sprint"] = {def->sprintInTime, def->sprintLoopTime, def->sprintOutTime};
			result["adsKick"] = {def->adsViewKickPitchMin, def->adsViewKickPitchMax, def->adsViewKickYawMin, def->adsViewKickYawMax};
			result["hudIcon"] = asset_name(def->hudIcon);
			result["fireSound"] = text(def->fireSoundPlayer);
			result["sounds"] = {text(def->fireSound), text(def->fireSoundPlayer), text(def->fireBurstSound), text(def->fireBurstSoundPlayer), text(def->loopFireSound), text(def->loopFireSoundPlayer),
				text(def->loopFireEndSound), text(def->loopFireEndSoundPlayer), text(def->emptyFireSoundPlayer), text(def->projExplosionSound), text(def->projectileSound)};
			for (auto i = 0; weapon->anims && i < 197; i++)
			{
				if (weapon->anims[i] && *weapon->anims[i])
				{
					result["anims"][std::to_string(i)] = weapon->anims[i];
				}
			}
			result["cacCamera"] = asset_name(def->cacWeaponXCam);
			result["aim"] = describe_zoom(weapon, def);
			result["depth"] = {def->adsDofStart, def->adsDofEnd};
			result["overlay"] = {def->adsOverlayReticle, def->adsOverlayInterface, def->dualRenderADS, def->adsSwayViewInsteadOfGun, text(def->reticleWidget), asset_name(weapon->adsOverlayShader)};
			result["tracers"] = {describe_tracer(def->tracerType), describe_tracer(def->enemyTracerType)};
			result["hipKick"] = {def->hipViewKickPitchMin, def->hipViewKickPitchMax, def->hipViewKickYawMin, def->hipViewKickYawMax};
			result["gunKick"] = {def->adsGunKickPitchMin, def->adsGunKickPitchMax, def->adsGunKickYawMin, def->adsGunKickYawMax};
			result["offhand"] = {def->offhandSlot, def->offhandClass, def->gadget_type, def->activate_mode, def->weapon_hold_mode, def->drawOffhandModelInHand, def->bShowModelInEachHand};
			result["projectile"] = {asset_name(def->projectileModel), def->projectileSpeed, def->fuseTime, def->projExplosionType};
			result["launch"] = {def->projectileSpeed, def->projectileSpeedForward, def->projectileSpeedUp, def->projectileSpeedRelativeUp, def->projectileLifetime, def->timeToAccelerate,
				def->projectileCurvature, def->projectileActivateDist, def->stickiness, def->rotateType, def->plantable, def->isRollingGrenade, def->weaponType};
			return result;
		}

		std::string make_row(const char* kind, const XModel* model, const float* origin)
		{
			return std::format("{},{},{:.2f},{:.2f},{:.2f}\n", kind, model && model->name ? model->name : "", origin[0], origin[1], origin[2]);
		}

		std::ptrdiff_t count_set_bones(const GfxStaticModelDrawInst& model)
		{
			return std::count_if(model.posedBones, model.posedBones + model.numPosedBones, [](const GfxStaticModelBone& bone)
			{
				return std::ranges::any_of(bone.m, [](const vec4_t& row) { return row[0] || row[1] || row[2] || row[3]; });
			});
		}

		std::string describe_static_models(const GfxWorld* world)
		{
			std::string text;
			for (auto i = 0u; i < world->dpvs.smodelCount; i++)
			{
				const auto& model = world->dpvs.smodelDrawInsts[i];
				text += make_row("static", model.model, model.placement.origin);
				if (model.numPosedBones)
				{
					text.insert(text.size() - 1, std::format(",{} bones", count_set_bones(model)));
				}
			}

			return text;
		}

		std::string describe_dynents(const clipMap_t* clip_map)
		{
			std::string text;
			for (auto list = 0; list < 2; list++)
			{
				for (auto i = 0u; clip_map->dynEntDefList[list] && i < clip_map->dynEntCount[list]; i++)
				{
					const auto& definition = clip_map->dynEntDefList[list][i];
					text += make_row("dynent", definition.xModel, definition.pose.origin);
				}
			}

			return text;
		}

		void write_text(const std::string& name, const std::string& text)
		{
			filesystem::file file(name);
			file.open("wb");
			file.write(text);
			file.close();
		}
	}

	void describe_zone(const loaded_zone& zone)
	{
		json result;
		std::string placed;
		for (const auto& asset : zone.assets)
		{
			const auto name = get_asset_name(asset.type, asset.header);
			if (name.empty() || name.starts_with(',') || is_name_stub(asset.type, asset.header))
			{
				continue;
			}

			if (asset.type == ASSET_TYPE_XMODEL)
			{
				result["models"][name] = describe_model(static_cast<const XModel*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_CUSTOMIZATION_TABLE)
			{
				result["tables"][name] = describe_table(static_cast<const CustomizationTable*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_WEAPON)
			{
				result["weapons"][name] = describe_weapon(static_cast<const WeaponVariantDef*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_ATTACHMENT)
			{
				result["numbers"][name] = describe_attachment_numbers(static_cast<const WeaponAttachment*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_ATTACHMENT_UNIQUE)
			{
				result["attachments"][name] = describe_attachment(static_cast<const WeaponAttachmentUnique*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_XANIMPARTS)
			{
				result["anims"][name] = describe_anim(static_cast<const XAnimParts*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_SOUND)
			{
				result["banks"][name] = describe_bank(static_cast<const SndBank*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_GFXWORLD)
			{
				placed += describe_static_models(static_cast<const GfxWorld*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_CLIPMAP)
			{
				placed += describe_dynents(static_cast<const clipMap_t*>(asset.header));
			}
			else if (asset.type == ASSET_TYPE_MAP_ENTS)
			{
				write_text("entities.txt", static_cast<const MapEnts*>(asset.header)->entityString);
			}
		}

		filesystem::file file("describe.json");
		file.open("wb");
		file.write(result.dump(-1, ' ', false, json::error_handler_t::replace));
		file.close();
		if (!placed.empty())
		{
			write_text("placed.csv", placed);
		}
	}
}
