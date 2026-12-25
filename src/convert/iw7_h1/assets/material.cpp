#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "gfximage.hpp"
#include "techset.hpp"
#include "scriptfile.hpp"
#include "material/native_material.hpp"
#include "material/state_bits.hpp"
#include "techset/slots.hpp"

#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::material
{
	namespace
	{
		namespace target = zonetool::h1;

		std::vector<pending_material> pending_materials;
		std::unordered_map<std::string, std::size_t> pending_by_name;

		std::unordered_map<std::string, const Material*> donor_materials;
		std::unordered_map<std::string, custom_material> custom_materials;
		std::unordered_map<std::string, std::optional<std::string>> selected_techsets;

		std::uint32_t texture_name_hash(const std::string_view name)
		{
			std::uint32_t hash = 0;
			for (const auto c : name)
			{
				hash = (static_cast<std::uint8_t>(c) | 0x20) ^ (hash * 33);
			}

			return hash;
		}

		struct texture_role
		{
			std::string base;
			std::string layer;
		};

		const std::unordered_map<std::uint32_t, texture_role>& texture_roles()
		{
			static const auto roles = []
			{
				std::unordered_map<std::uint32_t, texture_role> result;
				for (const auto* base : {"colorMap", "normalMap", "specularMap", "detailMap", "detailNormalMap", "occlusionMap", "emissiveMap",
					"revealMap", "maskMap", "parallaxMap", "displacementMap", "thicknessMap"})
				{
					for (const auto* layer : {"", "0", "1", "2", "3", "4", "5", "6", "7"})
					{
						result.try_emplace(texture_name_hash(std::string(base) + layer), texture_role{base, layer});
					}
				}

				return result;
			}();

			return roles;
		}

		const MaterialTextureDef* find_texture(const Material* asset, const std::string& name)
		{
			const auto hash = texture_name_hash(name);
			for (auto i = 0; i < asset->textureCount; i++)
			{
				if (asset->textureTable[i].nameHash == hash && asset->textureTable[i].image)
				{
					return &asset->textureTable[i];
				}
			}

			return nullptr;
		}

		const MaterialTextureDef* find_alpha(const Material* asset, const std::string& layer)
		{
			const auto end = layer.empty() ? 'p' : layer.back();
			for (auto i = 0; i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				if (texture.semantic == TS_ALPHA_REVEAL_THICKNESS_MAP && texture.nameEnd == end && texture.image)
				{
					return &texture;
				}
			}

			return nullptr;
		}

		std::unordered_map<std::string, std::unordered_map<std::uint32_t, std::string>> material_images;

		bool is_sky(const Material* asset)
		{
			const auto tokens = utils::string::split(asset->techniqueSet->name, '_');
			return tokens.size() > 1 && tokens[1] == "sky";
		}

		std::optional<std::string> select_techset(const Material* asset)
		{
			const std::string iw7_techset = asset->techniqueSet->name;
			auto [entry, inserted] = selected_techsets.try_emplace(iw7_techset);
			if (inserted)
			{
				entry->second = techset::select(iw7_techset);
				ZONETOOL_INFO("techset %s -> %s", iw7_techset.data(), entry->second ? entry->second->data() : "(none)");
			}

			return entry->second;
		}

		void set_image(std::unordered_map<std::uint32_t, std::string>& images, const std::string& name, const std::optional<std::string>& image)
		{
			if (image)
			{
				images[texture_name_hash(name)] = *image;
			}
		}

		void prepare_textures(const Material* asset)
		{
			auto& images = material_images[asset->name];
			for (auto i = 0; i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				if (!texture.image)
				{
					continue;
				}

				if (is_sky(asset) && texture.image->name[0] != '$')
				{
					if (const auto image = dump_sky_image(texture.image))
					{
						images[texture.nameHash] = *image;
					}

					continue;
				}

				if (texture.image->name[0] == '$')
				{
					images[texture.nameHash] = texture.image->name;
					continue;
				}

				const auto role = texture_roles().find(texture.nameHash);
				if (role == texture_roles().end())
				{
					if (texture.semantic == TS_ALPHA_REVEAL_THICKNESS_MAP)
					{
						if (texture.nameEnd >= '1' && texture.nameEnd <= '7')
						{
							set_image(images, std::string("revealMap") + texture.nameEnd, gfximage::dump_reveal(texture.image));
						}
					}
					else if (const auto image = gfximage::dump(texture.image))
					{
						images[texture.nameHash] = *image;
					}

					continue;
				}

				const auto& [base, layer] = role->second;
				if (base == "colorMap" && texture.semantic == TS_COLOR_SPECULAR_MAP)
				{
					const auto* alpha = find_alpha(asset, layer);
					set_image(images, "colorMap" + layer, gfximage::dump_color(texture.image, alpha ? alpha->image : nullptr));

					const auto* normal = find_texture(asset, "normalMap" + layer);
					const auto* gloss = normal && normal->semantic == TS_NORMAL_OCCLUSSION_GLOSS_MAP ? normal->image : nullptr;
					if (!images.contains(texture_name_hash("specularMap" + layer)))
					{
						set_image(images, "specularMap" + layer, gfximage::dump_specular(texture.image, gloss));
					}
				}
				else if (base == "normalMap" || base == "detailMap" || base == "detailNormalMap")
				{
					set_image(images, base + layer, gfximage::dump_normal(texture.image));
					if (base == "normalMap" && texture.semantic == TS_NORMAL_OCCLUSSION_GLOSS_MAP
						&& !images.contains(texture_name_hash("occlusionMap" + layer)))
					{
						set_image(images, "occlusionMap" + layer, gfximage::dump_occlusion(texture.image));
					}
				}
				else if (base == "revealMap" && texture.semantic == TS_ALPHA_REVEAL_THICKNESS_MAP)
				{
					set_image(images, base + layer, gfximage::dump_reveal(texture.image));
				}
				else
				{
					set_image(images, base + layer, gfximage::dump(texture.image));
				}
			}
		}

		std::string fallback_image(const target::MaterialTextureDef& texture)
		{
			switch (texture.semantic)
			{
			case target::TS_NORMAL_MAP:
				return "$identitynormalmap";
			case target::TS_SPECULAR_MAP:
				return gfximage::dump_matte_specular().value_or("$black");
			default:
			{
				const std::string_view stock_name = texture.u.image && texture.u.image->name ? texture.u.image->name : "";
				if (stock_name.starts_with('$') || stock_name.starts_with("~envbrdflut"))
				{
					return std::string(stock_name);
				}

				return "$white";
			}
			}
		}

		conversion_stats stats{};
		native_stats native{};
		std::unordered_map<std::string, std::uint8_t> camera_regions;
		std::unordered_map<std::string, std::uint8_t> world_vert_formats;
		std::unordered_set<std::string> occluder_materials;

		bool is_opaque_occluder(const target::Material* material)
		{
			if (!material->stateBitsTable || !material->stateBitsCount || material->cameraRegion != target::CAMERA_REGION_LIT_OPAQUE)
			{
				return false;
			}

			const auto entry = material->stateBitsEntry[target::TECHNIQUE_ZPREPASS];
			if (entry == 0xFF || entry >= material->stateBitsCount)
			{
				return false;
			}

			return is_solid(std::to_array(material->stateBitsTable[entry].loadBits));
		}

		void convert(const std::string& name, const Material* asset, const target::Material* stock)
		{
			utils::memory::allocator allocator;
			auto* material = allocator.allocate<target::Material>();
			*material = *stock;
			material->info.name = name.data();
			material->info.surfaceTypeBits = static_cast<target::SurfaceTypeBits>(convert_surface_type_bits(asset->info.surfaceTypeBits));
			material->info.textureAtlasRowCount = asset->info.textureAtlasRowCount;
			material->info.textureAtlasColumnCount = asset->info.textureAtlasColumnCount;
			const std::string_view stock_techset = stock->techniqueSet && stock->techniqueSet->name ? stock->techniqueSet->name : "";
			const auto is_privacy_blur = stock_techset == "distortion_shade_legacydst_blurdst_dat";
			material->info.textureAtlasFrameBlend = stock_techset.find("_tab") != std::string_view::npos ? asset->info.textureAtlasFrameBlend : 0;
			material->info.textureAtlasAsArray = asset->info.textureAtlasAsArray;

			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(stock->textureCount);
			for (auto i = 0; i < stock->textureCount; i++)
			{
				auto& texture = material->textureTable[i];
				texture = stock->textureTable[i];
				texture.u.image = allocator.allocate<target::GfxImage>();

				if (is_privacy_blur && stock->textureTable[i].u.image && stock->textureTable[i].u.image->name)
				{
					texture.u.image->name = allocator.duplicate_string(stock->textureTable[i].u.image->name);
					add_csv_row("image", stock->textureTable[i].u.image->name, true);
					stats.fallback_textures++;
					continue;
				}

				const auto& images = material_images[asset->name];
				if (const auto image = images.find(texture.nameHash); image != images.end())
				{
					texture.u.image->name = allocator.duplicate_string(image->second);
					if (image->second[0] == '$')
					{
						add_csv_row("image", image->second, true);
					}

					stats.source_textures++;
					continue;
				}

				const auto fallback = fallback_image(stock->textureTable[i]);
				texture.u.image->name = allocator.duplicate_string(fallback);
				if (fallback.starts_with('$') || fallback.starts_with('~'))
				{
					add_csv_row("image", fallback, true);
				}
				stats.fallback_textures++;
				stats.fallback_names[std::format("{}:{:08X}", stock->techniqueSet->name, stock->textureTable[i].nameHash)]++;
			}

			material->constantTable = allocator.allocate_array<target::MaterialConstantDef>(stock->constantCount);
			for (auto i = 0; i < stock->constantCount; i++)
			{
				auto& constant = material->constantTable[i];
				constant = stock->constantTable[i];

				const auto source = std::find_if(asset->constantTable, asset->constantTable + asset->constantCount,
					[&](const MaterialConstantDef& value) { return value.nameHash == constant.nameHash; });
				if (source != asset->constantTable + asset->constantCount)
				{
					std::memcpy(constant.literal, source->literal, sizeof(constant.literal));
					stats.source_constants++;
				}
				else if (is_sky(asset) && constant.nameHash == 3379990750u) // hdrColorParm
				{
					constant.literal[0] = 1.0f;
					constant.literal[1] = 0.0f;
					stats.source_constants++;
				}
				else
				{
					stats.stock_constants++;
				}
			}

			target::material::dump(material);
			camera_regions[name] = material->cameraRegion;
			world_vert_formats[name] = stock->techniqueSet ? stock->techniqueSet->worldVertFormat : 0;
			if (is_opaque_occluder(material) && !name.contains("non_occluder"))
			{
				occluder_materials.insert(name);
			}
			add_csv_row("material", name);
			stats.converted++;
		}

		bool is_native(const Material* asset)
		{
			return asset->techniqueSet && asset->techniqueSet->name && techset::native::is_supported(asset->techniqueSet);
		}

		pending_material& add_pending(const Material* asset)
		{
			const auto [entry, inserted] = pending_by_name.try_emplace(asset->name, pending_materials.size());
			if (inserted)
			{
				pending_materials.emplace_back(asset);
			}

			return pending_materials[entry->second];
		}

		std::string get_variant_name(const Material* asset, const material_variant& variant)
		{
			if (variant.constants.empty())
			{
				return get_native_name(asset, variant.usage);
			}

			std::vector<float> values;
			for (const auto& constant : variant.constants)
			{
				values.insert(values.end(), constant.value.begin(), constant.value.end());
			}

			return std::format("{}_{:08x}", asset->name, utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(values.data()),
				values.size() * sizeof(float)));
		}

		void add_native_material(const native_material& material)
		{
			camera_regions[material.name] = material.camera_region;
			world_vert_formats[material.name] = material.world_vert_format;
			if (material.occluder)
			{
				occluder_materials.insert(material.name);
			}
		}

		bool convert_native_material(const Material* asset, const std::string& name, const material_variant& variant)
		{
			const auto material = convert_native(asset, name, variant, native);
			if (material)
			{
				add_native_material(*material);
			}

			return material.has_value();
		}

		void use_donor(const std::string& name, const Material* asset)
		{
			const auto h1_techset = select_techset(asset);
			if (!h1_techset)
			{
				ZONETOOL_WARNING("Material \"%s\" has no H1 techset for \"%s\"", name.data(), asset->techniqueSet->name);
				return;
			}

			if (std::string_view(asset->name) != "w/greenhouse_glass_refractive_fn_01_privacy")
			{
				prepare_textures(asset);
			}

			donor_materials.try_emplace(name, asset);
			techset::use(*h1_techset, name, {});
		}

		void convert_pending(const pending_material& pending)
		{
			auto variants = pending.variants;
			if (variants.empty() && is_native(pending.asset))
			{
				const material_variant variant{techset::native::default_usage(pending.asset->techniqueSet), {}};
				variants.emplace(get_variant_name(pending.asset, variant), variant);
			}

			if (variants.empty())
			{
				use_donor(pending.asset->name, pending.asset);
			}

			for (const auto& [name, variant] : variants)
			{
				if (!convert_native_material(pending.asset, name, variant))
				{
					use_donor(name, pending.asset);
				}
			}
		}
	}

	void dump(Material* asset)
	{
		add_pending(asset);
	}

	void dump_used(const std::string& name)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		if (!asset)
		{
			ZONETOOL_WARNING("Material \"%s\" is not loaded", name.data());
			return;
		}

		if (is_native(asset))
		{
			use(asset, techset::native::default_usage(asset->techniqueSet));
			return;
		}

		add_pending(asset);
	}

	used_material use(const Material* asset, const techset::native::usage usage)
	{
		const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, asset->name));
		auto& pending = add_pending(loaded ? loaded : asset);
		if (!is_native(pending.asset))
		{
			return {asset->name, false};
		}

		const auto name = get_native_name(asset, usage);
		pending.variants.try_emplace(name, material_variant{usage, {}});
		return {name, true};
	}

	bool is_refracting_effect(const std::string& name)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		return asset && is_native(asset) && techset::native::is_refracting_effect(asset->techniqueSet);
	}

	bool has_refracting_effect()
	{
		return std::ranges::any_of(pending_materials, [](const pending_material& pending)
		{
			return !pending.variants.empty() && is_native(pending.asset) && techset::native::is_refracting_effect(pending.asset->techniqueSet);
		});
	}

	used_material use_scene_copy_request()
	{
		const auto material = dump_scene_copy_request();
		add_native_material(material);
		return {material.name, true};
	}

	std::string use_effect(const std::string& name, const material_variant& variant)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		auto& pending = add_pending(asset);
		const auto variant_name = get_variant_name(asset, variant);
		pending.variants.try_emplace(variant_name, variant);
		return variant_name;
	}

	bool has_native_effect(const std::string& name)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		return asset && is_native(asset) && techset::native::is_effect(techset::native::default_usage(asset->techniqueSet));
	}

	bool refracts_scene(const std::string& name)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		return asset && is_native(asset) && techset::native::is_refracting_effect(asset->techniqueSet);
	}

	bool has_h1_techset(const std::string& name)
	{
		const auto* asset = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
		return !asset || !asset->techniqueSet || !asset->techniqueSet->name || is_native(asset) || select_techset(asset).has_value();
	}

	void dump_custom(const std::string& name, const std::string& techset, const std::function<void(target::Material*, utils::memory::allocator&)>& fill)
	{
		custom_materials.insert_or_assign(name, custom_material{techset, fill});
	}

	void finish()
	{
		if (pending_materials.empty() && custom_materials.empty())
		{
			return;
		}

		for (const auto& [name, custom] : custom_materials)
		{
			techset::use(custom.techset, name, {});
		}

		for (const auto& pending : pending_materials)
		{
			if (!pending.asset->techniqueSet || !pending.asset->techniqueSet->name)
			{
				ZONETOOL_WARNING("Material \"%s\" has no techset", pending.asset->name);
				continue;
			}

			convert_pending(pending);
		}

		techset::dump_used([](const std::string& name, const target::Material* stock)
		{
			if (const auto custom = custom_materials.find(name); custom != custom_materials.end())
			{
				utils::memory::allocator allocator;
				auto* material = allocator.allocate<target::Material>();
				*material = *stock;
				material->info.name = allocator.duplicate_string(name);
				custom->second.fill(material, allocator);
				target::material::dump(material);
				add_csv_row("material", name);
				return;
			}

			convert(name, donor_materials.at(name), stock);
		});

		techset::native::finish();
		log_stats(native);

		ZONETOOL_INFO("Materials: %zu converted; textures: %zu from IW7, %zu fallback; constants: %zu from IW7, %zu stock",
			stats.converted, stats.source_textures, stats.fallback_textures, stats.source_constants, stats.stock_constants);
		for (const auto& [texture, count] : stats.fallback_names)
		{
			ZONETOOL_INFO("fallback texture %s x%zu", texture.data(), count);
		}

		pending_materials.clear();
		pending_by_name.clear();
		donor_materials.clear();
		custom_materials.clear();
		selected_techsets.clear();
		material_images.clear();
	}

	void dump_load_zone(const std::string& map_name, const GfxImage* load_image)
	{
		pending_materials.clear();
		pending_by_name.clear();
		material_images.clear();

		if (!load_image)
		{
			return;
		}

		const auto image_name = "loadscreen_" + map_name;
		if (!gfximage::dump_loadscreen(load_image, image_name))
		{
			ZONETOOL_WARNING("load zone \"%s_load\": cannot convert loadscreen image \"%s\"", map_name.data(), load_image->name);
			return;
		}

		add_csv_row("techset", "2d", true);
		add_csv_row("material", "$victorybackdrop", true);
		add_csv_row("material", "$defeatbackdrop", true);
		add_csv_row("image", image_name);

		techset::use("2d", "$levelbriefing", {});
		techset::use("2d", "$levelbriefingcrossfade", {});
		techset::dump_used([&](const std::string& name, const target::Material* stock)
		{
			utils::memory::allocator allocator;
			auto* mat = allocator.allocate<target::Material>();
			*mat = *stock;
			mat->info.name = allocator.duplicate_string(name);
			mat->info.gameFlags = 0;
			mat->info.sortKey = 60;
			mat->info.textureAtlasRowCount = 1;
			mat->info.textureAtlasColumnCount = 1;
			mat->info.textureAtlasFrameBlend = 0;
			mat->info.textureAtlasAsArray = 0;
			mat->info.surfaceTypeBits = static_cast<target::SurfaceTypeBits>(0);
			mat->cameraRegion = 12;
			mat->materialType = 0;
			mat->assetFlags = 0;
			mat->constantCount = 0;
			mat->constantTable = nullptr;
			mat->textureCount = 1;
			mat->textureTable = allocator.allocate_array<target::MaterialTextureDef>(1);
			auto& tex = mat->textureTable[0];
			tex.nameHash = 2695565377u;
			tex.nameStart = 'c';
			tex.nameEnd = 'p';
			tex.samplerState = 226;
			tex.semantic = 0;
			tex.u.image = allocator.allocate<target::GfxImage>();
			tex.u.image->name = allocator.duplicate_string(image_name);
			target::material::dump(mat);
			add_csv_row("material", name);
		});

		const auto raw_name = map_name + "_load";
		write_file(raw_name, "");
		add_csv_row("rawfile", raw_name);
	}

	std::array<float, 3> get_sky_rotation_angles()
	{
		const auto* clip = static_cast<const clipMap_t*>(db_find_asset(ASSET_TYPE_CLIPMAP,
			std::format("maps/mp/{}.d3dbsp", filesystem::get_fastfile()).data()));
		if (!clip || !clip->stages || !clip->stageCount)
		{
			return {};
		}

		const auto& angles = clip->stages[0].skyRotationAngles;
		for (auto i = 1; i < clip->stageCount; i++)
		{
			if (std::memcmp(clip->stages[i].skyRotationAngles, angles, sizeof(vec3_t)))
			{
				ZONETOOL_WARNING("clipmap \"%s\": stage %d has a different sky rotation, the sky uses stage 0", clip->name, i);
			}
		}

		return {angles[0], angles[1], angles[2]};
	}

	std::optional<std::string> dump_sky_image(const GfxImage* image)
	{
		return gfximage::dump_sky(image, get_sky_rotation_angles(), scriptfile::get_sky_color_scale(), scriptfile::get_sky_fog());
	}

	std::optional<std::uint8_t> find_camera_region(const std::string& name)
	{
		const auto region = camera_regions.find(name);
		if (region == camera_regions.end())
		{
			return {};
		}

		return region->second;
	}

	std::uint8_t find_world_vert_format(const std::string& name)
	{
		const auto format = world_vert_formats.find(name);
		return format == world_vert_formats.end() ? 0 : format->second;
	}

	bool is_occluder(const std::string& name)
	{
		return occluder_materials.contains(name);
	}

	std::uint64_t convert_surface_type_bits(const std::uint64_t iw7_bits)
	{
		std::uint64_t result{};
		for (auto i = 0u; i < 63; i++)
		{
			if (!(iw7_bits & (1ull << i)))
			{
				continue;
			}

			if (const auto type = convert_surface_type(i + 1))
			{
				result |= 1ull << (type - 1);
			}
		}

		return result;
	}
}
