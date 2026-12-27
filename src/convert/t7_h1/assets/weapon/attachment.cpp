#include <std_include.hpp>
#include "attachment.hpp"
#include "thermal.hpp"
#include "trail.hpp"
#include "../sound.hpp"
#include "../weapon.hpp"

#include <h1/assets/weaponattachment.hpp>
#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::attachment
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr auto max_attachments = 64;
		constexpr auto max_uniques = 128;
		constexpr auto max_tags = 32;
		constexpr auto max_changed_tags = 4;
		constexpr auto clip_slot = 4;
		constexpr auto attachment_optic = 1;
		constexpr auto attachment_underbarrel = 2;

		struct gun_attachment
		{
			const WeaponAttachment* asset;
			const WeaponAttachmentUnique* unique;
			const WeaponAttachmentUnique* none;
			const TracerDef* tracer;
		};

		template <typename T>
		const T* find_loaded(const XAssetType type, const T* asset)
		{
			return asset && asset->name && asset->name[0] == ',' ? stage::find_asset<T>(type, asset->name + 1) : asset;
		}

		const WeaponAttachmentUnique* find_unique(const WeaponVariantDef* weapon, const int index)
		{
			for (const auto* reference : std::span(weapon->attachmentUniques, weapon->attachmentUniques ? max_uniques : 0))
			{
				const auto* unique = find_loaded(ASSET_TYPE_ATTACHMENT_UNIQUE, reference);
				if (unique && unique->cosmetics[0].modelAssociation == index && !unique->cosmetics[1].modelAssociation)
				{
					return unique;
				}
			}

			return nullptr;
		}

		std::set<std::string> get_tags(const scr_string_t* tags)
		{
			std::set<std::string> names;
			for (auto i = 0; tags && i < max_tags; i++)
			{
				if (tags[i])
				{
					names.emplace(SL_ConvertToString(static_cast<std::uint32_t>(tags[i])));
				}
			}

			return names;
		}

		bool has_same_clip(const WeaponVariantDef* weapon, const WeaponAttachmentUnique* unique)
		{
			const auto* model = unique->cosmetics[0].viewModels[0].model;
			const auto* clip = weapon->attachViewModels ? weapon->attachViewModels[clip_slot] : nullptr;
			const auto find_name = [](const XModel* asset) { return std::string_view(asset->name + (asset->name[0] == ',' ? 1 : 0)); };
			return model && clip && find_name(model) == find_name(clip);
		}

		std::set<std::string> find_replaced_bones(const WeaponVariantDef* weapon, const WeaponAttachmentUnique* unique)
		{
			std::set<std::string> names;
			for (auto* const* models : {weapon->attachViewModels, weapon->attachWorldModels})
			{
				for (auto slot = 0; models && slot < model_slots; slot++)
				{
					const auto is_replaced = slot == clip_slot ? unique->disableBaseWeaponClip && !has_same_clip(weapon, unique) : unique->disableBaseWeaponAttachment;
					const auto* model = is_replaced ? find_loaded(ASSET_TYPE_XMODEL, models[slot]) : nullptr;
					for (auto i = 0; model && i < model->numBones; i++)
					{
						const auto state = i == 0 ? find_state(models, slot) : xmodel::skeleton::shown::always;
						names.emplace(state == xmodel::skeleton::shown::hip ? xmodel::skeleton::hip_bone : state == xmodel::skeleton::shown::ads ? xmodel::skeleton::ads_bone
							: SL_ConvertToString(static_cast<std::uint32_t>(model->boneNames[i])));
					}
				}
			}

			return names;
		}

		std::set<std::string> find_changed_tags(const WeaponVariantDef* weapon, const WeaponAttachmentUnique* unique)
		{
			auto tags = get_tags(unique->hideTags ? unique->hideTags : weapon->hideTags);
			tags.merge(find_replaced_bones(weapon, unique));
			return tags;
		}

		std::string get_group_name(const std::string& attachment)
		{
			return "tag_" + attachment;
		}

		bool needs_tag_group(const std::set<std::string>& tags, const std::set<std::string>& other)
		{
			return std::ranges::count_if(tags, [&](const std::string& tag) { return !other.contains(tag); }) > max_changed_tags;
		}

		target::scr_string_t* make_tags(const std::string& name, const std::set<std::string>& tags, const std::set<std::string>& other, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<target::scr_string_t>(max_changed_tags);
			auto count = 0u;
			for (const auto& tag : tags)
			{
				if (other.contains(tag))
				{
					continue;
				}

				if (count == max_changed_tags)
				{
					ZONETOOL_WARNING("Attachment \"%s\" changes more than %u tags", name.data(), max_changed_tags);
					break;
				}

				result[count++] = static_cast<target::scr_string_t>(SL_GetString(tag.data()));
			}

			return result;
		}

		class field_list
		{
		public:
			field_list(const target::WeaponDef* base, utils::memory::allocator& allocator)
				: base_(base), allocator_(allocator)
			{
			}

			void set(const target::WAFieldType type, const std::size_t offset, const float value)
			{
				this->add(type, offset, 0, target::FIELD_OP_NUMBER_SET, {.p_float = value});
			}

			void set(const target::WAFieldType type, const std::size_t offset, const std::string& name, const std::uint8_t index = 0)
			{
				this->add(type, offset, index, target::FIELD_OP_STRING_SET, {.string = this->allocator_.duplicate_string(name)});
			}

			void multiply(const target::WAFieldType type, const std::size_t offset, const float value)
			{
				if (value != 1.0f)
				{
					this->add(type, offset, 0, target::FIELD_OP_NUMBER_ADD_MULTIPLY, {.p_float = value}); // stock xmag
				}
			}

			void scale(const std::size_t offset, const float value)
			{
				if (value != 1.0f)
				{
					this->set(target::WAFIELD_TYPE_FLOAT, offset, *this->get<float>(offset) * value);
				}
			}

			void scale_time(const std::size_t offset, const float value)
			{
				const auto time = *this->get<int>(offset);
				if (value != 1.0f && time)
				{
					this->set(target::WAFIELD_TYPE_FLOAT32, offset, std::round(static_cast<float>(time) * value));
				}
			}

			void write(target::WeaponAttachment* result)
			{
				std::ranges::stable_sort(this->fields_, {}, [](const field& entry) { return std::pair(entry.offset, entry.value.index); });
				result->numFields = static_cast<unsigned int>(this->fields_.size());
				result->fields = this->allocator_.allocate_array<target::WAField>(this->fields_.size());
				result->fieldOffsets = this->allocator_.allocate_array<unsigned short>(this->fields_.size());
				for (auto i = 0u; i < this->fields_.size(); i++)
				{
					result->fields[i] = this->fields_[i].value;
					result->fieldOffsets[i] = this->fields_[i].offset;
				}
			}

		private:
			const target::WeaponDef* base_;
			utils::memory::allocator& allocator_;
			std::vector<field> fields_;

			template <typename T>
			const T* get(const std::size_t offset) const
			{
				return reinterpret_cast<const T*>(reinterpret_cast<const char*>(this->base_) + offset);
			}

			void add(const target::WAFieldType type, const std::size_t offset, const std::uint8_t index, const target::WAFieldCode code, const target::WAFieldParm parm)
			{
				auto& entry = this->fields_.emplace_back();
				entry.offset = static_cast<unsigned short>(offset);
				entry.value.index = index;
				entry.value.type = static_cast<unsigned char>(type);
				entry.value.code = static_cast<unsigned char>(code);
				entry.value.parm = parm;
			}
		};

