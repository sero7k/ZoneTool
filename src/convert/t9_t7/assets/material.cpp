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
		std::unordered_set<std::string> common_techsets;
		std::unordered_set<std::string> common_images;
		std::unordered_map<std::string, const target::MaterialTechniqueSet*> map_techsets;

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
				const auto is_map_zone = std::string_view(zone_name).starts_with("mp_nuketown");
				for (const auto& asset : zone->assets)
				{
					if (asset.type == target::ASSET_TYPE_IMAGE && !is_map_zone)
					{
						const auto* image = static_cast<const target::GfxImage*>(asset.header);
						if (image->name && image->name[0] != ',')
						{
							common_images.emplace(image->name);
						}

						continue;
					}

					if (asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
					{
						const auto* techset = static_cast<const target::MaterialTechniqueSet*>(asset.header);
						if (techset->name && techset->name[0] != ',')
						{
							if (is_map_zone)
							{
								map_techsets.try_emplace(techset->name, techset);
							}
							else
							{
								common_techsets.emplace(techset->name);
							}
						}

						continue;
					}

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

		const MaterialTextureDef* find_texture(const Material* asset, const std::uint32_t slot);

		const MaterialTechniqueSet* resolve_techset(const Material* asset)
		{
			if (!asset->techniqueSet)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const MaterialTechniqueSet*>(db_find_asset(ASSET_TYPE_TECHSET, xhash_name(asset->techniqueSet->name)));
			return loaded ? loaded : asset->techniqueSet;
		}

		const MaterialShaderProgram* get_pixel_program(const MaterialTechniqueSet* techset, const std::size_t technique_index)
		{
			const auto* technique = techset && technique_index < std::size(techset->techniques) ? techset->techniques[technique_index] : nullptr;
			const auto* shader_set = technique ? technique->passes[0].shaderSet : nullptr;
			return shader_set ? shader_set->programs[1] : nullptr;
		}

		std::span<const std::uint8_t> get_pixel_constant_data(const Material* asset, const std::size_t technique_index)
		{
			const auto& physical = asset->physicalData;
			const auto* entries = technique_index < std::size(physical.entrySets) ? physical.entrySets[technique_index] : nullptr;
			const auto* entry = entries ? entries->entries[2] : nullptr;
			if (!entry || !physical.data || entry->offset + entry->size > physical.dataSize)
			{
				return {};
			}

			return {physical.data + entry->offset, entry->size};
		}

		template <typename T>
		std::optional<T> read_constant(const std::span<const std::uint8_t> data, const dxil::cbuffer* layout, const std::string_view name)
		{
			const auto* field = layout ? layout->find(name) : nullptr;
			if (!field || field->size < sizeof(T) || field->offset + sizeof(T) > data.size())
			{
				return {};
			}

			T value{};
			std::memcpy(&value, data.data() + field->offset, sizeof(T));
			return value;
		}

		std::optional<material_instance> read_material_instance(const Material* asset)
		{
			const auto* images = asset->imageSets[0];
			if (!images || !images->instanceData)
			{
				return {};
			}

			const auto* techset = resolve_techset(asset);
			for (const auto technique_index : {13u, 14u})
			{
				const auto* program = get_pixel_program(techset, technique_index);
				const auto buffers = program && program->bytecode ? dxil::read_structured_buffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* layout = dxil::find_cbuffer(buffers, "g_MaterialInstanceData");
				if (layout && layout->size == images->instanceDataCount * sizeof(std::uint32_t))
				{
					return material_instance{{reinterpret_cast<const std::uint8_t*>(images->instanceData), layout->size}, *layout, images};
				}
			}

			return {};
		}

		const GfxImage* find_instance_image(const material_instance& instance, const std::string_view field_name)
		{
			const auto* field = instance.layout.find(field_name);
			for (auto i = 0u; field && instance.images->entries && i < instance.images->entryCount; i++)
			{
				if (instance.images->entries[i].instanceDataIndex * sizeof(std::uint32_t) == field->offset)
				{
					return instance.images->entries[i].image;
				}
			}

			return nullptr;
		}

		bool is_unit_tint(const std::array<float, 3>& tint)
		{
			return std::abs(tint[0] - 1.0f) < 1e-4f && std::abs(tint[1] - 1.0f) < 1e-4f && std::abs(tint[2] - 1.0f) < 1e-4f;
		}

		std::optional<color_tint> read_color_tint(const Material* asset) // t9_iw8 read_instance_tint, read_color_tint
		{
			if (const auto instance = read_material_instance(asset))
			{
				const auto tint = read_constant<std::array<float, 3>>(instance->data, &instance->layout, "diffuseConsts.colorTint");
				if (!tint || is_unit_tint(*tint))
				{
					return {};
				}

				return color_tint{*tint, find_instance_image(*instance, "diffuseConsts.tintMask")};
			}

			const auto* techset = resolve_techset(asset);
			for (const auto technique_index : {5u, 6u, 7u, 3u, 4u})
			{
				const auto* program = get_pixel_program(techset, technique_index);
				const auto cbuffers = program && program->bytecode ? dxil::read_cbuffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto data = get_pixel_constant_data(asset, technique_index);
				auto tint = read_constant<std::array<float, 3>>(data, globals, "colorTint");
				if (!tint)
				{
					tint = read_constant<std::array<float, 3>>(data, globals, "colorTintColorLight");
				}

				if (!tint)
				{
					continue;
				}

				if (is_unit_tint(*tint))
				{
					return {};
				}

				const auto* mask = find_texture(asset, TEXTURE_SLOT_TINT_MASK);
				return color_tint{*tint, mask ? mask->image : nullptr};
			}

			return {};
		}

		std::uint32_t get_techset_flags(const Material* asset)
		{
			const auto* techset = resolve_techset(asset);
			return techset ? techset->flags : 0;
		}

		const char* get_opaque_donor_techset(const Material* asset) // TODO: stock BO3 techsets, convert natively
		{
			const auto flags = get_techset_flags(asset);
			const auto two_sided = (flags & TECHSET_FLAG_TWO_SIDED) != 0;
			if ((flags & TECHSET_FLAG_ALPHA_TEST) && !(flags & TECHSET_FLAG_OPAQUE_DEPTH) && find_texture(asset, TEXTURE_SLOT_COLOR_MAP))
			{
				return two_sided ? "mc/lit_alphatest_nocull#e6142445" : "mc/lit_alphatest_advanced#e6142445";
			}

			return two_sided ? "mc/lit_nocull#e6142445" : "mc/lit#e6142445";
		}

		const char* get_donor_techset(const Material* asset, const world_list list) // TODO: stock BO3 techsets, convert natively
		{
			switch (list)
			{
			case world_list::decal:
				return find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) ? "mc/lit_decal_reveal#e6142445" : "mc/lit_decal#e6142445";
			case world_list::forward:
				return "mc/lit_emissive#e6142445";
			case world_list::trans:
				return "mc/glass#e6142445";
			default:
				return get_opaque_donor_techset(asset);
			}
		}

		const char* get_world_donor_techset(const Material* asset, const world_list list) // TODO: stock BO3 techsets, convert natively
		{
			switch (list)
			{
			case world_list::decal:
				return find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) ? "wc/lit_decal_reveal#882572b8" : "wc/lit_decal#882572b8";
			case world_list::forward:
				return "wc/lit_emissive#882572b8";
			case world_list::trans:
				return "wc/glass#882572b8";
			default:
				return "wc/lit#882572b8";
			}
		}

		std::string get_techset_reference(const std::string& name) // TODO: stock BO3 map techsets, convert natively
		{
			if (common_techsets.contains(name))
			{
				return "," + name;
			}

			const auto found = map_techsets.find(name);
			if (found == map_techsets.end())
			{
				ZONETOOL_WARNING("techset \"%s\" is in no stock BO3 zone that the converter reads", name.data());
				return "," + name;
			}

			if (mark_written(target::ASSET_TYPE_TECHNIQUE_SET, name))
			{
				write_asset(target::ASSET_TYPE_TECHNIQUE_SET, const_cast<target::MaterialTechniqueSet*>(found->second), name);
			}

			return name;
		}

		std::string get_default_image(const target::MaterialTextureDef& texture)
		{
			switch (texture.nameHash)
			{
			case 0x59D30D0F:
				return ",$identitynormalmap";
			case 0xA0AB1041:
				return ",$white_diffuse";
			default:
				return ",$white";
			}
		}

		std::string get_common_image(const target::MaterialTextureDef& texture)
		{
			const auto name = strip_reference(texture.image->name);
			return common_images.contains(name) ? "," + name : get_default_image(texture); // TODO: map-only donor images
		}

		std::string get_donor_image(const target::MaterialTextureDef& texture) // TODO: map-only donor images (tv_lookup of the scrambled minimap), convert natively
		{
			const auto* image = texture.image;
			if (!image || !image->name)
			{
				return get_default_image(texture);
			}

			if (image->name[0] == ',')
			{
				return image->name; // stock maps reference it (mp_nuketown_x)
			}

			if (image->streamedPartCount || !image->pixels || !image->totalSize)
			{
				ZONETOOL_WARNING("image \"%s\" of a donor material is streamed and not copied", image->name);
				return get_default_image(texture);
			}

			if (mark_written(target::ASSET_TYPE_IMAGE, image->name))
			{
				write_asset(target::ASSET_TYPE_IMAGE, const_cast<target::GfxImage*>(image), image->name);
			}

			return image->name;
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

		const GfxImage* resolve_image(const GfxImage* image)
		{
			if (image && zonetool::t9::image::is_placeholder(image))
			{
				if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(image->name))))
				{
					return loaded;
				}
			}

			return image;
		}

		bool is_color_image(const GfxImage* image)
		{
			switch (image->format)
			{
			case DXGI_FORMAT_BC1_UNORM_SRGB:
			case DXGI_FORMAT_BC2_UNORM_SRGB:
			case DXGI_FORMAT_BC3_UNORM_SRGB:
			case DXGI_FORMAT_BC7_UNORM_SRGB:
			case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
			case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
				return image->width > 8 || image->height > 8;
			default:
				return false;
			}
		}

		bool has_swapped_color_and_normal(const Material* asset) // impostor atlases: colour in the normal slot
		{
			const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			const auto* normal = find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			return color && normal && !is_color_image(resolve_image(color->image)) && is_color_image(resolve_image(normal->image));
		}

		const MaterialTextureDef* find_color_texture(const Material* asset) // TODO: BO3 layered techsets, the layer colour stands in for a blank base colour
		{
			const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			if (!color || is_color_image(resolve_image(color->image)))
			{
				return color;
			}

			if (has_swapped_color_and_normal(asset))
			{
				return find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			}

			for (const std::uint32_t slot : {static_cast<std::uint32_t>(TEXTURE_SLOT_COLOR_MAP_DETAIL2), 0x80951343u, static_cast<std::uint32_t>(TEXTURE_SLOT_BASE_COLOR_MAP)})
			{
				const auto* layer = find_texture(asset, slot);
				if (layer && is_color_image(resolve_image(layer->image)))
				{
					static std::unordered_set<const Material*> logged;
					if (logged.emplace(asset).second)
					{
						ZONETOOL_WARNING("Material \"%s\": blank base colour, slot %08X stands in", xhash_name(asset->name).data(), slot);
					}

					return layer;
				}
			}

			return color;
		}

		bool is_normal_only_decal(const Material* asset) // TODO: BO3 normal-only decal techset
		{
			const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			const auto* normal = find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			if (!color || !normal || xhash_name(color->image->name) != xhash_name(normal->image->name))
			{
				return false;
			}

			static std::unordered_set<const Material*> logged;
			if (logged.emplace(asset).second)
			{
				ZONETOOL_WARNING("decal \"%s\" holds only a normal map, it is not drawn", xhash_name(asset->name).data());
			}

			return true;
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

		std::string convert(const Material* asset, const std::string& name, const char* techset, const bool effect = false)
		{
			if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
			{
				return name;
			}

			load_donors();
			auto donor = donors.find(techset);
			if (donor == donors.end() && std::string_view(techset).starts_with("mc/"))
			{
				ZONETOOL_WARNING("Material \"%s\": no stock BO3 material uses techset \"%s\", it uses mc/lit", name.data(), techset);
				donor = donors.find("mc/lit#e6142445");
			}

			if (donor == donors.end())
			{
				ZONETOOL_ERROR("Material \"%s\": no stock BO3 material uses techset \"%s\"", name.data(), techset);
				return name;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *donor->second;
			converted->info.name = allocator.duplicate_string(name);
			if (effect)
			{
				converted->info.textureAtlasRowCount = std::max<std::uint8_t>(asset->textureAtlasRowCount, 1);
				converted->info.textureAtlasColumnCount = std::max<std::uint8_t>(asset->textureAtlasColumnCount, 1);
			}

			converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(techset), allocator);
			converted->enemyMaterial = nullptr;
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(converted->textureCount);

			for (auto i = 0; i < converted->textureCount; i++)
			{
				auto& texture = converted->textureTable[i];
				texture = donor->second->textureTable[i];

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && has_swapped_color_and_normal(asset))
				{
					const auto combined = image::dump_with_alpha(find_texture(asset, TEXTURE_SLOT_NORMAL_MAP)->image, find_texture(asset, TEXTURE_SLOT_COLOR_MAP)->image,
						get_semantic(texture.nameHash));
					if (combined)
					{
						texture.image = make_reference<target::GfxImage>(*combined, allocator);
						continue;
					}
				}

				if (texture.nameHash == TEXTURE_SLOT_TINT_MASK || texture.nameHash == 0x389DD40F) // BO3 reveal mask and stock one-channel default, not the T9 meaning
				{
					texture.image = make_reference<target::GfxImage>(get_donor_image(texture), allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && !has_swapped_color_and_normal(asset))
				{
					const auto* color = find_color_texture(asset);
					const auto tint = color && !effect ? read_color_tint(asset) : std::nullopt;
					const auto tinted = tint ? image::dump_tinted(color->image, tint->value, tint->mask, get_semantic(texture.nameHash)) : std::nullopt;
					if (tinted)
					{
						texture.image = make_reference<target::GfxImage>(*tinted, allocator);
						continue;
					}
				}

				const auto* source_texture = texture.nameHash == TEXTURE_SLOT_COLOR_MAP ? find_color_texture(asset)
					: texture.nameHash == TEXTURE_SLOT_NORMAL_MAP && has_swapped_color_and_normal(asset) ? find_texture(asset, TEXTURE_SLOT_COLOR_MAP)
					: find_texture(asset, texture.nameHash);
				if (source_texture && image::dump(source_texture->image, get_semantic(texture.nameHash)))
				{
					texture.image = make_reference<target::GfxImage>(xhash_name(source_texture->image->name), allocator);
				}
				else if (source_texture || get_semantic(texture.nameHash) != zonetool::t7::IMG_SEMANTIC_UNKNOWN)
				{
					texture.image = make_reference<target::GfxImage>(get_default_image(texture), allocator);
				}
				else
				{
					texture.image = make_reference<target::GfxImage>(texture.image && texture.image->name ? get_common_image(texture) : get_default_image(texture), allocator);
				}
			}

			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
			return name;
		}
	}

	std::string dump_lut(const std::string& map_name, const unsigned int table) // TODO: stock BO3 LUT material
	{
		const auto name = std::format("luts_{}", map_name);
		if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
		{
			return name;
		}

		load_donors();
		const target::Material* donor = nullptr;
		for (const auto& zone : donor_zones)
		{
			for (const auto& asset : zone->assets)
			{
				const auto* material = static_cast<const target::Material*>(asset.header);
				if (asset.type == target::ASSET_TYPE_MATERIAL && strip_reference(material->info.name) == "luts_t7_default" && material->textureCount == 1)
				{
					donor = material;
				}
			}
		}

		if (!donor || !donor->techniqueSet)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": no stock BO3 LUT material, the map has no LUT", map_name.data());
			return {};
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::Material>();
		*converted = *donor;
		converted->info.name = allocator.duplicate_string(name);
		converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(strip_reference(donor->techniqueSet->name)), allocator);
		converted->enemyMaterial = nullptr;
		converted->textureTable = allocator.allocate<target::MaterialTextureDef>();
		*converted->textureTable = donor->textureTable[0];
		const GfxImage* grade = nullptr;
		if (const auto* lut = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, xhash_name(xhash("lut_" + map_name)))))
		{
			for (auto i = 0; lut->textureTable && i < lut->textureCount && !grade; i++)
			{
				grade = lut->textureTable[i].image;
			}
		}

		if (!grade)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": no T9 LUT material \"lut_%s\", the grade is the identity", map_name.data(), map_name.data());
		}

		converted->textureTable->image = make_reference<target::GfxImage>(image::dump_grade_lut(std::format("img_luts_{}", map_name), grade, table), allocator);
		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		return name;
	}

	std::string dump_sky(const std::string& map_name, const std::string& image_name) // TODO: stock BO3 sky techset, convert natively
	{
		const auto name = std::format("mc/mtl_skybox_{}", map_name);
		if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
		{
			return name;
		}

		load_donors();
		const auto techset = std::string("mc/sky_latlong_parallax_hdr#e6142445");
		const auto donor = donors.find(techset);
		if (donor == donors.end() || donor->second->textureCount != 1)
		{
			ZONETOOL_WARNING("map \"%s\": no stock BO3 latlong sky material, the map has no sky", map_name.data());
			return {};
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::Material>();
		*converted = *donor->second;
		converted->info.name = allocator.duplicate_string(name);
		converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(techset), allocator);
		converted->enemyMaterial = nullptr;
		converted->textureTable = allocator.allocate<target::MaterialTextureDef>();
		*converted->textureTable = donor->second->textureTable[0];
		converted->textureTable->image = make_reference<target::GfxImage>(image_name, allocator);
		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		return name;
	}

	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image) // TODO: stock BO3 compass materials, convert natively
	{
		load_donors();
		const std::string donor_name = "compass_map_mp_nuketown_x";
		auto written = 0;
		for (const auto& zone : donor_zones)
		{
			for (const auto& asset : zone->assets)
			{
				const auto* donor = static_cast<const target::Material*>(asset.header);
				if (asset.type != target::ASSET_TYPE_MATERIAL || !donor->techniqueSet || !donor->textureTable)
				{
					continue;
				}

				const auto donor_material = strip_reference(donor->info.name);
				if (!donor_material.starts_with(donor_name + "_"))
				{
					continue;
				}

				const auto suffix = donor_material.substr(donor_name.size());
				for (const auto& converted_name : suffix == "_t7" ? std::vector<std::string>{name, name + suffix} : std::vector<std::string>{name + suffix}) // stock usermaps also hold the base name (mp_dome)
				{
					if (!mark_written(target::ASSET_TYPE_MATERIAL, converted_name))
					{
						continue;
					}

					utils::memory::allocator allocator;
					auto* converted = allocator.allocate<target::Material>();
					*converted = *donor;
					converted->info.name = allocator.duplicate_string(converted_name);
					converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(strip_reference(donor->techniqueSet->name)), allocator);
					converted->enemyMaterial = nullptr;
					converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(donor->textureCount);
					for (auto i = 0; i < donor->textureCount; i++)
					{
						auto& texture = converted->textureTable[i];
						texture = donor->textureTable[i];
						const auto image = texture.image ? strip_reference(texture.image->name) : std::string();
						const auto& own_image = suffix == "_t7" ? hud_image : full_image;
						texture.image = make_reference<target::GfxImage>(image.starts_with("i_" + donor_name) ? own_image : get_donor_image(texture), allocator);
					}

					write_asset(target::ASSET_TYPE_MATERIAL, converted, converted_name);
					written++;
				}
			}
		}

		ZONETOOL_INFO("minimap \"%s\": %d compass materials", name.data(), written);
	}

	std::string dump_sky_model(const std::string& map_name, const std::string& material_name) // TODO: stock BO3 sky mesh (skinned to the eye bone), convert the T9 sky model
	{
		const auto name = std::format("skybox_{}", map_name);
		if (!mark_written(target::ASSET_TYPE_XMODEL, name))
		{
			return name;
		}

		load_donors();
		const target::XModel* donor = nullptr;
		for (const auto& zone : donor_zones)
		{
			for (const auto& asset : zone->assets)
			{
				const auto* model = static_cast<const target::XModel*>(asset.header);
				if (asset.type == target::ASSET_TYPE_XMODEL && model->name && std::string_view(model->name).starts_with("skybox_") && model->numLods == 1
					&& model->meshes[0] && model->meshMaterials && model->meshMaterials[0].numMaterials == 1)
				{
					donor = model;
				}
			}
		}

		if (!donor)
		{
			ZONETOOL_WARNING("map \"%s\": no stock BO3 sky model, the map has no sky", map_name.data());
			return {};
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::XModel>();
		*converted = *donor;
		converted->name = allocator.duplicate_string(name);
		converted->meshMaterials = allocator.allocate<target::XModelMeshMaterials>();
		*converted->meshMaterials = donor->meshMaterials[0];
		converted->meshMaterials->materials = allocator.allocate<target::Material*>();
		converted->meshMaterials->materials[0] = make_reference<target::Material>(material_name, allocator);

		const auto* mesh = donor->meshes[0];
		if (mark_written(target::ASSET_TYPE_XMODELMESH, mesh->name))
		{
			write_asset(target::ASSET_TYPE_XMODELMESH, const_cast<target::XModelMesh*>(mesh), mesh->name);
		}

		write_asset(target::ASSET_TYPE_XMODEL, converted, name);
		ZONETOOL_INFO("map \"%s\": sky model \"%s\" from the stock \"%s\" (mesh \"%s\")", map_name.data(), name.data(), donor->name, mesh->name);
		return name;
	}

	const target::GfxWorld* find_stock_world()
	{
		load_donors();
		for (const auto& zone : donor_zones)
		{
			for (const auto& asset : zone->assets)
			{
				if (asset.type == target::ASSET_TYPE_GFXWORLD)
				{
					return static_cast<const target::GfxWorld*>(asset.header);
				}
			}
		}

		return nullptr;
	}

	const target::SndAlias* find_stock_sound_alias(const std::string_view name, const target::SndAliasList** list)
	{
		load_donors();
		for (const auto& zone : donor_zones)
		{
			for (const auto& asset : zone->assets)
			{
				if (asset.type != target::ASSET_TYPE_SOUND)
				{
					continue;
				}

				const auto* bank = static_cast<const target::SndBank*>(asset.header);
				for (auto i = 0; bank->alias && i < bank->aliasCount; i++)
				{
					const auto& candidate = bank->alias[i];
					if (candidate.name && candidate.name == name && candidate.head && candidate.count > 0)
					{
						*list = &candidate;
						return candidate.head;
					}
				}
			}
		}

		return nullptr;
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
			return is_normal_only_decal(asset) ? world_list::hidden : world_list::decal;
		case DRAW_LIST_LIT_TRANS:
		case DRAW_LIST_LIT_TRANS_POST_RESOLVE:
		case DRAW_LIST_DEPTH_HACK_TRANS:
		case DRAW_LIST_OIT:
			return world_list::trans;
		default:
			return has_emissive_map(asset) ? world_list::forward : world_list::opaque;
		}
	}

	std::optional<std::array<float, 3>> get_average_color(const Material* source)
	{
		const auto* asset = resolve(source);
		const auto* texture = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
		if (!texture)
		{
			return {};
		}

		const auto* image = texture->image;
		if (zonetool::t9::image::is_placeholder(image))
		{
			if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(image->name))))
			{
				image = loaded;
			}
		}

		static std::unordered_map<std::string, std::optional<std::array<float, 3>>> colors;
		const auto name = xhash_name(image->name);
		if (const auto found = colors.find(name); found != colors.end())
		{
			return found->second;
		}

		auto& color = colors[name];
		const auto loaded = zonetool::t9::load_image(image);
		if (!loaded || !loaded->GetImageCount())
		{
			return color;
		}

		const auto& metadata = loaded->GetMetadata();
		auto level = 0u;
		while (level + 1 < metadata.mipLevels && loaded->GetImage(level + 1, 0, 0)->width >= 4 && loaded->GetImage(level, 0, 0)->width > 64)
		{
			level++;
		}

		const auto& surface = *loaded->GetImage(level, 0, 0);
		DirectX::ScratchImage texels;
		const auto result = DirectX::IsCompressed(surface.format) ? DirectX::Decompress(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, texels)
			: DirectX::Convert(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, texels);
		if (FAILED(result))
		{
			return color;
		}

		const auto* values = reinterpret_cast<const float*>(texels.GetPixels());
		const auto count = surface.width * surface.height;
		std::array<double, 3> sum{};
		for (auto i = 0u; i < count; i++)
		{
			for (auto c = 0; c < 3; c++)
			{
				sum[c] += values[i * 4 + c];
			}
		}

		color = std::array<float, 3>{static_cast<float>(sum[0] / count), static_cast<float>(sum[1] / count), static_cast<float>(sum[2] / count)};
		return color;
	}

	bool is_impostor(const Material* source)
	{
		return has_swapped_color_and_normal(resolve(source));
	}

	std::string dump(const Material* source)
	{
		const auto* asset = resolve(source);
		return convert(asset, "mc/" + xhash_name(asset->name), get_donor_techset(asset, get_world_list(asset)));
	}

	std::string dump_world(const Material* source)
	{
		const auto* asset = resolve(source);
		const auto list = get_world_list(asset);
		return convert(asset, "wc/" + xhash_name(asset->name), get_world_donor_techset(asset, list));
	}

	std::string dump_effect(const Material* source, const bool cloud) // TODO: BO3 effect techsets by the T9 blend, convert natively
	{
		const auto* asset = resolve(source);
		return convert(asset, (cloud ? "ec/" : "ei/") + xhash_name(asset->name),
			cloud ? "ec/effect_cloud_lit_emissive_blend#7503baf8" : "ei/effect_lit_emissive_blend#2843f95a", true);
	}

	const Material* find_terrain_material(const TerrainGfx* terrain)
	{
		std::map<const Material*, unsigned int> uses;
		for (auto t = 0u; terrain && terrain->tiles && t < terrain->tileCount; t++)
		{
			for (auto l = 0ull; terrain->tiles[t].layers && l < terrain->tiles[t].layerCount; l++)
			{
				if (terrain->tiles[t].layers[l].material)
				{
					uses[terrain->tiles[t].layers[l].material]++;
				}
			}
		}

		if (uses.empty())
		{
			return nullptr;
		}

		return std::ranges::max_element(uses, {}, [](const auto& entry) { return entry.second; })->first;
	}

}
