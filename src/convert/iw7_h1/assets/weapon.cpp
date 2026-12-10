#include <std_include.hpp>
#include "../include.hpp"
#include "weapon.hpp"
#include "fxeffectdef.hpp"
#include "gfximage.hpp"
#include "particlesystem.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"

#include <iw7/assets/sound_bank.hpp>
#include <iw7/assets/weapon_anim_package.hpp>
#include <iw7/assets/weapon_sfx_package.hpp>
#include <iw7/assets/weapon_vfx_package.hpp>
#include <iw7/assets/weaponattachment.hpp>
#include <iw7/assets/weapondef.hpp>

#include <io/game_files.hpp>
#include <zone/database.hpp>
#include <zone/script_strings.hpp>

namespace zonetool::iw7
{
	namespace converter::h1
	{
		namespace weapon
		{
			namespace
			{
				std::unordered_set<std::string> dumped;

				bool first_time(const XAssetType type, const char* name)
				{
					return name && *name && dumped.insert(std::to_string(type) + ":" + name).second;
				}

				template <typename T>
				T* resolve(const XAssetType type, T* asset)
				{
					if (!asset || !asset->name)
					{
						return nullptr;
					}

					const std::string name = *asset->name == ',' ? asset->name + 1 : asset->name;
					const auto loaded = static_cast<T*>(db_find_asset(type, name));
					return loaded ? loaded : (*asset->name == ',' ? nullptr : asset);
				}

				void write_json(const std::string& path, const ordered_json& data)
				{
					const auto text = data.dump(4);
					auto file = filesystem::file(path);
					file.open("wb");
					file.write(text.data(), text.size(), 1);
					file.close();
				}

				void dump_image(GfxImage* image)
				{
					image = resolve(ASSET_TYPE_IMAGE, image);
					if (image && first_time(ASSET_TYPE_IMAGE, image->name))
					{
						gfximage::dump(image);
					}
				}

				void dump_material_info(Material* material)
				{
					material = resolve(ASSET_TYPE_MATERIAL, material);
					if (!material || !first_time(ASSET_TYPE_MATERIAL, material->name))
					{
						return;
					}

					ordered_json info;
					info["name"] = material->name;
					info["techset"] = material->techniqueSet && material->techniqueSet->name ? material->techniqueSet->name : "";
					info["gameFlags"] = material->info.gameFlags;
					info["sortKey"] = material->info.sortKey;
					info["surfaceTypeBits"] = material->info.surfaceTypeBits;
					info["materialType"] = material->materialType;
					info["layerCount"] = material->layerCount;
					info["cameraRegion"] = material->cameraRegion;

					auto textures = ordered_json::array();
					for (auto i = 0; i < material->textureCount; i++)
					{
						const auto& texture = material->textureTable[i];
						const auto image = resolve(ASSET_TYPE_IMAGE, texture.image);
						textures.push_back({
							{"nameHash", texture.nameHash},
							{"samplerState", texture.samplerState},
							{"semantic", texture.semantic},
							{"image", image ? image->name : ""},
						});
						dump_image(texture.image);
					}
					info["textures"] = textures;

					auto constants = ordered_json::array();
					for (auto i = 0; i < material->constantCount; i++)
					{
						const auto& constant = material->constantTable[i];
						constants.push_back({
							{"name", std::string(constant.name, strnlen(constant.name, sizeof(constant.name)))},
							{"nameHash", constant.nameHash},
							{"literal", {constant.literal[0], constant.literal[1], constant.literal[2], constant.literal[3]}},
						});
					}
					info["constants"] = constants;

					write_json("i7info/materials/" + std::string(material->name) + ".json", info);
				}