#define OFFSET(__name__) offsetof(target::WeaponDef, __name__)
#define TIME_OFFSET(__name__) (offsetof(target::WeaponDef, stateTimers) + offsetof(target::StateTimers, __name__))

		void convert_values(const WeaponAttachment* asset, field_list& fields)
		{
			fields.multiply(target::WAFIELD_TYPE_FLOAT, OFFSET(maxDamageRange), asset->damageRangeScale);
			fields.multiply(target::WAFIELD_TYPE_FLOAT, OFFSET(minDamageRange), asset->damageRangeScale);
			fields.multiply(target::WAFIELD_TYPE_INT, OFFSET(startAmmo), asset->clipSizeScale);
			fields.multiply(target::WAFIELD_TYPE_INT, OFFSET(maxAmmo), asset->clipSizeScale);
			fields.multiply(target::WAFIELD_TYPE_INT, OFFSET(clipSize), asset->clipSizeScale);
			fields.scale(OFFSET(aimAssistRange), asset->aimAssistRangeScale);
			fields.scale(OFFSET(aimAssistRangeAds), asset->aimAssistRangeAdsScale);
			fields.scale(OFFSET(adsMoveSpeedScale), asset->adsMoveSpeedScale);
			fields.scale(OFFSET(adsViewKickCenterSpeed), asset->adsViewKickCenterSpeedScale);
			fields.scale(OFFSET(adsIdleAmount), asset->adsIdleAmountScale);
			fields.scale(OFFSET(hipSpreadStandMin), asset->hipSpreadMinScale);
			fields.scale(OFFSET(hipSpreadDuckedMin), asset->hipSpreadMinScale);
			fields.scale(OFFSET(hipSpreadProneMin), asset->hipSpreadMinScale);
			fields.scale(OFFSET(hipSpreadStandMax), asset->hipSpreadMaxScale);
			fields.scale(OFFSET(hipSpreadDuckedMax), asset->hipSpreadMaxScale);
			fields.scale(OFFSET(hipSpreadProneMax), asset->hipSpreadMaxScale);
			fields.scale_time(OFFSET(adsTransInTime), asset->adsTransInTimeScale);
			fields.scale_time(OFFSET(adsTransOutTime), asset->adsTransOutTimeScale);
			fields.scale_time(TIME_OFFSET(fireTime), asset->fireTimeScale);
			fields.scale_time(TIME_OFFSET(reloadTime), asset->reloadTimeScale);
			fields.scale_time(TIME_OFFSET(reloadEmptyTime), asset->reloadEmptyTimeScale);
			fields.scale_time(TIME_OFFSET(reloadAddTime), asset->reloadAddTimeScale);
			fields.scale_time(TIME_OFFSET(reloadEmptyAddTime), asset->reloadEmptyAddTimeScale);

			const auto set_changed = [&](const std::size_t offset, const float value, const float unset)
			{
				if (value != unset)
				{
					fields.set(target::WAFIELD_TYPE_FLOAT, offset, value);
				}
			};

			constexpr auto unset_focal_length = 1000.0f;
			if (asset->adsZoom1_focalLength < unset_focal_length)
			{
				fields.set(target::WAFIELD_TYPE_FLOAT, OFFSET(adsZoomFov), weapon::get_zoom_fov(asset->adsZoom1_focalLength));
			}

			set_changed(OFFSET(adsZoomInFrac), asset->adsZoomInFrac, 0.0f);
			set_changed(OFFSET(adsZoomOutFrac), asset->adsZoomOutFrac, 0.0f);
			if (asset->adsSwayOverride)
			{
				constexpr auto unset_sway = -2.0f;
				set_changed(OFFSET(adsSwayMaxAngle), asset->adsSwayMaxAngle, 0.0f);
				set_changed(OFFSET(adsSwayLerpSpeed), asset->adsSwayLerpSpeed, 0.0f);
				set_changed(OFFSET(adsSwayPitchScale), asset->adsSwayPitchScale, unset_sway);
				set_changed(OFFSET(adsSwayYawScale), asset->adsSwayYawScale, unset_sway);
				set_changed(OFFSET(adsSwayHorizScale), asset->adsSwayHorizScale, unset_sway);
				set_changed(OFFSET(adsSwayVertScale), asset->adsSwayVertScale, unset_sway);
			}

			if (asset->silenced)
			{
				fields.set(target::WAFIELD_TYPE_BOOL, OFFSET(silenced), 1.0f);
				fields.set(target::WAFIELD_TYPE_STRING, OFFSET(fireRumble), "silencer_fire"); // stock silencer
			}
		}

		void convert_sounds(const WeaponDef* def, const gun_attachment& gun, field_list& fields)
		{
			const auto shot = weapon::convert_shot_sounds(weapon::find_shot_sounds(gun.unique, gun.none), weapon::find_shot_sounds(def), weapon::get_class_values(def));
			const auto set = [&](const std::size_t offset, const std::string& name)
			{
				if (!name.empty())
				{
					fields.set(target::WAFIELD_TYPE_SOUND, offset, name);
				}
			};

			set(OFFSET(fireSound), shot.world);
			set(OFFSET(fireSoundPlayer), shot.player);
		}

		void convert_effects(const gun_attachment& gun, field_list& fields, utils::memory::allocator& allocator)
		{
			const auto set = [&](const std::size_t offset, FxEffectDef* WeaponAttachmentUnique::* effect)
			{
				const auto* asset = gun.unique->*effect;
				const auto* unchanged = gun.none ? gun.none->*effect : nullptr;
				if (!asset || (unchanged && std::string_view(unchanged->name) == asset->name))
				{
					return;
				}

				if (const auto* converted = weapon::trail::convert_flash(asset, gun.tracer, allocator))
				{
					fields.set(target::WAFIELD_TYPE_FX, offset, converted->name);
				}
			};

			set(OFFSET(viewFlashEffect), &WeaponAttachmentUnique::viewFlashEffect);
			set(OFFSET(worldFlashEffect), &WeaponAttachmentUnique::worldFlashEffect);
		}

		void convert_anims(const gun_attachment& gun, const target::WeaponDef* base, weapon::anim_set& anims, field_list& fields)
		{
			for (auto i = 0; gun.unique->anims && i < NUM_WEAP_ANIMS; i++)
			{
				const auto* name = gun.unique->anims[i];
				const auto slots = name && *name ? weapon::find_slots(i) : std::vector<target::weapAnimFiles_t>{};
				const auto converted = slots.empty() ? "" : weapon::convert_anim(i, name, anims);
				for (const auto slot : slots)
				{
					const auto* current = base->szXAnims[slot];
					if (!converted.empty() && (!current || converted != current->name))
					{
						fields.set(target::WAFIELD_TYPE_ANIM, OFFSET(szXAnims), converted, static_cast<std::uint8_t>(slot));
					}
				}
			}
		}

		void convert_thermal(const gun_attachment& gun, field_list& fields)
		{
			const auto shows_heat = [](const CosmeticVariantModel& entry) { return thermal::has_screen(entry.model) || thermal::has_screen(entry.adsModel); };
			if (std::ranges::any_of(gun.unique->cosmetics[0].viewModels, shows_heat))
			{
				fields.set(target::WAFIELD_TYPE_BOOL, OFFSET(thermalScope), 1.0f);
			}
		}

		void set_dual_wield(field_list& fields)
		{
			fields.set(target::WAFIELD_TYPE_INT, OFFSET(ammoCounterClip), static_cast<float>(target::AMMO_COUNTER_CLIP_SHOTGUN)); // as HMW
			fields.set(target::WAFIELD_TYPE_FLOAT, OFFSET(dualWieldViewModelOffset), 0.0f);
			fields.set(target::WAFIELD_TYPE_BOOL, OFFSET(aimDownSight), 0.0f);
			fields.set(target::WAFIELD_TYPE_BOOL, OFFSET(noDualWield), 0.0f);
		}

