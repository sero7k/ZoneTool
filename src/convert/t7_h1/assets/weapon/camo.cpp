#include <std_include.hpp>
#include "camo.hpp"
#include "../material.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material.hpp>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::camo
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr auto max_layers = 2u;

		struct layer
		{
			const WeaponCamoBaseMaterial* base;
			std::uint32_t index;
			std::string material;
		};

		std::unordered_map<const WeaponCamo*, std::vector<xmodel::overlay>> overlays;
		std::unordered_set<std::string> materials;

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

		std::vector<layer> find_layers(const WeaponCamo* asset, const std::vector<std::uint32_t>& sets)
		{
			std::vector<layer> layers;
			for (const auto set : sets)
			{
				const auto& camo_set = asset->camoSets[set];
				const auto& first = camo_set.materialSets[0];
				for (const auto& base : std::span(first.baseMaterials, first.baseMaterialCount))
				{
					for (auto i = 0u; base.material && i < std::min(camo_set.materialSetCount, max_layers); i++)
					{
						const auto name = stage::material::get_converted_name(base.material) + (i ? std::format("_{}_camo", i + 1) : "_camo");
						if (!std::ranges::contains(layers, name, &layer::material))
						{
							layers.emplace_back(&base, i, name);
						}
					}
				}
			}

			std::ranges::stable_sort(layers, {}, &layer::index);
			return layers;
		}

		material::weapon_values get_values(const WeaponCamoMaterial& source, const std::uint32_t mask_channel)
		{
			const auto angle = source.rotation * 2.0f * std::numbers::pi_v<float>;
			const auto cosine = std::cos(angle), sine = std::sin(angle);
			material::weapon_values values
			{
				source.normalBlend, source.glossBlend, 0.0f, 0.0f,
				0.0f, 0.0f, 0.0f, 0.0f,
				cosine * source.scale[0], -sine * source.scale[0], source.offset[0], static_cast<float>(source.flags),
				sine * source.scale[1], cosine * source.scale[1], source.offset[1], 0.0f,
			};
			values[4 + mask_channel] = 1.0f;
			return values;
		}

		bool use_material(const WeaponCamoMaterial& source, const layer& below, const std::string& name)
		{
			const auto* camo = find_material(source.material);
			const auto* base = find_material(below.base->material);
			if (!camo || !base)
			{
				return false;
			}

			std::vector<MaterialTextureDef> textures(camo->textureTable, camo->textureTable + camo->textureCount);
			const std::pair<const char*, const char*> base_textures[]{{"normalBodyMap", "normalMap"}, {"glossBodyMap", "glossMap"}, {"camoMaskMap", "camoMaskMap"}};
			for (const auto& [slot, texture] : base_textures)
			{
				const auto* placeholder = material::find_texture(camo, slot);
				const auto* replacement = material::find_texture(base, texture);
				if (placeholder && replacement)
				{
					textures[placeholder - camo->textureTable].image = replacement->image;
				}

				if (placeholder && below.base->image && slot == "camoMaskMap"sv)
				{
					textures[placeholder - camo->textureTable].image = below.base->image;
				}
			}

			auto composed = *camo;
			composed.textureTable = textures.data();
			return material::use_weapon(&composed, name, get_values(source, below.index));
		}
	}

	std::vector<xmodel::overlay> use(const WeaponCamo* asset)
	{
		asset = asset && asset->name && asset->name[0] == ',' ? stage::find_asset<WeaponCamo>(ASSET_TYPE_WEAPON_CAMO, asset->name + 1) : asset;
		if (!asset || !asset->camoSets)
		{
			return {};
		}

		const auto [entry, is_new] = overlays.try_emplace(asset);
		if (!is_new)
		{
			return entry->second;
		}

		const auto sets = find_sets(asset);
		for (const auto& below : find_layers(asset, sets))
		{
			entry->second.emplace_back(below.base->material, below.material);
			if (!materials.insert(below.material).second)
			{
				continue;
			}

			material::use_invisible(below.material);
			for (const auto set : sets)
			{
				const auto name = below.material.substr(0, below.material.size() - "_camo"sv.size()) + std::format("_t7{:02}", set); // column 10 of the H1 camo row
				const auto& camo_set = asset->camoSets[set];
				if (below.index >= camo_set.materialSetCount || !use_material(camo_set.materialSets[below.index].materials[0], below, name))
				{
					material::use_invisible(name);
				}
			}
		}

		return entry->second;
	}

	void finish()
	{
		overlays.clear();
		materials.clear();
	}
}