				void dump_model(XModel* model)
				{
					model = resolve(ASSET_TYPE_XMODEL, model);
					if (!model || !first_time(ASSET_TYPE_XMODEL, model->name) || !model->numsurfs)
					{
						return;
					}

					xmodel::dump(model);
					for (auto i = 0; i < model->numLods; i++)
					{
						const auto surfs = resolve(ASSET_TYPE_XMODEL_SURFS, model->lodInfo[i].modelSurfs);
						if (surfs && first_time(ASSET_TYPE_XMODEL_SURFS, surfs->name))
						{
							xsurface::dump(surfs);
						}
					}

					for (auto i = 0; i < model->numsurfs && model->materialHandles; i++)
					{
						dump_material_info(model->materialHandles[i]);
					}
				}

				void dump_models(XModel** models, const unsigned int count)
				{
					for (auto i = 0u; models && i < count; i++)
					{
						dump_model(models[i]);
					}
				}

				void dump_fx(const FxCombinedDef& def)
				{
					if (!def.u.data)
					{
						return;
					}

					if (def.type == FX_COMBINED_VFX)
					{
						const auto vfx = resolve(ASSET_TYPE_VFX, def.u.vfx);
						if (vfx && first_time(ASSET_TYPE_VFX, vfx->name))
						{
							particlesystem::dump(vfx);
						}
						return;
					}

					const auto fx = resolve(ASSET_TYPE_FX, def.u.fx);
					if (fx && first_time(ASSET_TYPE_FX, fx->name))
					{
						fxeffectdef::dump(fx);
					}
				}

				void dump_anim_package(WeaponAnimPackage* package)
				{
					package = resolve(ASSET_TYPE_ANIM_PACKAGE, package);
					if (!package || !first_time(ASSET_TYPE_ANIM_PACKAGE, package->name))
					{
						return;
					}

					weapon_anim_package::dump(package);
					for (auto i = 0; package->anims && i < NUM_WEAP_ANIMS; i++)
					{
						const auto anim = resolve(ASSET_TYPE_XANIMPARTS, package->anims[i]);
						if (anim && first_time(ASSET_TYPE_XANIMPARTS, anim->name))
						{
							xanim::dump(anim);
						}
					}
				}

				std::vector<std::string> sound_names;

				void add_sound(const char* name)
				{
					if (name && *name && std::ranges::find(sound_names, name) == sound_names.end())
					{
						sound_names.emplace_back(name);
					}
				}

				void dump_sfx_package(WeaponSFXPackage* package)
				{
					package = resolve(ASSET_TYPE_SFX_PACKAGE, package);
					if (!package || !first_time(ASSET_TYPE_SFX_PACKAGE, package->name))
					{
						return;
					}

					weapon_sfx_package::dump(package);
					if (!package->sounds)
					{
						return;
					}

					const auto aliases = reinterpret_cast<const char* const*>(package->sounds) + 1;
					for (auto i = 0u; i < sizeof(WeaponSFXPackageSounds) / sizeof(const char*) - 1; i++)
					{
						add_sound(aliases[i]);
					}
				}

				void dump_vfx_package(WeaponVFXPackage* package)
				{
					package = resolve(ASSET_TYPE_VFX_PACKAGE, package);
					if (!package || !first_time(ASSET_TYPE_VFX_PACKAGE, package->name))
					{
						return;
					}

					weapon_vfx_package::dump(package);
					if (!package->vfx)
					{
						return;
					}

					const auto defs = reinterpret_cast<const FxCombinedDef*>(package->vfx);
					for (auto i = 0u; i < sizeof(WeaponVFXPackageDefs) / sizeof(FxCombinedDef); i++)
					{
						dump_fx(defs[i]);
					}
				}

				SndAliasList* find_alias_list(const std::string& name, SndBank*& owner)
				{
					SndAliasList* result{};
					db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
					{
						const auto bank = static_cast<SndBank*>(header);
						for (auto i = 0u; !result && i < bank->aliasCount; i++)
						{
							if (bank->alias[i].aliasName && name == bank->alias[i].aliasName)
							{
								result = &bank->alias[i];
								owner = bank;
							}
						}
					});