#undef OFFSET
#undef TIME_OFFSET

		bool has_bone(const XModel* model, const std::string_view name)
		{
			model = find_loaded(ASSET_TYPE_XMODEL, model);
			return model && std::ranges::any_of(std::span(model->boneNames, model->numBones), [&](const auto bone)
			{
				return name == SL_ConvertToString(static_cast<std::uint32_t>(bone));
			});
		}

		target::XModel* convert_models(const std::string& name, const std::span<const CosmeticVariantModel> sources, const bool keeps_clip, const std::set<std::string>& hidden,
			const WeaponCamo* camo, utils::memory::allocator& allocator)
		{
			std::string root;
			xmodel::additions added{.taken_bones = hidden};
			for (const auto& source : sources.subspan(keeps_clip ? 1 : 0))
			{
				const auto* model = source.model ? source.model : source.adsModel;
				if (!model)
				{
					continue;
				}

				const std::string tag = source.tag && *source.tag ? source.tag : "tag_weapon";
				root = root.empty() ? tag : root;
				if (tag != root && !has_bone(added.parts.front().model, tag))
				{
					ZONETOOL_WARNING("Attachment \"%s\": \"%s\" stands on \"%s\", which its first model does not have", name.data(), model->name, tag.data());
					continue;
				}

				const auto is_swapped = source.model && source.adsModel;
				const xmodel::part part{model, tag == root ? "" : tag, {std::to_array(source.origin), std::to_array(source.angles)}};
				added.parts.emplace_back(part).state = is_swapped ? xmodel::skeleton::shown::hip : xmodel::skeleton::shown::always;
				if (is_swapped)
				{
					added.parts.push_back({source.adsModel, part.bone, part.place, xmodel::skeleton::shown::ads});
				}
			}

			return added.parts.empty() ? nullptr : weapon::convert_attached_model(name, root, added, camo, allocator);
		}

		target::WeaponAttachment* convert(const WeaponVariantDef* weapon, const gun_attachment& gun, const target::WeaponDef* base, weapon::anim_set& anims,
			utils::memory::allocator& allocator)
		{
			const auto name = get_name(weapon, gun.asset);
			auto* result = allocator.allocate<target::WeaponAttachment>();
			result->szInternalName = allocator.duplicate_string(name);
			result->szDisplayName = gun.asset->displayName ? gun.asset->displayName : "";
			result->type = gun.asset->attachmentType == attachment_optic ? target::ATTACHMENT_SCOPE
				: gun.asset->attachmentType == attachment_underbarrel ? target::ATTACHMENT_UNDERBARREL : target::ATTACHMENT_OTHER;

			const auto hidden = get_tags(weapon->hideTags);
			const auto changed = find_changed_tags(weapon, gun.unique);

			const auto& cosmetic = gun.unique->cosmetics[0];
			const auto keeps_clip = has_same_clip(weapon, gun.unique);
			result->viewModels = allocator.allocate_array<target::XModel*>(2);
			result->viewModels[0] = convert_models(name + "_view", cosmetic.viewModels, keeps_clip, changed, gun.unique->camo, allocator);
			result->worldModels = allocator.allocate_array<target::XModel*>(2);
			result->worldModels[0] = convert_models(name + "_world", cosmetic.worldModels, keeps_clip, changed, gun.unique->camo, allocator);

			result->hideTags = make_tags(name, needs_tag_group(changed, hidden) ? std::set{get_group_name(name)} : changed, hidden, allocator);
			result->showTags = make_tags(name, hidden, changed, allocator);

			field_list fields(base, allocator);
			convert_values(gun.asset, fields);
			convert_sounds(weapon->weapDef, gun, fields);
			convert_effects(gun, fields, allocator);
			convert_anims(gun, base, anims, fields);
			convert_thermal(gun, fields);
			fields.write(result);
			return result;
		}
	}

	xmodel::skeleton::shown find_state(XModel* const* models, const int slot)
	{
		constexpr auto scope = 0, ads_scope = 1;
		if (slot > ads_scope || !models[scope] || !models[ads_scope])
		{
			return xmodel::skeleton::shown::always;
		}

		return slot == scope ? xmodel::skeleton::shown::hip : xmodel::skeleton::shown::ads;
	}

	std::string get_name(const WeaponVariantDef* weapon, const WeaponAttachment* asset)
	{
		std::string attachment = std::string_view(asset->name) == "dw" ? "akimbo" : asset->name; // akimbo mode (0x140203845)
		std::string gun = weapon->baseName;
		attachment.resize(std::min(attachment.size(), attachment.find('_')));
		std::erase(gun, '_');
		return attachment + gun;
	}

	std::set<std::string> find_display_names(const WeaponVariantDef* weapon)
	{
		std::set<std::string> names;
		for (auto i = 1; weapon->attachments && i < max_attachments; i++)
		{
			const auto* asset = find_loaded(ASSET_TYPE_ATTACHMENT, weapon->attachments[i]);
			if (asset && asset->displayName)
			{
				names.emplace(asset->displayName);
			}
		}

		return names;
	}

	std::set<std::string> find_hidden_bones(const WeaponVariantDef* weapon)
	{
		auto bones = get_tags(weapon->hideTags);
		for (const auto* reference : std::span(weapon->attachmentUniques, weapon->attachmentUniques ? max_uniques : 0))
		{
			const auto* unique = find_loaded(ASSET_TYPE_ATTACHMENT_UNIQUE, reference);
			if (unique)
			{
				bones.merge(get_tags(unique->hideTags));
				bones.merge(find_replaced_bones(weapon, unique));
			}
		}

		return bones;
	}

	std::map<std::string, std::set<std::string>> find_tag_groups(const WeaponVariantDef* weapon)
	{
		const auto hidden = get_tags(weapon->hideTags);
		std::map<std::string, std::set<std::string>> groups;
		for (auto i = 1; weapon->attachments && i < max_attachments; i++)
		{
			const auto* asset = find_loaded(ASSET_TYPE_ATTACHMENT, weapon->attachments[i]);
			const auto* unique = asset ? find_unique(weapon, asset->attachmentType) : nullptr;
			const auto changed = unique ? find_changed_tags(weapon, unique) : std::set<std::string>{};
			if (needs_tag_group(changed, hidden))
			{
				auto& tags = groups[get_group_name(get_name(weapon, asset))];
				std::ranges::set_difference(changed, hidden, std::inserter(tags, tags.end()));
			}
		}

		return groups;
	}

	target::WeaponAttachment* make_dual_wield(const WeaponVariantDef* weapon, const WeaponAttachment* asset, const target::WeaponDef* base, utils::memory::allocator& allocator)
	{
		auto* result = allocator.allocate<target::WeaponAttachment>();
		result->szInternalName = allocator.duplicate_string(get_name(weapon, asset));
		result->szDisplayName = asset->displayName ? asset->displayName : "";
		result->type = target::ATTACHMENT_OTHER;
		result->viewModels = allocator.allocate_array<target::XModel*>(2);
		result->worldModels = allocator.allocate_array<target::XModel*>(2);
		result->hideTags = allocator.allocate_array<target::scr_string_t>(4);
		result->showTags = allocator.allocate_array<target::scr_string_t>(4);

		field_list fields(base, allocator);
		set_dual_wield(fields);
		fields.write(result);
		return result;
	}

	std::vector<target::WeaponAttachment*> convert(const WeaponVariantDef* weapon, const target::WeaponDef* base, weapon::anim_set& anims,
		utils::memory::allocator& allocator)
	{
		std::vector<target::WeaponAttachment*> converted;
		for (auto i = 1; weapon->attachments && i < max_attachments; i++)
		{
			const auto* asset = find_loaded(ASSET_TYPE_ATTACHMENT, weapon->attachments[i]);
			if (asset && std::string_view(asset->name) == "dw" && weapon::find_dual_wield(weapon))
			{
				auto* attachment = make_dual_wield(weapon, asset, base, allocator);
				target::weapon_attachment::dump(attachment);
				add_csv_row("attachment", attachment->szInternalName);
				converted.emplace_back(allocator.allocate<target::WeaponAttachment>())->szInternalName = attachment->szInternalName;
				continue;
			}

			const auto* unique = asset ? find_unique(weapon, asset->attachmentType) : nullptr;
			if (!asset || !unique)
			{
				continue;
			}

			const std::string_view name = asset->name;
			if (name == "dw" || name.starts_with("dualoptic") || name.starts_with("gmod"))
			{
				ZONETOOL_WARNING("Weapon \"%s\": attachment \"%s\" is not supported", weapon->name, asset->name);
				continue;
			}

			try
			{
				auto* attachment = convert(weapon, {asset, unique, find_unique(weapon, 0), weapon->weapDef->tracerType}, base, anims, allocator);
				target::weapon_attachment::dump(attachment);
				add_csv_row("attachment", attachment->szInternalName);
				converted.emplace_back(allocator.allocate<target::WeaponAttachment>())->szInternalName = attachment->szInternalName;
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Weapon \"%s\": attachment \"%s\" is not converted: %s", weapon->name, asset->name, e.what());
			}
		}

		return converted;
	}
}
