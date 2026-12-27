#include <std_include.hpp>
#include "camo.hpp"
#include "../material.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material.hpp>

#include <utils/cryptography.hpp>
#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::camo
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		struct coat
		{
			const WeaponCamoMaterial* material;
			const WeaponCamoBaseMaterial* base;
		};

		struct twin
		{
			const Material* below;
			std::map<std::uint32_t, coat> coats; // by camo set
			std::optional<coat> pattern; // draws the camos of H1
		};

		std::unordered_map<std::string, std::string> materials;

		const Material* find_material(const Material* asset)
		{
			return asset && asset->name && asset->name[0] == ',' ? stage::find_asset<Material>(ASSET_TYPE_MATERIAL, asset->name + 1) : asset;
		}

		std::vector<std::uint32_t> find_sets(const WeaponCamo* asset)
		{
			const auto* wanted = stage::option("camos");
			const auto names = wanted ? utils::string::split(wanted, '+') : std::vector<std::string>{};
			std::vector<std::uint32_t> sets;
			for (auto i = 0u; i < asset->camoSetCount; i++)
			{
				if (asset->camoSets[i].materialSetCount && (!wanted || std::ranges::contains(names, std::to_string(i))))
				{
					sets.emplace_back(i);
				}
			}

			return sets;
		}

		std::optional<std::uint32_t> find_pattern_set(const WeaponCamo* asset)
		{
			for (auto i = 0u; i < asset->camoSetCount; i++)
			{
				const auto& set = asset->camoSets[i];
				const auto* material = set.materialSetCount && set.materialSets[0].materials ? find_material(set.materialSets[0].materials[0].material) : nullptr;
				const std::string_view techset = material && material->techniqueSet ? material->techniqueSet->name : "";
				if (techset.substr(0, techset.find('#')).ends_with("lit_weapon_camo"))
				{
					return i;
				}
			}

			return std::nullopt;
		}

		std::map<std::string, twin> find_twins(const WeaponCamo* asset, const std::vector<std::uint32_t>& sets, const std::set<std::string>& used)
		{
			std::map<std::string, twin> twins;
			for (const auto set : sets)
			{
				const auto& camo_set = asset->camoSets[set];
				for (const auto& material_set : std::span(camo_set.materialSets, camo_set.materialSetCount))
				{
					for (const auto& base : std::span(material_set.baseMaterials, material_set.baseMaterialCount))
					{
						if (!base.material || !used.contains(base.material->name + (base.material->name[0] == ',' ? 1 : 0)))
						{
							continue;
						}

						auto& entry = twins[stage::material::get_converted_name(base.material)];
						entry.below = base.material;
						if (!entry.coats.try_emplace(set, &material_set.materials[0], &base).second) // the game draws material 0 only (0x14115E310)
						{
							ZONETOOL_WARNING("Camo \"%s\" set %u covers \"%s\" twice", asset->name, set, base.material->name);
						}
					}
				}
			}

			return twins;
		}

		material::weapon_values get_values(const WeaponCamoMaterial& source) // 0x141156730
		{
			const auto angle = source.rotation * 2.0f * std::numbers::pi_v<float>;
			const auto cosine = std::cos(angle), sine = std::sin(angle);
			const std::array rows{cosine * source.scale[0], -sine * source.scale[1], sine * source.scale[0], cosine * source.scale[1]};
			const auto u = source.translation[0] + 0.5f, v = source.translation[1] + 0.5f;
			return
			{
				source.detailStrength, source.detailScale[0], source.detailScale[1], 0.0f,
				source.flags & WEAPON_CAMO_BASE_NORMAL ? source.normalBlend : 0.0f, source.flags & WEAPON_CAMO_BASE_GLOSS ? source.glossBlend : 0.0f, 0.0f, 0.0f,
				1.0f, 0.0f, 0.0f, 0.0f,
				rows[0], rows[1], rows[0] * u + rows[1] * v - 0.5f, static_cast<float>(source.flags),
				rows[2], rows[3], rows[2] * u + rows[3] * v - 0.5f, 0.0f,
			};
		}

		GfxImage* find_image(const Material* base, const std::uint16_t usage)
		{
			const auto textures = std::span(base->textureTable, base->textureCount);
			const auto texture = std::ranges::find_if(textures, [&](const MaterialTextureDef& def) { return def.usage & usage; });
			return texture == textures.end() ? nullptr : texture->image;
		}

		std::vector<MaterialTextureDef> get_textures(const Material* camo, const Material* base, const coat& source)
		{
			struct replacement
			{
				bool enabled;
				std::uint16_t usage;
				GfxImage* image;
			};

			const auto flags = source.material->flags;
			const replacement replacements[]
			{
				{(flags & WEAPON_CAMO_BASE_NORMAL) != 0, MATERIAL_TEXTURE_CAMO_BASE_NORMAL, find_image(base, MATERIAL_TEXTURE_NORMAL)},
				{(flags & WEAPON_CAMO_BASE_OCCLUSION) != 0, MATERIAL_TEXTURE_CAMO_BASE_OCCLUSION, find_image(base, MATERIAL_TEXTURE_OCCLUSION)},
				{(flags & WEAPON_CAMO_BASE_GLOSS) != 0, MATERIAL_TEXTURE_CAMO_BASE_GLOSS, find_image(base, MATERIAL_TEXTURE_GLOSS)},
				{true, MATERIAL_TEXTURE_CAMO_MASK, source.base->image ? source.base->image : find_image(base, MATERIAL_TEXTURE_CAMO_MASK)},
				{source.material->image != nullptr, MATERIAL_TEXTURE_CAMO_DETAIL, source.material->image},
			};

			std::vector<MaterialTextureDef> textures(camo->textureTable, camo->textureTable + camo->textureCount);
			for (const auto& [enabled, usage, image] : replacements)
			{
				for (auto& texture : textures)
				{
					if (enabled && image && (texture.usage & usage) == usage)
					{
						texture.image = image;
					}
				}
			}

			return textures;
		}

		bool use_material(const coat& source, const std::string& name, decltype(material::use_weapon)* convert = material::use_weapon)
		{
			const auto* camo = find_material(source.material->material);
			const auto* base = find_material(source.base->material);
			if (!camo || !base)
			{
				return false;
			}

			auto textures = get_textures(camo, base, source);
			auto composed = *camo;
			composed.textureTable = textures.data();
			return convert(&composed, name, get_values(*source.material));
		}

		void use_templates(const WeaponCamo* asset, const std::vector<std::uint32_t>& sets)
		{
			for (const auto set : sets)
			{
				const auto& material_set = asset->camoSets[set].materialSets[0];
				const auto bases = std::span(material_set.baseMaterials, material_set.baseMaterialCount);
				if (const auto base = std::ranges::find_if(bases, [](const WeaponCamoBaseMaterial& entry) { return entry.material != nullptr; }); base != bases.end())
				{
					use_material({&material_set.materials[0], &*base}, std::format("m/lg_t7camo_{:03}", set + 1), material::use_over_gun);
				}
			}
		}

		std::string get_signature(const twin& source)
		{
			std::string signature;
			for (const auto& [set, coat] : source.coats)
			{
				const auto& material = *coat.material;
				signature += std::format("{}:{}:{}:{}:", set, material.material ? material.material->name : "", material.image ? material.image->name : "", coat.base->image ? coat.base->image->name : "");
				for (const auto value : get_values(material))
				{
					signature += std::format("{:.4f} ", value);
				}
			}

			return signature;
		}

		std::string use_twin(const twin& source, const std::string& name)
		{
			const auto signature = get_signature(source);
			const auto [entry, is_new] = materials.try_emplace(name + signature);
			if (!is_new)
			{
				return entry->second;
			}

			const auto stem = std::format("{}_{:08x}", name.substr(name.find('/') + 1), utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(signature.data()), signature.size()));
			entry->second = std::format("m/{}_camo", stem);
			if (!source.pattern || !use_material(*source.pattern, entry->second, material::use_camo_pattern))
			{
				material::use_invisible(entry->second);
			}
			for (const auto& [set, coat] : source.coats)
			{
				use_material(coat, std::format("m/{}_t7{:02}", stem, set)); // column 10 of the camo row (1.15 0x462B95)
			}

			return entry->second;
		}
	}

	std::vector<xmodel::overlay> use(const WeaponCamo* asset, const std::set<std::string>& used)
	{
		asset = asset && asset->name && asset->name[0] == ',' ? stage::find_asset<WeaponCamo>(ASSET_TYPE_WEAPON_CAMO, asset->name + 1) : asset;
		if (!asset || !asset->camoSets)
		{
			return {};
		}

		if (utils::flags::has_flag("camo_templates"))
		{
			use_templates(asset, find_sets(asset));
			return {};
		}

		auto twins = find_twins(asset, find_sets(asset), used);
		if (const auto set = find_pattern_set(asset))
		{
			for (const auto& [name, twin] : find_twins(asset, {*set}, used))
			{
				auto& target = twins[name];
				target.below = twin.below;
				target.pattern = twin.coats.at(*set);
			}
		}

		std::vector<xmodel::overlay> overlays;
		for (const auto& [name, twin] : twins)
		{
			overlays.emplace_back(twin.below, use_twin(twin, name));
		}

		return overlays;
	}

	void finish()
	{
		materials.clear();
	}
}