					return result;
				}

				std::vector<std::filesystem::path> bank_files(const SndBank* bank)
				{
					std::vector<std::filesystem::path> files;
					const auto zone = bank->zone ? game_files::find_zone(bank->zone) : std::nullopt;
					if (!zone)
					{
						return files;
					}

					auto prefix = zone->parent_path();
					std::string name = bank->zone;
					if (bank->soundLanguage && bank->soundLanguage != "all"s)
					{
						prefix /= bank->soundLanguage;
					}
					if (bank->gameLanguage && bank->gameLanguage != "all"s)
					{
						name = bank->gameLanguage + "_"s + name;
					}

					files.emplace_back(prefix / (name + ".sabl"));
					files.emplace_back(prefix / (name + ".sabs"));
					return files;
				}

				bool dump_sound_asset(SndBank* bank, const SndAlias& alias)
				{
					auto paths = bank_files(bank);
					db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
					{
						for (const auto& path : bank_files(static_cast<SndBank*>(header)))
						{
							if (std::ranges::find(paths, path) == paths.end())
							{
								paths.emplace_back(path);
							}
						}
					});

					for (const auto& path : paths)
					{
						std::ifstream file(path, std::ios::binary);
						SndAssetBankHeader header{};
						if (!file.read(reinterpret_cast<char*>(&header), sizeof(header)))
						{
							continue;
						}

						for (auto i = 0u; i < header.entryCount; i++)
						{
							SndAssetBankEntry entry{};
							file.seekg(header.entryOffset + sizeof(SndAssetBankEntry) * i);
							file.read(reinterpret_cast<char*>(&entry), sizeof(entry));
							if (entry.id != alias.assetId)
							{
								continue;
							}

							if (entry.format != SND_ASSET_FORMAT_FLAC || !entry.size)
							{
								ZONETOOL_WARNING("sound asset %s has format %d and size %u in %s", alias.assetFileName, entry.format,
									entry.size, path.string().data());
								continue;
							}

							std::vector<std::uint8_t> data(entry.size + entry.seekTableSize + entry.hybridPcmSize);
							file.seekg(entry.offset);
							file.read(reinterpret_cast<char*>(data.data()), data.size());
							sound_asset_bank::flac::dump(entry, alias.assetFileName, data.data(), data.size());
							return true;
						}
					}

					return false;
				}

				void dump_sounds(const std::string& weapon_name)
				{
					const auto globals = static_cast<SndGlobals*>(db_find_asset(ASSET_TYPE_SOUND_GLOBALS, "singleton"));
					const auto volmod = [&](const int index)
					{
						return globals && index >= 0 && static_cast<unsigned int>(index) < globals->volmodinfoCount
							? globals->volmodinfo[index].value : 1.0f;
					};

					auto lists = ordered_json::array();
					for (std::size_t n = 0; n < sound_names.size(); n++)
					{
						const auto name = sound_names[n];
						SndBank* bank{};
						const auto list = find_alias_list(name, bank);
						if (!list)
						{
							ZONETOOL_WARNING("sound alias %s is not loaded", name.data());
							continue;
						}

						auto entries = ordered_json::array();
						for (auto i = 0; i < list->count; i++)
						{
							const auto& alias = list->head[i];
							const auto has_audio = alias.assetFileName && *alias.assetFileName && dump_sound_asset(bank, alias);
							if (alias.assetFileName && *alias.assetFileName && !has_audio)
							{
								ZONETOOL_WARNING("sound asset %s of %s is not in the bank files", alias.assetFileName, name.data());
							}

							entries.push_back({
								{"file", has_audio ? alias.assetFileName : ""},
								{"secondary", alias.secondaryAliasName ? alias.secondaryAliasName : ""},
								{"volMin", alias.volMin},
								{"volMax", alias.volMax},
								{"volmod", volmod(alias.volModIndex)},
								{"pitchMin", alias.pitchMin},
								{"pitchMax", alias.pitchMax},
								{"distMin", alias.distMin},
								{"distMax", alias.distMax},
								{"type", alias.flags.type},
								{"looping", alias.flags.looping},
								{"probability", alias.probability},
								{"startDelay", alias.startDelay},
								{"lfePercentage", alias.lfePercentage},
								{"centerPercentage", alias.centerPercentage},
							});
							add_sound(alias.secondaryAliasName);
						}

						lists.push_back({{"name", name}, {"bank", bank->name ? bank->name : ""}, {"aliases", entries}});
					}

					write_json("i7info/sounds/" + weapon_name + ".json", lists);
					sound_names.clear();
				}

