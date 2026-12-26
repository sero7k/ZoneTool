#include <std_include.hpp>

#include "../include.hpp"
#include "weapon_models.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"

#include <s2/assets/weapon.hpp>

namespace zonetool::s2::converter::h1::weapon_models
{
	namespace
	{
		std::unordered_map<std::string, ordered_json> composites;

		// the scope of a sniper rifle stays an attachment, so that iron sights or another scope can take its place
		bool is_built_in(const WeaponCompleteDef* asset, const unsigned char index)
		{
			if (!index || index > asset->numAttachments || !asset->attachments || !asset->attachments[index - 1])
			{
				return false;
			}

			return asset->weapClass != WEAPCLASS_SNIPER || asset->attachments[index - 1]->type != ATTACHMENT_SCOPE;
		}

		std::unordered_set<unsigned char> default_attachment_indices(const WeaponCompleteDef* asset)
		{
			std::unordered_set<unsigned char> result;
			for (const auto index : asset->defaultAttachments)
			{
				if (is_built_in(asset, index))
				{
					result.insert(index);
				}
			}

			return result;
		}

		std::vector<const WeaponAttachment*> default_attachments(const WeaponCompleteDef* asset)
		{
			std::vector<const WeaponAttachment*> result;
			for (const auto index : asset->defaultAttachments)
			{
				if (is_built_in(asset, index))
				{
					result.emplace_back(asset->attachments[index - 1]);
				}
			}

			return result;
		}

		XAssetType field_asset_type(const unsigned char type)
		{
			switch (type)
			{
			case WAFIELD_TYPE_FX: return ASSET_TYPE_FX;
			case WAFIELD_TYPE_MODEL: return ASSET_TYPE_XMODEL;
			case WAFIELD_TYPE_ANIM: return ASSET_TYPE_XANIM;
			case WAFIELD_TYPE_MATERIAL: return ASSET_TYPE_MATERIAL;
			case WAFIELD_TYPE_SOUND: return ASSET_TYPE_SOUND;
			case WAFIELD_TYPE_TRACER: return ASSET_TYPE_TRACER;
			default: return ASSET_TYPE_COUNT;
			}
		}

		void apply_field(WeaponCompleteDef* weapon, const std::uint16_t offset, const AttachmentField& field, const char* attachment)
		{
			auto* target = reinterpret_cast<std::uint8_t*>(weapon) + offset;
			const auto name = zonetool::s2::weapon_field_name(offset).value_or(std::to_string(offset));

			if (field.index != 0 || offset + sizeof(void*) > sizeof(WeaponCompleteDef))
			{
				ZONETOOL_WARNING("attachment \"%s\": field \"%s\" index %u is not applied", attachment, name.data(), field.index);
				return;
			}

			switch (field.type)
			{
			case WAFIELD_TYPE_BOOL:
				*reinterpret_cast<bool*>(target) = field.value.intValue != 0;
				return;
			case WAFIELD_TYPE_FLOAT:
				if (field.code == WAFIELD_CODE_MULTIPLY)
				{
					*reinterpret_cast<float*>(target) *= field.value.floatValue;
				}
				else if (field.code == WAFIELD_CODE_SET)
				{
					*reinterpret_cast<float*>(target) = field.value.floatValue;
				}
				return;
			case WAFIELD_TYPE_INT:
			case WAFIELD_TYPE_MILLISECONDS:
				if (field.code == WAFIELD_CODE_MULTIPLY)
				{
					auto& value = *reinterpret_cast<int*>(target);
					value = static_cast<int>(std::lround(static_cast<float>(value) * field.value.floatValue));
				}
				else if (field.code == WAFIELD_CODE_SET)
				{
					*reinterpret_cast<int*>(target) = field.value.intValue;
				}
				return;
			case WAFIELD_TYPE_STRING:
				*reinterpret_cast<const char**>(target) = field.value.string;
				return;
			default:
				break;
			}

			const auto type = field_asset_type(field.type);
			if (type == ASSET_TYPE_COUNT)
			{
				ZONETOOL_WARNING("attachment \"%s\": field \"%s\" type %u is not applied", attachment, name.data(), field.type);
				return;
			}

			void* header = nullptr;
			if (field.value.string && *field.value.string)
			{
				header = db_find_x_asset_header_safe(type, field.value.string).data;
				if (!header)
				{
					ZONETOOL_WARNING("attachment \"%s\": field \"%s\" asset \"%s\" is not loaded", attachment, name.data(), field.value.string);
					return;
				}
			}

			*reinterpret_cast<void**>(target) = header;
		}

