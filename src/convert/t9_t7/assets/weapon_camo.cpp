#include <std_include.hpp>
#include "weapon_camo.hpp"
#include "image.hpp"
#include "material.hpp"

#include <t9/zone/loader.hpp>
#include <utils/flags.hpp>

namespace zonetool::t9::converter::t7::weapon_camo
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto camo_set_count = 64u; // all stock weapon camos

		target::Material* make_material(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* material = allocator.allocate<target::Material>();
			material->info.name = allocator.duplicate_string(name);
			return material;
		}

		target::WeaponCamoBaseMaterial* convert_base_materials(const WeaponCamoEntry& source, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate_array<target::WeaponCamoBaseMaterial>(source.count);
			for (auto i = 0u; i < source.count; i++)
			{
				converted[i].material = make_material(material::dump(source.materials[i]), allocator);
				if (const auto* mask = source.images ? source.images[i] : nullptr; mask && image::dump(mask))
				{
					converted[i].image = allocator.allocate<target::GfxImage>();
					converted[i].image->name = allocator.duplicate_string(xhash_name(mask->name));
				}
			}

			return converted;
		}

		void convert_layer(const WeaponCamoLayer& source, target::WeaponCamoMaterial& converted, utils::memory::allocator& allocator)
		{
			const auto name = material::dump_camo(source.material);
			if (name.empty())
			{
				return;
			}

			converted.flags = source.flags;
			converted.material = make_material(name, allocator);
			std::ranges::copy(source.translation, converted.translation);
			std::ranges::copy(source.scale, converted.scale);
			converted.rotation = source.rotation;
			converted.normalMapBlend = source.normalMapBlend;
			converted.glossMapBlend = source.glossMapBlend;
			converted.detailNormalHeight = 1.0f; // GDT defaults
			std::ranges::fill(converted.detailNormalScale, 8.0f);
		}
	}

	target::WeaponCamo* convert(const WeaponCamo* source, utils::memory::allocator& allocator)
	{
		const auto name = source && !utils::flags::has_flag("no_camos") ? xhash_name(source->name) : std::string{};
		const auto* loaded = !name.empty() ? static_cast<const WeaponCamo*>(db_find_asset(ASSET_TYPE_WEAPONCAMO, name)) : nullptr;
		if (!loaded || !loaded->entryCount || !loaded->entries[0].count)
		{
			return nullptr;
		}

		auto* converted = allocator.allocate<target::WeaponCamo>();
		converted->name = allocator.duplicate_string(name);
		if (!mark_written(target::ASSET_TYPE_WEAPON_CAMO, name))
		{
			return converted;
		}

		converted->camoSetCount = camo_set_count;
		converted->camoSets = allocator.allocate_array<target::WeaponCamoSet>(camo_set_count);
		const auto count = std::min<std::uint64_t>(loaded->entryCount, camo_set_count);
		for (auto i = 0ull; i < count; i++)
		{
			const auto& entry = loaded->entries[i];
			const auto& base = entry.materials ? entry : loaded->entries[0];
			auto& set = converted->camoSets[i];
			set.materialSetCount = 1;
			set.materialSets = allocator.allocate<target::WeaponCamoMaterialSet>();
			set.materialSets->baseMaterialCount = base.count;
			set.materialSets->baseMaterials = convert_base_materials(base, allocator); // the game loads each array inline
			set.materialSets->materialCount = 1;
			convert_layer(entry.layers[0], set.materialSets->materials[0], allocator);
		}

		ZONETOOL_INFO("weapon camo \"%s\": %llu of %llu camos on %u materials", name.data(), count, loaded->entryCount, loaded->entries[0].count);
		write_asset(target::ASSET_TYPE_WEAPON_CAMO, converted, name);
		return converted;
	}
}
