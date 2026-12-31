#include <std_include.hpp>
#include "attachment.hpp"
#include "material.hpp"
#include "sound.hpp"
#include "weapon_camo.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

#include <t9/zone/loader.hpp>
#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace zonetool::t9::converter::t7::attachment
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto attached_model_count = 5u;
		constexpr auto unset_focal_length = 300.0f;
		constexpr auto neutral_attachment = "gmod0"; // a stock attachment that changes nothing

		std::size_t get_free_attachment_count() // pool of 128, 87 in use in a match
		{
			static const auto count = std::stoul(utils::flags::get_flag("max_attachments").value_or("36"));
			return count;
		}

		constexpr attachment_slot attachment_slots[] = // BO3 has 43 names, the T9 types without a BO3 name take free ones of the same place
		{
			{0, 0, "none"},
			{1, 1, "acog"},
			{2, 7, "extbarrel"},
			{4, 34, "rf"}, // compensator
			{8, 4, "dualoptic"},
			{10, 6, "dynzoom"}, // elo
			{11, 43, "vzoom"}, // elo2
			{12, 28, "precision"}, // elo3
			{13, 8, "extclip"},
			{15, 10, "fastreload"},
			{17, 21, "grip"},
			{19, 17, "gmod4"}, // handle
			{21, 13, "gmod0"}, // heavy
			{23, 22, "holo"},
			{24, 23, "ir"},
			{25, 15, "gmod2"}, // light
			{27, 14, "gmod1"}, // mixbarrel
			{29, 16, "gmod3"}, // mixbody
			{31, 3, "dualclip"}, // mixclip
			{33, 18, "gmod5"}, // mixhandle
			{35, 11, "fmj"}, // mixmuzzle
			{37, 19, "gmod6"}, // mixstock
			{39, 24, "is"},
			{42, 29, "quickdraw"},
			{44, 32, "reddot"},
			{45, 33, "reflex"},
			{46, 30, "rangefinder"}, // reflex2
			{47, 42, "tacknife"}, // reflex3
			{48, 39, "supply"},
			{49, 26, "mms"}, // scope3x
			{50, 27, "notracer"}, // scope4x
			{51, 41, "swayreduc"},
			{52, 2, "damage"},
			{53, 25, "mk"}, // speedgrip
			{55, 20, "gmod7"},
			{57, 37, "stalker"},
			{59, 38, "steadyaim"},
			{61, 40, "suppressed"},
			{63, 31, "recon"}, // tactical
		};

		std::map<std::string, std::string> shared_attachments; // name of the same numbers

		const char* convert_tag(const scr_string_t tag, utils::memory::allocator& allocator)
		{
			return tag ? allocator.duplicate_string(xanim::get_bone_name(tag)) : "";
		}

		void convert_models(const AttachmentUniqueView& source, const bool infrared, target::AttachmentUniqueCosmetic& converted, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(source.viewModels); i++)
			{
				auto& view = converted.viewModels[i];
				view.model = weapon::convert_model(source.viewModels[i].models[0], allocator);
				view.adsModel = weapon::convert_model(source.viewModels[i].models[2], allocator, xmodel::sight_view::aimed);
				if (infrared && !view.adsModel) // T9 draws the heat picture without a model
				{
					view.adsModel = weapon::convert_model(source.viewModels[i].models[0], allocator, xmodel::sight_view::thermal);
				}

				view.tag = convert_tag(source.viewModelTags[i], allocator);
				std::ranges::copy(source.viewModelOrigins[i], view.origin);
				std::ranges::copy(source.viewModelAngles[i], view.angles);

				auto& world = converted.worldModels[i];
				world.model = weapon::convert_model(source.worldModels[i].models[0], allocator);
				world.tag = convert_tag(source.worldModelTags[i], allocator);
				std::ranges::copy(source.worldModelOrigins[i], world.origin);
				std::ranges::copy(source.worldModelAngles[i], world.angles);
			}
		}

		void convert_attached_models(const AttachmentUnique& source, target::WeaponAttachmentUnique& converted, utils::memory::allocator& allocator)
		{
			converted.disableBaseWeaponAttachment = source.disableBaseWeaponAttachment;
			converted.disableBaseWeaponClip = source.disableBaseWeaponClip;
			if (std::ranges::none_of(source.attachViewModels, [](const AttachmentModelPair& pair) { return pair.models[0]; }))
			{
				return;
			}

			converted.attachViewModels = allocator.allocate_array<target::XModel*>(attached_model_count);
			converted.attachWorldModels = allocator.allocate_array<target::XModel*>(attached_model_count);
			converted.attachViewModelTags = allocator.allocate_array<const char*>(attached_model_count);
			converted.attachWorldModelTags = allocator.allocate_array<const char*>(attached_model_count);
			std::fill_n(converted.attachViewModelTags, attached_model_count, "");
			std::fill_n(converted.attachWorldModelTags, attached_model_count, "");
			for (auto i = 0u; i < std::size(source.attachViewModels); i++)
			{
				const auto slot = weapon::attached_model_slots[i];
				converted.attachViewModels[slot] = weapon::convert_model(source.attachViewModels[i].models[0], allocator, i == 1 ? xmodel::sight_view::aimed : xmodel::sight_view::hip);
				converted.attachWorldModels[slot] = weapon::convert_model(source.attachWorldModels[i].models[0], allocator);
				converted.attachViewModelTags[slot] = convert_tag(source.attachViewModelTags[i], allocator);
				converted.attachWorldModelTags[slot] = convert_tag(source.attachWorldModelTags[i], allocator);
				std::ranges::copy(source.attachViewModelOrigins[i], converted.attachViewModelOrigins[slot]);
				std::ranges::copy(source.attachViewModelAngles[i], converted.attachViewModelAngles[slot]);
				std::ranges::copy(source.attachWorldModelOrigins[i], converted.attachWorldModelOrigins[slot]);
				std::ranges::copy(source.attachWorldModelAngles[i], converted.attachWorldModelAngles[slot]);
			}
		}

		struct sound_field
		{
			XHash AttachmentUnique::* source;
			const char* target::WeaponAttachmentUnique::* target;
			std::uint32_t override_bit;
		};

		constexpr sound_field sound_fields[] =
		{
			{&AttachmentUnique::fireSound, &target::WeaponAttachmentUnique::fireSound, target::ATTACHMENT_SOUND_FIRE},
			{&AttachmentUnique::fireSoundPlayer, &target::WeaponAttachmentUnique::fireSoundPlayer, target::ATTACHMENT_SOUND_FIRE_PLAYER},
			{&AttachmentUnique::fireBurstSound, &target::WeaponAttachmentUnique::fireBurstSound, target::ATTACHMENT_SOUND_FIRE_BURST},
			{&AttachmentUnique::fireBurstSoundPlayer, &target::WeaponAttachmentUnique::fireBurstSoundPlayer, target::ATTACHMENT_SOUND_FIRE_BURST_PLAYER},
			{&AttachmentUnique::loopFireSound, &target::WeaponAttachmentUnique::loopFireSound, target::ATTACHMENT_SOUND_LOOP_FIRE},
			{&AttachmentUnique::loopFireSoundPlayer, &target::WeaponAttachmentUnique::loopFireSoundPlayer, target::ATTACHMENT_SOUND_LOOP_FIRE_PLAYER},
			{&AttachmentUnique::loopFireEndSound, &target::WeaponAttachmentUnique::loopFireEndSound, target::ATTACHMENT_SOUND_LOOP_FIRE_END},
			{&AttachmentUnique::loopFireEndSoundPlayer, &target::WeaponAttachmentUnique::loopFireEndSoundPlayer, target::ATTACHMENT_SOUND_LOOP_FIRE_END_PLAYER},
			{&AttachmentUnique::killcamStartFireSound, &target::WeaponAttachmentUnique::killcamStartFireSound, target::ATTACHMENT_SOUND_KILLCAM_START_FIRE},
			{&AttachmentUnique::killcamStartFireSoundPlayer, &target::WeaponAttachmentUnique::killcamStartFireSoundPlayer, target::ATTACHMENT_SOUND_KILLCAM_START_FIRE_PLAYER},
			{&AttachmentUnique::crackSound, &target::WeaponAttachmentUnique::crackSound, target::ATTACHMENT_SOUND_CRACK},
		};

		struct attachment_overrides
		{
			std::uint32_t sounds;
			std::uint32_t effects;
		};

		bool is_suppressor(const attachment_slot& slot)
		{
			return slot.name == "suppressed"sv;
		}

		void convert_flash(const Weapon& weapon, const AttachmentUnique& source, const attachment_slot& slot, target::WeaponAttachmentUnique& converted, utils::memory::allocator& allocator)
		{
			const auto convert = [&](const std::uint32_t weapon_gas, const std::uint32_t gas) // the order of the three slots is the same in both views
			{
				const auto* smoke = source.effects0[gas + 1] ? source.effects0[gas + 1] : weapon.effects0[weapon_gas + 1];
				const auto* first = source.effects0[gas] ? source.effects0[gas] : weapon.effects0[weapon_gas];
				return weapon::convert_flash({is_suppressor(slot) ? nullptr : first, weapon::find_third_flash(weapon, weapon_gas + 2), smoke}, allocator); // sub_7FF6DD0737A0
			};

			if (converted.effectOverrides & target::ATTACHMENT_EFFECT_VIEW_FLASH)
			{
				converted.viewFlashEffect = convert(WEAPON_EFFECT_VIEW_GAS, ATTACHMENT_UNIQUE_EFFECT_VIEW_GAS);
			}

			if (converted.effectOverrides & target::ATTACHMENT_EFFECT_WORLD_FLASH)
			{
				converted.worldFlashEffect = convert(WEAPON_EFFECT_WORLD_GAS, ATTACHMENT_UNIQUE_EFFECT_WORLD_GAS);
			}
		}

		attachment_overrides find_overrides(const AttachmentUnique& source, const attachment_slot& slot, const AttachmentUnique* base)
		{
			attachment_overrides overrides{};
			for (const auto& field : sound_fields)
			{
				const auto value = (source.*field.source).value;
				if (value && (!base || value != (base->*field.source).value))
				{
					overrides.sounds |= field.override_bit;
				}
			}

			if (is_suppressor(slot) || source.effects0[ATTACHMENT_UNIQUE_EFFECT_VIEW_GAS] || source.effects0[ATTACHMENT_UNIQUE_EFFECT_VIEW_SMOKE])
			{
				overrides.effects |= target::ATTACHMENT_EFFECT_VIEW_FLASH;
			}

			if (is_suppressor(slot) || source.effects0[ATTACHMENT_UNIQUE_EFFECT_WORLD_GAS] || source.effects0[ATTACHMENT_UNIQUE_EFFECT_WORLD_SMOKE])
			{
				overrides.effects |= target::ATTACHMENT_EFFECT_WORLD_FLASH;
			}

			return overrides;
		}

		void convert_sounds(const AttachmentUnique& source, target::WeaponAttachmentUnique& converted, utils::memory::allocator& allocator)
		{
			for (const auto& field : sound_fields)
			{
				converted.*field.target = "";
				if (converted.soundOverrides & field.override_bit)
				{
					converted.*field.target = allocator.duplicate_string(sound::add_alias(source.*field.source, false, xhash_name(source.name)));
				}
			}
		}

		void convert_left_hand(const AttachmentUnique& source, target::WeaponAttachmentUnique& converted)
		{
			converted.overrideLeftHandIK = source.overrideLeftHandIK;
			converted.overrideLeftHandProneIK = source.overrideLeftHandProneIK;
			std::ranges::copy(source.ikLeftHandOffset, converted.ikLeftHandOffset);
			std::ranges::copy(source.ikLeftHandRotation, converted.ikLeftHandRotation);
			std::ranges::copy(source.ikLeftHandProneOffset, converted.ikLeftHandProneOffset);
			std::ranges::copy(source.ikLeftHandProneRotation, converted.ikLeftHandProneRotation);
		}

		using source_floats = float (Attachment::*)[6];
		using target_float = float target::WeaponAttachment::*;

		constexpr std::pair<float Attachment::*, target_float> scale_fields[] =
		{
			{&Attachment::adsFlinchScalar, &target::WeaponAttachment::adsFlinchScalar},
			{&Attachment::adsFiringFlinchScalar, &target::WeaponAttachment::adsFiringFlinchScalar},
			{&Attachment::adsTurnRateScalar, &target::WeaponAttachment::adsTurnRateScalar},
			{&Attachment::adsZoomInFrac, &target::WeaponAttachment::adsZoomInFrac},
			{&Attachment::adsZoomOutFrac, &target::WeaponAttachment::adsZoomOutFrac},
			{&Attachment::adsTransInTimeScale, &target::WeaponAttachment::adsTransInTimeScale},
			{&Attachment::adsTransOutTimeScale, &target::WeaponAttachment::adsTransOutTimeScale},
			{&Attachment::adsIdleAmountScale, &target::WeaponAttachment::adsIdleAmountScale},
			{&Attachment::adsScopeBlurAmount, &target::WeaponAttachment::adsScopeBlurAmount},
			{&Attachment::adsScopeBlurStart, &target::WeaponAttachment::adsScopeBlurStart},
			{&Attachment::adsMoveSpeedScale, &target::WeaponAttachment::adsMoveSpeedScale},
			{&Attachment::adsFiringSpeedScale, &target::WeaponAttachment::adsFiringSpeedScale},
			{&Attachment::hipSpreadMinScale, &target::WeaponAttachment::hipSpreadMinScale},
			{&Attachment::hipSpreadMaxScale, &target::WeaponAttachment::hipSpreadMaxScale},
			{&Attachment::fireTimeScale, &target::WeaponAttachment::fireTimeScale},
			{&Attachment::burstDelayTimeScale, &target::WeaponAttachment::burstDelayTimeScale},
			{&Attachment::reloadTimeScale, &target::WeaponAttachment::reloadTimeScale},
			{&Attachment::reloadEmptyTimeScale, &target::WeaponAttachment::reloadEmptyTimeScale},
			{&Attachment::reloadAddTimeScale, &target::WeaponAttachment::reloadAddTimeScale},
			{&Attachment::reloadEmptyAddTimeScale, &target::WeaponAttachment::reloadEmptyAddTimeScale},
			{&Attachment::reloadQuickTimeScale, &target::WeaponAttachment::reloadQuickTimeScale},
			{&Attachment::reloadQuickEmptyTimeScale, &target::WeaponAttachment::reloadQuickEmptyTimeScale},
			{&Attachment::reloadQuickAddTimeScale, &target::WeaponAttachment::reloadQuickAddTimeScale},
			{&Attachment::reloadQuickEmptyAddTimeScale, &target::WeaponAttachment::reloadQuickEmptyAddTimeScale},
			{&Attachment::clipSizeScale, &target::WeaponAttachment::clipSizeScale},
			{&Attachment::damageRangeScale, &target::WeaponAttachment::damageRangeScale},
			{&Attachment::adsSwayMaxAngle, &target::WeaponAttachment::adsSwayMaxAngle},
			{&Attachment::adsSwayLerpSpeed, &target::WeaponAttachment::adsSwayLerpSpeed},
			{&Attachment::adsSwayTransitionLerpSpeed, &target::WeaponAttachment::adsSwayTransitionLerpSpeed},
			{&Attachment::adsSwayPitchScale, &target::WeaponAttachment::adsSwayPitchScale},
			{&Attachment::adsSwayYawScale, &target::WeaponAttachment::adsSwayYawScale},
			{&Attachment::adsSwayHorizScale, &target::WeaponAttachment::adsSwayHorizScale},
			{&Attachment::adsSwayVertScale, &target::WeaponAttachment::adsSwayVertScale},
		};

		constexpr std::pair<source_floats, std::array<target_float, 6>> damage_fields[] = // one for each damage step
		{
			{&Attachment::damageScales, {&target::WeaponAttachment::damageScale1, &target::WeaponAttachment::damageScale2, &target::WeaponAttachment::damageScale3, &target::WeaponAttachment::damageScale4, &target::WeaponAttachment::damageScale5, &target::WeaponAttachment::damageScale6}},
			{&Attachment::damageRangeScales, {&target::WeaponAttachment::damageRangeScale1, &target::WeaponAttachment::damageRangeScale2, &target::WeaponAttachment::damageRangeScale3, &target::WeaponAttachment::damageRangeScale4, &target::WeaponAttachment::damageRangeScale5, &target::WeaponAttachment::damageRangeScale6}},
			{&Attachment::multishotBaseDamageScales, {&target::WeaponAttachment::multishotBaseDamageScale1, &target::WeaponAttachment::multishotBaseDamageScale2, &target::WeaponAttachment::multishotBaseDamageScale3, &target::WeaponAttachment::multishotBaseDamageScale4, &target::WeaponAttachment::multishotBaseDamageScale5, &target::WeaponAttachment::multishotBaseDamageScale6}},
			{&Attachment::multishotBaseDamageRangeScales, {&target::WeaponAttachment::multishotBaseDamageRangeScale1, &target::WeaponAttachment::multishotBaseDamageRangeScale2, &target::WeaponAttachment::multishotBaseDamageRangeScale3, &target::WeaponAttachment::multishotBaseDamageRangeScale4, &target::WeaponAttachment::multishotBaseDamageRangeScale5, &target::WeaponAttachment::multishotBaseDamageRangeScale6}},
		};

		std::string get_numbers(const target::WeaponAttachment& attachment)
		{
			const auto* begin = reinterpret_cast<const char*>(&attachment.attachmentType);
			return {begin, reinterpret_cast<const char*>(&attachment + 1)};
		}

		target::WeaponAttachment* share(target::WeaponAttachment& converted, const attachment_slot& slot, utils::memory::allocator& allocator) // the BO3 pool holds 128
		{
			const auto numbers = get_numbers(converted);
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_ATTACHMENT))
			{
				const auto* stock = static_cast<const target::WeaponAttachment*>(header);
				if (stock->name && stock->name[0] != ',' && get_numbers(*stock) == numbers)
				{
					converted.name = stock->name;
					return &converted;
				}
			}

			if (const auto found = shared_attachments.find(numbers); found != shared_attachments.end())
			{
				converted.name = allocator.duplicate_string(found->second);
				return &converted;
			}

			if (shared_attachments.size() >= get_free_attachment_count())
			{
				ZONETOOL_WARNING("attachment \"%s\": BO3 has no room for more than %zu new attachments", slot.name, get_free_attachment_count());
				return nullptr;
			}

			const auto name = std::format("t9_{}_{:08x}", slot.name, static_cast<std::uint32_t>(xhash(numbers).value));
			shared_attachments.emplace(numbers, name);
			converted.name = allocator.duplicate_string(name);
			write_asset(target::ASSET_TYPE_ATTACHMENT, &converted, name);
			return &converted;
		}

		float get_center_speed_scale(const Attachment& source) // TODO: the sideways kick, BO3 has one scale for both axes
		{
			const auto kick = (source.kickScale > 0.0f ? source.kickScale : 1.0f) * (source.kickPitchScale > 0.0f ? source.kickPitchScale : 1.0f);
			return 1.0f / kick;
		}

		target::WeaponAttachment* convert_tunables(const Attachment& source, const attachment_slot& slot, const target::WeaponAttachment& neutral, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate<target::WeaponAttachment>();
			*converted = neutral;
			converted->attachmentType = static_cast<std::int32_t>(slot.target);
			for (const auto& [source_field, target_field] : scale_fields)
			{
				converted->*target_field = source.*source_field;
			}

			for (const auto& [source_field, target_fields] : damage_fields)
			{
				for (auto i = 0u; i < target_fields.size(); i++)
				{
					converted->*target_fields[i] = (source.*source_field)[i];
				}
			}

			if (source.adsZoom1_focalLength != unset_focal_length)
			{
				converted->adsZoom1_focalLength = source.adsZoom1_focalLength;
				converted->adsZoom1_fStop = source.adsZoom1_fStop;
				converted->adsZoom2_focalLength = source.adsZoom2_focalLength;
				converted->adsZoom2_fStop = source.adsZoom2_fStop;
				converted->adsZoom3_focalLength = source.adsZoom3_focalLength;
				converted->adsZoom3_fStop = source.adsZoom3_fStop;
			}

			converted->adsViewKickCenterSpeedScale = get_center_speed_scale(source);
			converted->silenced = source.silenced;
			converted->dualMag = source.dualMag;
			converted->laserSight = source.laserSight;
			converted->infrared = source.infrared;
			converted->adsSwayOverride = source.adsSwayOverride;
			converted->clipSize = source.clipSize;
			return share(*converted, slot, allocator);
		}

		target::LaserDef* convert_laser(const Laser* source, utils::memory::allocator& allocator)
		{
			const auto name = source ? xhash_name(source->name) : std::string{};
			const auto* loaded = source ? static_cast<const Laser*>(db_find_asset(ASSET_TYPE_LASER, name)) : nullptr;
			if (!loaded || !loaded->material)
			{
				return nullptr;
			}

			auto* converted = allocator.allocate<target::LaserDef>();
			converted->name = allocator.duplicate_string(name);
			std::ranges::copy(loaded->beam, converted->beam);
			std::ranges::copy(loaded->dot, converted->dot);
			converted->effect = weapon::convert_effect(loaded->effect, allocator);
			converted->material = allocator.allocate<target::Material>();
			converted->material->info.name = allocator.duplicate_string(material::dump_effect(loaded->material, {{1.0f, 1.0f, 1.0f}, std::nullopt, material::effect_shape::line}));
			if (mark_written(target::ASSET_TYPE_LASER, name))
			{
				write_asset(target::ASSET_TYPE_LASER, converted, name);
			}

			return converted;
		}

		void set_anims(const AttachmentUnique& source, target::WeaponAttachmentUnique& converted, const weapon_anim::view_rigs& rigs, utils::memory::allocator& allocator)
		{
			converted.anims = weapon::convert_anims(weapon::find_anims(source.anims0), rigs, allocator);
			for (auto i = 0u; i < std::size(converted.animOverrides) * 8; i++)
			{
				if (i < weapon::target_anim_count && *converted.anims[i])
				{
					converted.animOverrides[i / 8] |= 1 << (i % 8);
				}
			}
		}

		target::WeaponAttachmentUnique* convert_unique(const Weapon& weapon, const AttachmentUnique& source, const attachment_slot& slot, const target::WeaponAttachmentUnique& neutral,
			const attachment_overrides& overrides, const bool infrared, const std::string& weapon_name, const weapon_anim::view_rigs& rigs, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate<target::WeaponAttachmentUnique>();
			*converted = neutral;
			converted->soundOverrides = overrides.sounds;
			converted->effectOverrides = overrides.effects;
			const auto name = std::format("au_{}_{}", weapon_name, slot.name);
			converted->name = allocator.duplicate_string(name);
			converted->attachmentType = static_cast<std::int32_t>(slot.target);
			converted->hideTags = weapon::convert_hide_tags(source.hideTags, allocator);
			converted->cosmetics[0].modelAssociation = source.views[0].modelAssociation ? static_cast<std::int32_t>(slot.target) : 0;
			convert_models(source.views[0], infrared, converted->cosmetics[0], allocator);
			convert_attached_models(source, *converted, allocator);
			convert_sounds(source, *converted, allocator);
			convert_left_hand(source, *converted);
			converted->viewFlashEffect = nullptr;
			converted->worldFlashEffect = nullptr;
			if (slot.target)
			{
				convert_flash(weapon, source, slot, *converted, allocator);
			}

			converted->adsDofStart = source.adsDofStart;
			converted->adsDofEnd = source.adsDofEnd;
			converted->camo = weapon_camo::convert(source.camo, allocator);
			converted->laserType = convert_laser(source.lasers[0], allocator);
			converted->laserTypeWorld = convert_laser(source.lasers[2], allocator);
			std::ranges::copy(source.viewFlashOffsets[0], converted->viewFlashOffset);
			std::ranges::copy(source.worldFlashOffsets[0], converted->worldFlashOffset);
			set_anims(source, *converted, rigs, allocator);
			write_asset(target::ASSET_TYPE_ATTACHMENT_UNIQUE, converted, name);
			return converted;
		}
	}

	std::vector<used_attachment> find_used(const Weapon& source)
	{
		std::vector<used_attachment> used;
		const auto wanted = utils::string::split(utils::flags::get_flag("attachments").value_or(""), '+');
		for (const auto& slot : attachment_slots)
		{
			if (utils::flags::has_flag("attachments") && std::ranges::find(wanted, slot.name) == wanted.end())
			{
				continue;
			}

			const auto* unique = source.attachmentUniques ? source.attachmentUniques[slot.source] : nullptr;
			const auto* tunables = source.attachments ? source.attachments[slot.source] : nullptr;
			unique = unique ? static_cast<const AttachmentUnique*>(db_find_asset(ASSET_TYPE_ATTACHMENTUNIQUE, xhash_name(unique->name))) : nullptr;
			tunables = tunables ? static_cast<const Attachment*>(db_find_asset(ASSET_TYPE_ATTACHMENT, xhash_name(tunables->name))) : nullptr;
			if (unique && tunables)
			{
				used.push_back({unique, tunables, &slot});
			}
		}

		return used;
	}

	std::vector<const XModel*> find_view_models(const std::vector<used_attachment>& attachments)
	{
		std::vector<const XModel*> models;
		for (const auto& attachment : attachments)
		{
			for (const auto& set : attachment.unique->views[0].viewModels)
			{
				models.insert(models.end(), {set.models[0], set.models[2]});
			}

			for (const auto& pair : attachment.unique->attachViewModels)
			{
				models.push_back(pair.models[0]);
			}
		}

		return models;
	}

	void convert(const Weapon& weapon, const std::vector<used_attachment>& attachments, const weapon_anim::view_rigs& rigs, target::WeaponVariantDef& converted, utils::memory::allocator& allocator)
	{
		const auto* neutral_unique = converted.attachmentUniques[0];
		if (!neutral_unique) // stock launchers and knives
		{
			return;
		}

		const auto* neutral = material::find_stock_asset<target::WeaponAttachment>(target::ASSET_TYPE_ATTACHMENT, xhash(neutral_attachment));
		if (!neutral || !neutral_unique->altWeapon || !neutral_unique->DualWieldWeapon)
		{
			ZONETOOL_WARNING("weapon \"%s\": no neutral BO3 attachment", converted.name);
			return;
		}

		const auto base = std::ranges::find_if(attachments, [](const used_attachment& used) { return !used.slot->target; });
		const auto* base_unique = base != attachments.end() ? base->unique : nullptr;
		attachment_overrides all{}; // the base attachment has the bits of all
		for (const auto& used : attachments)
		{
			const auto overrides = find_overrides(*used.unique, *used.slot, base_unique);
			all.sounds |= overrides.sounds;
			all.effects |= overrides.effects;
		}

		for (const auto& [unique, tunables, slot] : attachments)
		{
			auto* attachment = slot->target ? convert_tunables(*tunables, *slot, *neutral, allocator) : converted.attachments[0];
			if (attachment)
			{
				converted.attachments[slot->target] = attachment;
				converted.attachmentUniques[slot->target] = convert_unique(weapon, *unique, *slot, *neutral_unique, slot->target ? find_overrides(*unique, *slot, base_unique) : all, tunables->infrared, converted.baseName, rigs, allocator);
			}
		}

		ZONETOOL_INFO("weapon \"%s\": %zu attachments", converted.name, attachments.size());
	}
}