		bool override_matches(const std::unordered_set<unsigned char>& indices, const unsigned char attachment1, const unsigned char attachment2)
		{
			return attachment1 && indices.contains(attachment1) && (!attachment2 || indices.contains(attachment2));
		}

		void collect_parts(XModel* model, std::vector<XModel*>& parts)
		{
			if (!model)
			{
				return;
			}

			if (!(model->flags & XMODEL_FLAG_VARIANTS))
			{
				parts.emplace_back(model);
				return;
			}

			for (auto i = 0; model->variants && i < model->variantCount; i++)
			{
				collect_parts(model->variants[i].model, parts);
			}
		}

		std::vector<std::string> bone_names(XModel* model)
		{
			std::vector<std::string> result;
			if (!model || (model->flags & XMODEL_FLAG_VARIANTS) || !model->base || !model->base->boneNames)
			{
				return result;
			}

			for (auto i = 0; i < model->base->numBones; i++)
			{
				result.emplace_back(SL_ConvertToString(model->base->boneNames[i]));
			}

			return result;
		}

		zonetool::h1::XModel* build_composite(XModel* model, const std::vector<XModel*>& attachments, utils::memory::allocator& allocator)
		{
			if (!model || !model->name)
			{
				return nullptr;
			}

			std::vector<XModel*> parts;
			collect_parts(model, parts);
			const auto variant_parts = parts.size();
			for (auto* attachment : attachments)
			{
				collect_parts(attachment, parts);
			}

			if (parts.size() == 1)
			{
				xmodel::reference(model);
				return xmodel::is_dumped(model->name) ? reinterpret_cast<zonetool::h1::XModel*>(model) : nullptr;
			}

			auto* base = parts.front();
			xmodel::reference(base);
			if (!base->name || !xmodel::is_dumped(base->name))
			{
				ZONETOOL_WARNING("weapon model \"%s\": base part is not converted", model->name);
				return nullptr;
			}

			auto known = bone_names(base);
			std::vector<XModel*> pending(parts.begin() + 1, parts.end());
			std::vector<std::string> part_names;
			for (auto progress = true; progress && !pending.empty();)
			{
				progress = false;
				for (auto itr = pending.begin(); itr != pending.end();)
				{
					const auto bones = bone_names(*itr);
					if (bones.empty() || std::ranges::find(known, bones.front()) == known.end())
					{
						++itr;
						continue;
					}

					xmodel::reference(*itr);
					if ((*itr)->name && xmodel::is_dumped((*itr)->name))
					{
						part_names.emplace_back((*itr)->name);
						known.insert(known.end(), bones.begin(), bones.end());
					}

					itr = pending.erase(itr);
					progress = true;
				}
			}

			for (auto* part : pending)
			{
				const auto bones = bone_names(part);
				ZONETOOL_WARNING("weapon model \"%s\": part \"%s\" hangs off bone \"%s\" that the gun lacks, not merged",
					model->name, part->name, bones.empty() ? "?" : bones.front().data());
			}

			if (part_names.empty())
			{
				return reinterpret_cast<zonetool::h1::XModel*>(base);
			}

			auto name = std::string(model->name);
			for (auto i = variant_parts; i < parts.size(); i++)
			{
				if (parts[i]->name && std::ranges::find(part_names, parts[i]->name) != part_names.end())
				{
					name += "_"s + parts[i]->name;
				}
			}

			if (name == model->name)
			{
				name += "_full";
			}

			ordered_json data;
			data["base"] = base->name;
			data["parts"] = part_names;
			write_file("xmodel\\"s + name + ".composite.json", data.dump(4));
			add_csv_row("xmodel", name);
			composites[name] = data;

			auto* result = allocator.allocate<zonetool::h1::XModel>();
			result->name = allocator.duplicate_string(name);
			return result;
		}

