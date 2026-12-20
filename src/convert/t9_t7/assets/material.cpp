#include <std_include.hpp>
#include "converter.hpp"

#include <t7/zone/loader.hpp>

namespace zonetool::t9::converter::t7::material
{
	namespace
	{
		namespace target = zonetool::t7;

		std::filesystem::path bo3_folder;
		std::vector<std::unique_ptr<target::loaded_zone>> donor_zones;
		std::unordered_map<std::string, const target::Material*> donors;

		std::string strip_reference(const char* name)
		{
			return name && name[0] == ',' ? name + 1 : (name ? name : "");
		}

		void load_donors()
		{
			if (!donor_zones.empty())
			{
				return;
			}

			for (const auto* zone_name : {"core_common", "mp_common", "mp_nuketown_x"})
			{
				const auto path = bo3_folder / "zone" / std::format("{}.ff", zone_name);
				if (!std::filesystem::exists(path))
				{
					continue;
				}

				auto zone = target::load_zone(path);
				for (const auto& asset : zone->assets)
				{
					if (asset.type != target::ASSET_TYPE_MATERIAL)
					{
						continue;
					}

					const auto* material = static_cast<const target::Material*>(asset.header);
					if (!material->techniqueSet || !material->textureTable || !material->textureCount)
					{
						continue;
					}

					auto& donor = donors[strip_reference(material->techniqueSet->name)];
					if (!donor || material->textureCount > donor->textureCount)
					{
						donor = material;
					}
				}

				donor_zones.emplace_back(std::move(zone));
			}
		}

		bool has_emissive_map(const Material* asset)
		{
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				if (asset->textureTable[i].slot == TEXTURE_SLOT_EMISSIVE_MAP)
				{
					return true;
				}
			}

			return false;
		}

		const char* get_donor_techset(const Material* asset) // TODO: stock BO3 techsets, convert natively
		{
			return has_emissive_map(asset) ? "mc/lit_emissive#e6142445" : "mc/lit#e6142445";
		}

		const char* get_world_donor_techset(const world_list list) // TODO: stock BO3 techsets, convert natively
		{
			switch (list)
			{
			case world_list::decal:
				return "wc/lit_decal#882572b8";
			case world_list::forward:
				return "wc/lit_emissive#882572b8";
			case world_list::trans:
				return "wc/glass#882572b8";
			default:
				return "wc/lit#882572b8";
			}
		}

		const MaterialTextureDef* find_texture(const Material* asset, const std::uint32_t slot)
		{
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				if (static_cast<std::uint32_t>(asset->textureTable[i].slot) == slot && asset->textureTable[i].image)
				{
					return &asset->textureTable[i];
				}
			}

			return nullptr;
		}

		zonetool::t7::GfxImageSemantic get_semantic(const std::uint32_t slot)
		{
			switch (slot)
			{
			case TEXTURE_SLOT_COLOR_MAP:
				return zonetool::t7::IMG_SEMANTIC_DIFFUSE_MAP;
			case TEXTURE_SLOT_NORMAL_MAP:
				return zonetool::t7::IMG_SEMANTIC_NORMAL_MAP;
			case TEXTURE_SLOT_AO_MAP:
				return zonetool::t7::IMG_SEMANTIC_OCCLUSION_MAP;
			case TEXTURE_SLOT_SPEC_COLOR_MAP:
				return zonetool::t7::IMG_SEMANTIC_SPECULAR_MAP;
			default:
				return zonetool::t7::IMG_SEMANTIC_UNKNOWN;
			}
		}

		template <typename T>
		T* make_reference(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* reference = allocator.allocate<T>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}

		const Material* resolve(const Material* asset)
		{
			if (asset->techniqueSet || asset->textureCount)
			{
				return asset;
			}

			const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, xhash_name(asset->name)));
			return loaded ? loaded : asset;
		}

		std::string convert(const Material* asset, const std::string& name, const char* techset)
		{
			if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
			{
				return name;
			}

			load_donors();
			const auto donor = donors.find(techset);
			if (donor == donors.end())
			{
				ZONETOOL_ERROR("Material \"%s\": no stock BO3 material uses techset \"%s\"", name.data(), techset);
				return name;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *donor->second;
			converted->info.name = allocator.duplicate_string(name);
			converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(std::format(",{}", techset), allocator);
			converted->enemyMaterial = nullptr;
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(converted->textureCount);

			for (auto i = 0; i < converted->textureCount; i++)
			{
				auto& texture = converted->textureTable[i];
				texture = donor->second->textureTable[i];

				const auto* source_texture = find_texture(asset, texture.nameHash);
				if (source_texture && image::dump(source_texture->image, get_semantic(texture.nameHash)))
				{
					texture.image = make_reference<target::GfxImage>(xhash_name(source_texture->image->name), allocator);
				}
				else if (texture.image)
				{
					texture.image = make_reference<target::GfxImage>(std::format(",{}", strip_reference(texture.image->name)), allocator);
				}
			}

			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
			return name;
		}
	}

	void set_bo3_folder(const std::filesystem::path& folder)
	{
		bo3_folder = folder;
	}

	world_list get_world_list(const Material* source)
	{
		const auto* asset = resolve(source);
		switch (asset->drawList)
		{
		case DRAW_LIST_NONE:
			return world_list::hidden;
		case DRAW_LIST_GBUFFER_DEPTH_HACK_DECAL:
		case DRAW_LIST_GBUFFER_DECAL:
		case DRAW_LIST_GBUFFER_NO_VOLUME_DECAL:
			return world_list::decal;
		case DRAW_LIST_LIT_TRANS:
		case DRAW_LIST_LIT_TRANS_POST_RESOLVE:
		case DRAW_LIST_DEPTH_HACK_TRANS:
		case DRAW_LIST_OIT:
			return world_list::trans;
		default:
			return has_emissive_map(asset) ? world_list::forward : world_list::opaque;
		}
	}

	std::string dump(const Material* source)
	{
		const auto* asset = resolve(source);
		return convert(asset, "mc/" + xhash_name(asset->name), get_donor_techset(asset));
	}

	std::string dump_world(const Material* source)
	{
		const auto* asset = resolve(source);
		return convert(asset, "wc/" + xhash_name(asset->name), get_world_donor_techset(get_world_list(asset)));
	}
}
