#include <std_include.hpp>
#include "attachment.hpp"
#include "sound.hpp"
#include "xanim.hpp"

#include <t9/zone/loader.hpp>

namespace zonetool::t9::converter::t7::attachment
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto attached_model_count = 5u;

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

		const char* convert_tag(const scr_string_t tag, utils::memory::allocator& allocator)
		{
			return tag ? allocator.duplicate_string(xanim::get_bone_name(tag)) : "";
		}

		void convert_models(const AttachmentUniqueView& source, target::AttachmentUniqueCosmetic& converted, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(source.viewModels); i++)
			{
				auto& view = converted.viewModels[i];
				view.model = weapon::convert_model(source.viewModels[i].models[0], allocator);
				view.adsModel = weapon::convert_model(source.viewModels[i].models[2], allocator);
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
				const auto slot = attached_model_count - std::size(source.attachViewModels) + i; // the clip is the last one in both games
				converted.attachViewModels[slot] = weapon::convert_model(source.attachViewModels[i].models[0], allocator);
				converted.attachWorldModels[slot] = weapon::convert_model(source.attachWorldModels[i].models[0], allocator);
				converted.attachViewModelTags[slot] = convert_tag(source.attachViewModelTags[i], allocator);
				converted.attachWorldModelTags[slot] = convert_tag(source.attachWorldModelTags[i], allocator);
				std::ranges::copy(source.attachViewModelOrigins[i], converted.attachViewModelOrigins[slot]);
				std::ranges::copy(source.attachViewModelAngles[i], converted.attachViewModelAngles[slot]);
				std::ranges::copy(source.attachWorldModelOrigins[i], converted.attachWorldModelOrigins[slot]);
				std::ranges::copy(source.attachWorldModelAngles[i], converted.attachWorldModelAngles[slot]);
			}
		}

		void convert_sounds(const AttachmentUnique& source, target::WeaponAttachmentUnique& converted, utils::memory::allocator& allocator)
		{
			const auto convert = [&](const char*& field, const XHash alias)
			{
				if (alias.value)
				{
					field = allocator.duplicate_string(sound::add_alias(alias));
				}
			};

			convert(converted.fireSound, source.fireSound);
			convert(converted.fireSoundPlayer, source.fireSoundPlayer);
			convert(converted.lastShotSound, source.lastShotSound);
			convert(converted.lastShotSoundPlayer, source.lastShotSoundPlayer);
			convert(converted.killcamStartFireSound, source.killcamStartFireSound);
			convert(converted.killcamStartFireSoundPlayer, source.killcamStartFireSoundPlayer);
			convert(converted.crackSound, source.crackSound);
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

		target::WeaponAttachmentUnique* convert_unique(const AttachmentUnique& source, const attachment_slot& slot, const target::WeaponAttachmentUnique& neutral,
			const std::string& weapon_name, const weapon_anim::view_rigs& rigs, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate<target::WeaponAttachmentUnique>();
			*converted = neutral;
			const auto name = std::format("au_{}_{}", weapon_name, slot.name);
			converted->name = allocator.duplicate_string(name);
			converted->attachmentType = static_cast<std::int32_t>(slot.target);
			converted->hideTags = weapon::convert_hide_tags(source.hideTags, allocator);
			converted->cosmetics[0].modelAssociation = source.views[0].modelAssociation ? static_cast<std::int32_t>(slot.target) : 0;
			convert_models(source.views[0], converted->cosmetics[0], allocator);
			convert_attached_models(source, *converted, allocator);
			convert_sounds(source, *converted, allocator);
			convert_left_hand(source, *converted);
			converted->viewFlashEffect = weapon::convert_effect(source.effects0[0], allocator);
			converted->worldFlashEffect = weapon::convert_effect(source.effects0[2], allocator);
			converted->adsDofStart = source.adsDofStart;
			converted->adsDofEnd = source.adsDofEnd;
			if (const auto anims = weapon::find_anims(source.anims0); std::ranges::any_of(anims, [](const XAnim* anim) { return anim; }))
			{
				converted->anims = weapon::convert_anims(anims, rigs, allocator);
			}

			write_asset(target::ASSET_TYPE_ATTACHMENT_UNIQUE, converted, name);
			return converted;
		}
	}

	std::vector<used_attachment> find_used(const Weapon& source)
	{
		std::vector<used_attachment> used;
		for (const auto& slot : attachment_slots)
		{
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
}