		std::vector<XModel*> attachment_models(const std::vector<const WeaponAttachment*>& attachments, const bool view)
		{
			std::vector<XModel*> result;
			for (const auto* attachment : attachments)
			{
				auto** models = view ? attachment->viewModels : attachment->worldModels;
				if (models && models[0])
				{
					result.emplace_back(models[0]);
				}
			}

			return result;
		}
	}

	WeaponCompleteDef* apply_default_attachments(const WeaponCompleteDef* asset, utils::memory::allocator& allocator)
	{
		auto* weapon = allocator.allocate<WeaponCompleteDef>();
		*weapon = *asset;

		if (asset->szXAnims)
		{
			weapon->szXAnims = allocator.allocate_array<XAnimParts*>(NUM_WEAP_ANIMS);
			std::memcpy(weapon->szXAnims, asset->szXAnims, sizeof(XAnimParts*) * NUM_WEAP_ANIMS);
		}

		const auto attachments = default_attachments(asset);
		for (const auto* attachment : attachments)
		{
			for (auto i = 0; attachment->fields && attachment->fieldOffsets && i < attachment->fieldCount; i++)
			{
				apply_field(weapon, attachment->fieldOffsets[i], attachment->fields[i], attachment->szInternalName);
			}
		}

		const auto indices = default_attachment_indices(asset);
		for (auto i = 0; weapon->szXAnims && asset->animOverrides && i < asset->numAnimOverrides; i++)
		{
			const auto& entry = asset->animOverrides[i];
			if (!entry.animHand && entry.overrideAnim && entry.animTreeType < NUM_WEAP_ANIMS
				&& override_matches(indices, entry.attachment1, entry.attachment2))
			{
				weapon->szXAnims[entry.animTreeType] = entry.overrideAnim;
			}
		}

		return weapon;
	}

	void finish_weapon(const WeaponCompleteDef* source, const WeaponCompleteDef* asset, zonetool::h1::WeaponDef* weapon,
		utils::memory::allocator& allocator)
	{
		const auto attachments = default_attachments(source);
		if (asset->gunModel && asset->gunModel[0])
		{
			weapon->gunModel[0] = build_composite(asset->gunModel[0], attachment_models(attachments, true), allocator);
		}

		if (asset->worldModel && asset->worldModel[0])
		{
			weapon->worldModel[0] = build_composite(asset->worldModel[0], attachment_models(attachments, false), allocator);
		}
	}

	std::optional<std::string> open_behind_lens(const WeaponCompleteDef* source, const WeaponAttachment* scope, utils::memory::allocator& allocator)
	{
		auto* sight = scope->viewModels ? scope->viewModels[0] : nullptr;
		if (!sight || !sight->base || !sight->base->lodInfo[0].modelSurfs || !source->gunModel || !source->gunModel[0])
		{
			return {};
		}

		xmodel::reference(sight);
		const auto opening = xsurface::find_lens_opening(sight->base->lodInfo[0].modelSurfs->name);
		const auto* gun = build_composite(source->gunModel[0], attachment_models(default_attachments(source), true), allocator);
		if (!opening || !gun || !gun->name || !composites.contains(gun->name))
		{
			return {};
		}

		auto data = composites[gun->name];
		data["sight_opening"] = {opening->center[0], opening->center[1], opening->center[2], opening->radius};
		data["sight"] = sight->name;
		const auto name = gun->name + "_"s + scope->szInternalName;
		write_file("xmodel\\"s + name + ".composite.json", data.dump(4));
		add_csv_row("xmodel", name);
		return name;
	}

	zonetool::h1::XModel* convert_model(XModel* model, utils::memory::allocator& allocator)
	{
		return build_composite(model, {}, allocator);
	}

	std::unordered_set<unsigned char> default_indices(const WeaponCompleteDef* asset)
	{
		return default_attachment_indices(asset);
	}
}