				void dump_attachment(WeaponAttachment* attachment)
				{
					attachment = resolve(ASSET_TYPE_ATTACHMENT, attachment);
					if (!attachment || !first_time(ASSET_TYPE_ATTACHMENT, attachment->name))
					{
						return;
					}

					const std::string_view name = attachment->name;
					if (name.starts_with("cos_") || name.starts_with("mod_"))
					{
						return;
					}

					weapon_attachment::dump(attachment);
					dump_model(attachment->worldModelCamo);
					dump_model(attachment->viewModelCamo);
					dump_models(attachment->worldModelVariations, attachment->numModelVariations);
					dump_models(attachment->viewModelVariations, attachment->numModelVariations);
				}

				void dump_icon(Material* material)
				{
					dump_material_info(material);
				}
			}

			void dump(WeaponCompleteDef* asset)
			{
				if (!asset || !first_time(ASSET_TYPE_WEAPON, asset->name))
				{
					return;
				}

				weapon_def::dump(asset);
				const auto def = asset->weapDef;
				if (!def)
				{
					return;
				}

				for (const auto model : {def->gunXModel, def->worldModel, def->handXModel, def->worldClipModel, def->projectileModel,
					def->knifeModel, def->worldKnifeModel, def->rocketModel})
				{
					dump_model(model);
				}

				for (const auto icon : {def->hudIcon, def->pickupIcon, asset->killIcon, asset->dpadIcon})
				{
					dump_icon(icon);
				}

				dump_anim_package(def->szXAnims);
				dump_anim_package(def->szXAnimsRightHanded);
				dump_anim_package(def->szXAnimsLeftHanded);
				dump_sfx_package(def->sfxPackage);
				dump_vfx_package(def->vfxPackage);

				for (auto i = 0; i < 21; i++)
				{
					dump_anim_package(def->animOverrides[i].overrides);
					dump_anim_package(def->animOverrides[i].overridesAlt);
					dump_sfx_package(def->sfxOverrides[i].overrides);
					dump_sfx_package(def->sfxOverrides[i].overridesAlt);
					dump_vfx_package(def->vfxOverrides[i].overrides);
					dump_vfx_package(def->vfxOverrides[i].overridesAlt);
				}

				for (auto i = 0; def->notetrackFXMapValues && i < 16; i++)
				{
					dump_fx(def->notetrackFXMapValues[i]);
				}

				for (auto i = 0u; i < asset->numNotetrackSoundMappings; i++)
				{
					add_sound(SL_ConvertToString(asset->notetrackSoundMapValues[i]));
				}

				const std::pair<WeaponAttachment**, unsigned int> attachment_lists[] =
				{
					{asset->attachments, asset->numAttachments},
					{asset->attachments2, asset->numAttachments2},
					{asset->attachments3, asset->numAttachments3},
					{asset->attachments4, asset->numAttachments4},
					{asset->attachments5, asset->numAttachments5},
					{asset->attachments6, asset->numAttachments6},
				};
				for (const auto& [list, count] : attachment_lists)
				{
					for (auto i = 0u; list && i < count; i++)
					{
						dump_attachment(list[i]);
					}
				}

				dump_sounds(asset->name);
			}
		}
	}
}
