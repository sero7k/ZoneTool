#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "gfximage.hpp"
#include "rawfile.hpp"

#include <utils/string.hpp>

#include <bit>

namespace zonetool::iw7::converter::iw8::material
{
	namespace
	{
		namespace target = zonetool::iw8;

		GfxImage* find_texture(const Material* asset, const TextureSemantic semantic, const char name_start = 0)
		{
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				if (texture.semantic == semantic && texture.image && (!name_start || texture.nameStart == name_start))
				{
					return texture.image;
				}
			}

			return nullptr;
		}

		const MaterialConstantDef* find_constant(const Material* asset, const std::string_view name)
		{
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (std::string_view(asset->constantTable[i].name, strnlen(asset->constantTable[i].name, sizeof(asset->constantTable[i].name))) == name)
				{
					return &asset->constantTable[i];
				}
			}

			return nullptr;
		}

		unsigned int get_name_hash(const std::string_view name)
		{
			auto hash = 0u;
			for (const auto c : name)
			{
				hash = (static_cast<unsigned char>(c) | 0x20) ^ (33 * hash);
			}

			return hash;
		}

		unsigned int get_layer_name_hash(const std::string_view name, const unsigned int layer)
		{
			return get_name_hash(layer ? std::format("{}{}", name, layer) : std::string(name));
		}

		const MaterialTextureDef* find_layer_texture(const Material* asset, const std::string_view name, const unsigned int layer)
		{
			const auto hash = get_layer_name_hash(name, layer);
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				if (asset->textureTable[i].nameHash == hash && asset->textureTable[i].image)
				{
					return &asset->textureTable[i];
				}
			}

			return nullptr;
		}

		GfxImage* find_layer_image(const Material* asset, const std::string_view name, const unsigned int layer, const TextureSemantic semantic)
		{
			const auto texture = find_layer_texture(asset, name, layer);
			return texture && texture->semantic == semantic ? texture->image : nullptr;
		}

		const MaterialConstantDef* find_layer_constant(const Material* asset, const std::string_view name, const unsigned int layer)
		{
			const auto hash = get_layer_name_hash(name, layer);
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (asset->constantTable[i].nameHash == hash)
				{
					return &asset->constantTable[i];
				}
			}

			return nullptr;
		}

		target::GfxImage* make_image_reference(const char* name, utils::memory::allocator& allocator)
		{
			const auto image = allocator.allocate<target::GfxImage>();
			image->name = name;
			return image;
		}

		target::MaterialConstantDef* allocate_constants(const std::vector<target::MaterialConstantDef>& constants, unsigned char& count,
			utils::memory::allocator& allocator)
		{
			count = static_cast<unsigned char>(constants.size());
			if (constants.empty())
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::MaterialConstantDef>(constants.size());
			std::memcpy(result, constants.data(), constants.size() * sizeof(target::MaterialConstantDef));
			return result;
		}

		bool has_techset_token(const Material* asset, const std::string_view token)
		{
			if (!asset->techniqueSet || !asset->techniqueSet->name)
			{
				return false;
			}

			const auto parts = utils::string::split(asset->techniqueSet->name, '_');
			return std::ranges::find(parts, token) != parts.end();
		}

		enum class effect_kind { regular, sprite, sun };

		std::array<float, 3> get_color_tint(const Material* asset, const unsigned int layer = 0)
		{
			const auto tint = find_layer_constant(asset, "colorTint", layer);
			return tint ? std::array{tint->literal[0], tint->literal[1], tint->literal[2]} : std::array{1.0f, 1.0f, 1.0f};
		}

		target::GfxImage* find_normal_image(const Material* asset, const unsigned int layer = 0)
		{
			const auto normal = find_layer_texture(asset, "normalMap", layer);
			if (!normal && !layer)
			{
				if (const auto image = find_texture(asset, TS_NORMAL_OCCLUSSION_GLOSS_MAP))
				{
					return gfximage::dump_normal_gloss(image);
				}

				return gfximage::dump_normal_gloss(find_texture(asset, TS_NORMAL_MAP, 'n'), find_texture(asset, TS_SPECULAR_MAP),
					find_texture(asset, TS_SPECULAR_OCCLUSION_MAP));
			}

			if (normal && normal->semantic == TS_NORMAL_OCCLUSSION_GLOSS_MAP)
			{
				return gfximage::dump_normal_gloss(normal->image);
			}

			return gfximage::dump_normal_gloss(normal ? normal->image : nullptr, find_layer_image(asset, "specularMap", layer, TS_SPECULAR_MAP),
				find_layer_image(asset, "specOcclusionMap", layer, TS_SPECULAR_OCCLUSION_MAP));
		}

		target::CameraRegion get_blend_camera_region(const Material* asset)
		{
			switch (asset->cameraRegion)
			{
			case CAMERA_REGION_LIT_OPAQUE:
			case CAMERA_REGION_LIT_DECAL:
				return target::CAMERA_REGION_LIT_DECAL;
			case CAMERA_REGION_EMISSIVE:
				return target::CAMERA_REGION_EMISSIVE;
			default:
				return target::CAMERA_REGION_LIT_TRANS;
			}
		}

		std::string get_lit_name(const char* name, const techset::native::geometry type)
		{
			const auto prefix = type == techset::native::geometry::static_model ? "tmo" : type == techset::native::geometry::brush ? "tb" : "tw";
			if (name[0] == '*')
			{
				return std::format("{}/maps/mp/generated/{}", prefix, name + 1); // '*' is not a valid file name
			}

			return std::format("{}/{}", prefix, name);
		}

		GfxImage* find_hashed_image(const Material* asset, const std::uint32_t hash)
		{
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				if (asset->textureTable[i].nameHash == hash && asset->textureTable[i].image)
				{
					return asset->textureTable[i].image;
				}
			}

			return nullptr;
		}

		const MaterialConstantDef* find_hashed_constant(const Material* asset, const std::uint32_t hash)
		{
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (asset->constantTable[i].nameHash == hash)
				{
					return &asset->constantTable[i];
				}
			}

			return nullptr;
		}


		void add_image_reference_rows(const target::Material* material)
		{
			for (auto i = 0; i < material->textureCount; i++)
			{
				if (const auto image = material->textureTable[i].image->name; image[0] == '$')
				{
					add_csv_row("image", ","s + image);
				}
			}
		}

		bool is_sight_glass(const Material* asset)
		{
			return asset->cameraRegion == CAMERA_REGION_LIT_TRANS && has_techset_token(asset, "blend") && has_techset_token(asset, "vm") && has_techset_token(asset, "ssvsc");
		}

		bool is_ads_sight_glass(const Material* asset)
		{
			return has_techset_token(asset, "trans");
		}

		bool is_scope_stencil(const Material* asset)
		{
			return has_techset_token(asset, "scope") && has_techset_token(asset, "ui") && has_techset_token(asset, "stencil");
		}

		Material* find_variant(const std::string_view name)
		{
			const auto base = name.substr(name.find('/') + 1);
			for (const auto* prefix : {"mo", "mopw", "mco", "mcopw", "m2o", "m2co", "mso"})
			{
				if (const auto variant = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, std::format("{}/{}", prefix, base).data())); variant && variant->techniqueSet)
				{
					return variant;
				}
			}

			return nullptr;
		}

		Material* find_loaded(Material* asset)
		{
			if (!asset->techniqueSet)
			{
				if (const auto loaded = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, asset->name)); loaded && loaded->techniqueSet)
				{
					return loaded;
				}

				if (const auto variant = find_variant(asset->name))
				{
					return variant;
				}
			}

			return asset;
		}

		std::string get_decal_name(const Material* asset)
		{
			const std::string_view name = asset->name;
			return "i/"s + std::string(name.substr(name.find('/') + 1));
		}

		target::GfxDecalVolumeMaterial* convert_decal_volume(const Material* asset, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::GfxDecalVolumeMaterial>();
			result->name = allocator.duplicate_string(name);
			result->flags = target::DECAL_VOLUME_MATERIAL_FLAG_UNK_40 | target::DECAL_VOLUME_MATERIAL_FLAG_UNK_400;

			if (const auto color = find_texture(asset, TS_COLOR_MAP, 'c'))
			{
				result->channels[target::DECAL_VOLUME_CHANNEL_COLOR_SPECULAR] = gfximage::dump_decal_color(color);
				result->channels[target::DECAL_VOLUME_CHANNEL_OPACITY] = gfximage::dump_opacity(color);
				if (result->channels[target::DECAL_VOLUME_CHANNEL_COLOR_SPECULAR])
				{
					result->flags |= target::DECAL_VOLUME_MATERIAL_FLAG_COLOR;
				}
			}

			if (find_texture(asset, TS_NORMAL_MAP, 'n'))
			{
				result->channels[target::DECAL_VOLUME_CHANNEL_NORMAL_GLOSS] = find_normal_image(asset);
				if (result->channels[target::DECAL_VOLUME_CHANNEL_NORMAL_GLOSS])
				{
					result->flags |= target::DECAL_VOLUME_MATERIAL_FLAG_NORMAL;
				}
			}

			const auto tint = get_color_tint(asset);
			std::memcpy(result->colorTint, tint.data(), sizeof(result->colorTint));
			result->emissiveScale = 1.0f;
			result->packedDisplacementScaleAndBias = 0xBC004000; // TODO: stock decal values
			result->displacementCutoffDistance = 750.0f;
			result->displacementCutoffFalloff = 0.004f;
			result->packedTemperatureBaseAndScale = 0xBC00;
			result->textureAtlasRowCount = asset->info.textureAtlasRowCount;
			result->textureAtlasColumnCount = asset->info.textureAtlasColumnCount;
			return result;
		}

		target::Material* convert_decal(const Material* asset, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::Material>();
			result->name = allocator.duplicate_string(name);
			result->surfaceFlags = 0x8000;
			result->materialType = target::MTL_TYPE_INFO_CARRIER;
			result->cameraRegion = target::CAMERA_REGION_LIT_DECAL;
			result->sortKey = asset->info.sortKey;
			result->textureAtlasRowCount = asset->info.textureAtlasRowCount;
			result->textureAtlasColumnCount = asset->info.textureAtlasColumnCount;

			result->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			result->techniqueSet->name = "null";

			result->decalVolumeMaterial = convert_decal_volume(asset, name, allocator);
			return result;
		}

		void dump_shader(const zonetool::iw8::loaded_asset& asset);

		void dump_shader(const zonetool::iw8::loaded_asset& asset)
		{
			switch (asset.type)
			{
			case target::ASSET_TYPE_VERTEXSHADER:
				target::vertex_shader::dump(static_cast<target::MaterialVertexShader*>(asset.header));
				break;
			case target::ASSET_TYPE_HULLSHADER:
				target::hull_shader::dump(static_cast<target::MaterialHullShader*>(asset.header));
				break;
			case target::ASSET_TYPE_DOMAINSHADER:
				target::domain_shader::dump(static_cast<target::MaterialDomainShader*>(asset.header));
				break;
			case target::ASSET_TYPE_PIXELSHADER:
				target::pixel_shader::dump(static_cast<target::MaterialPixelShader*>(asset.header));
				break;
			default:
				break;
			}
		}

		techset::native::geometry get_effect_geometry(const Material* asset)
		{
			const std::string_view name = asset->techniqueSet ? asset->techniqueSet->name : "";
			return name.starts_with("eq_") || name.starts_with(",eq_") ? techset::native::geometry::effect_quad : techset::native::geometry::effect_mesh;
		}

		using native_constants = std::unordered_map<std::uint32_t, std::array<float, 4>>; // by name hash

		native_constants make_atlas_constants(const Material* asset)
		{
			const auto columns = std::max<std::uint32_t>(asset->info.textureAtlasColumnCount, 1);
			const auto rows = std::max<std::uint32_t>(asset->info.textureAtlasRowCount, 1);
			const std::array<std::uint32_t, 4> indexing{rows * columns, columns - 1, std::bit_width(columns) - 1u, 0};
			return
			{
				{shader::hash_name(techset::native::atlas_size_name), {static_cast<float>(columns), static_cast<float>(rows), 1.0f / columns, 1.0f / rows}},
				{shader::hash_name(techset::native::atlas_indexing_name), std::bit_cast<std::array<float, 4>>(indexing)},
			};
		}

		native_constants make_sky_constants(const std::array<float, 3>& rotation_angles)
		{
			native_constants result;
			const auto axis = gfximage::get_sky_axis(rotation_angles);
			for (auto i = 0u; i < axis.size(); i++)
			{
				result[shader::hash_name(techset::native::sky_rotation_names[i])] = {axis[i][0], axis[i][1], axis[i][2], 0.0f};
			}

			const auto scale = rawfile::get_sky_color_scale();
			result[shader::hash_name(techset::native::sky_color_scale_name)] = {scale[0], scale[1], scale[2], 1.0f};
			return result;
		}

		target::GfxImage* find_native_image(const Material* asset, const std::uint32_t hash, const bool sky, utils::memory::allocator& allocator)
		{
			if (const auto* name = techset::native::find_map_image(hash))
			{
				return make_image_reference(name, allocator);
			}

			if (hash == shader::hash_name(techset::native::thin_film_name))
			{
				const auto* lut = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, "default_thin_film_lut"));
				const auto* image = lut ? gfximage::dump_native(lut) : nullptr;
				if (!image)
				{
					ZONETOOL_WARNING("Material \"%s\" has no thin film image", asset->name);
				}

				return image ? const_cast<target::GfxImage*>(image) : make_image_reference("$white", allocator);
			}

			const auto* source = find_hashed_image(asset, hash);
			if (!source)
			{
				ZONETOOL_WARNING("Material \"%s\" has no texture %u", asset->name, hash);
				return make_image_reference("$white", allocator);
			}

			const auto* image = sky ? gfximage::dump_native_sky(source) : gfximage::dump_native(source);
			return image ? const_cast<target::GfxImage*>(image) : make_image_reference("$white", allocator);
		}

		bool is_shadow_only(const Material* asset)
		{
			return asset->cameraRegion == CAMERA_REGION_NONE_2 || has_techset_token(asset, "onlycast") || has_techset_token(asset, "tools");
		}

		target::CameraRegion get_camera_region(const Material* asset, const techset::native::native_techset& techset)
		{
			if (techset.effect)
			{
				return target::CAMERA_REGION_EMISSIVE;
			}

			if (techset.scope_stencil)
			{
				return target::CAMERA_REGION_LIT_OPAQUE_SSS;
			}

			if (techset.interface_2d || (techset.reads_scene && !techset.sky)) // sub_1970290
			{
				return target::CAMERA_REGION_LIT_TRANS;
			}

			return techset.blended && !techset.sky ? get_blend_camera_region(asset) : target::CAMERA_REGION_LIT_OPAQUE;
		}

		unsigned char get_sort_key(const Material* asset, const techset::native::native_techset& techset)
		{
			if (techset.effect)
			{
				return asset->info.sortKey;
			}

			if (techset.sky)
			{
				return 3;
			}

			if (techset.interface_2d)
			{
				return 30;
			}

			if (techset.scope_stencil)
			{
				return asset->info.sortKey;
			}

			if (techset.reads_scene)
			{
				return 24;
			}

			return techset.blended ? asset->info.sortKey : 2;
		}

		target::Material* convert_native(const Material* asset, const std::string& name, const techset::native::native_techset& techset,
			const native_constants& generated, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate<target::Material>();
			result->name = allocator.duplicate_string(name);
			result->contents = 1;
			result->surfaceFlags = 0xB80000;
			result->materialType = techset.type;
			result->cameraRegion = get_camera_region(asset, techset);
			result->sortKey = get_sort_key(asset, techset);
			result->flags = 0x10;
			if (techset.effect)
			{
				result->surfaceFlags = techset.type == target::MTL_TYPE_EFFECT_QUAD ? 0 : 0x10000;
			}
			else if (techset.sky)
			{
				result->contents = 0x800;
				result->surfaceFlags = 0x34;
			}
			else if (techset.interface_2d)
			{
				result->surfaceFlags = 0x10000;
				result->flags = 0;
			}
			else if (techset.scope_stencil)
			{
				result->surfaceFlags = 0x1380000;
				result->flags = 0;
			}

			result->textureAtlasRowCount = std::max<unsigned char>(asset->info.textureAtlasRowCount, 1);
			result->textureAtlasColumnCount = std::max<unsigned char>(asset->info.textureAtlasColumnCount, 1);
			result->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			result->techniqueSet->name = allocator.duplicate_string(techset.name);

			result->textureCount = static_cast<unsigned char>(techset.textures.size());
			result->textureTable = allocator.allocate_array<target::MaterialTextureDef>(techset.textures.size());
			for (auto i = 0u; i < techset.textures.size(); i++)
			{
				result->textureTable[i].index = static_cast<unsigned char>(i);
				result->textureTable[i].image = find_native_image(asset, techset.textures[i], techset.sky, allocator);
			}

			std::vector<target::MaterialConstantDef> constants;
			for (auto i = 0u; i < techset.constants.size(); i++)
			{
				const auto value = generated.find(techset.constants[i]);
				const auto* source = value == generated.end() ? find_hashed_constant(asset, techset.constants[i]) : nullptr;
				if (!source && value == generated.end())
				{
					ZONETOOL_WARNING("Material \"%s\" has no constant %u", asset->name, techset.constants[i]);
				}

				auto& constant = constants.emplace_back();
				constant.index = static_cast<unsigned char>(i);
				if (source)
				{
					std::copy_n(source->literal, 4, constant.literal);
				}
				else if (value != generated.end())
				{
					std::ranges::copy(value->second, constant.literal);
				}
			}

			result->constantTable = allocate_constants(constants, result->constantCount, allocator);
			result->constantBufferIndex = allocator.allocate_array<unsigned char>(target::TECHNIQUE_COUNT);
			std::memset(result->constantBufferIndex, 0xFF, target::TECHNIQUE_COUNT);
			return result;
		}

		std::string dump_native(const Material* asset, const std::string& name, const techset::native::geometry type,
			const native_constants& generated, const std::function<void(target::Material&)>& adjust = {})
		{
			const auto* native = techset::native::convert(asset, type);
			if (!native)
			{
				ZONETOOL_ERROR("Material \"%s\" has no native techset", name.data());
				return {};
			}

			utils::memory::allocator allocator;
			auto* converted = convert_native(asset, name, *native, generated, allocator);
			if (adjust)
			{
				adjust(*converted);
			}

			zonetool::iw8::material::dump(converted);
			add_image_reference_rows(converted);
			add_csv_row("material", name);
			return name;
		}

		void dump_simple(Material* asset, const techset::native::geometry type)
		{
			if (!asset || !mark_dumped(ASSET_TYPE_MATERIAL, asset->name))
			{
				return;
			}

			const std::string name = asset->name;
			asset = find_loaded(asset);
			dump_native(asset, name, type, {}, [&](target::Material& converted)
			{
				if (type == techset::native::geometry::dynamic_model && is_sight_glass(asset))
				{
					converted.surfaceFlags = 0x1380000;
					converted.sortKey = is_ads_sight_glass(asset) ? 34 : 30;
					converted.flags = 0;
				}
			});
		}

	}

	void dump(Material* asset)
	{
		if (!asset || asset->name[0] == '*' || has_techset_token(asset, "sky")) // dump_lit and dump_sky write the generated variants
		{
			return;
		}

		dump_simple(asset, techset::native::geometry::dynamic_model);
	}

	void dump_effect(Material* asset)
	{
		if (!asset || !mark_dumped(ASSET_TYPE_MATERIAL, asset->name))
		{
			return;
		}

		asset = find_loaded(asset);
		dump_native(asset, asset->name, get_effect_geometry(asset), make_atlas_constants(asset));
	}

	void dump_sun(Material* asset)
	{
		dump_simple(asset, techset::native::geometry::sun_sprite);
	}

	std::string dump_decal(Material* asset)
	{
		asset = find_loaded(asset);
		const auto name = get_decal_name(asset);
		if (!mark_dumped(ASSET_TYPE_MATERIAL, name))
		{
			return name;
		}

		utils::memory::allocator allocator;
		const auto converted = convert_decal(asset, name, allocator);
		zonetool::iw8::decal_volume_material::dump(converted->decalVolumeMaterial);
		zonetool::iw8::material::dump(converted);
		add_csv_row("require", "techsets_common");
		add_csv_row("techset", ",null");
		add_csv_row("decalvolumematerial", name);
		add_csv_row("material", name);
		return name;
	}

	void dump_2d(Material* asset)
	{
		dump_simple(asset, techset::native::geometry::interface_2d);
	}

	std::string dump_lit(Material* asset, const techset::native::geometry type)
	{
		if (!asset || !asset->name)
		{
			return {};
		}

		static std::unordered_map<std::string, std::string> names;
		const auto [entry, inserted] = names.try_emplace(get_lit_name(asset->name, type));
		if (inserted)
		{
			entry->second = dump_native(find_loaded(asset), entry->first, type, {});
		}

		return entry->second;
	}

	std::string dump_glass_piece(Material* asset, const bool shattered)
	{
		const std::string_view source_name = asset->name;
		const auto name = "g/"s + std::string(source_name.starts_with("m/") ? source_name.substr(2) : source_name);
		if (mark_dumped(ASSET_TYPE_MATERIAL, name))
		{
			dump_native(find_loaded(asset), name, techset::native::geometry::glass_piece, {}, [&](target::Material& converted)
			{
				converted.contents = shattered ? 0x2010 : 0x10; // TODO: stock g/com_glass_clear_shattered, g/glass_dirty_old_01 values
				converted.surfaceFlags = shattered ? 0x4C4000 : 0x480000;
			});
		}

		return name;
	}

	std::string dump_sky(Material* asset, const std::array<float, 3>& rotation_angles)
	{
		if (!asset || !asset->name)
		{
			return {};
		}

		const auto name = get_lit_name(asset->name, techset::native::geometry::world);
		if (mark_dumped(ASSET_TYPE_MATERIAL, name))
		{
			dump_native(find_loaded(asset), name, techset::native::geometry::world, make_sky_constants(rotation_angles));
		}

		return name;
	}

	unsigned char get_world_sort_key(Material* asset)
	{
		const auto* native = asset && asset->name
			? techset::native::convert(find_loaded(asset), techset::native::geometry::world) : nullptr;
		return native ? get_sort_key(find_loaded(asset), *native) : 0;
	}

	zonetool::iw8::GfxSModelSurfCullType get_smodel_cull_type(Material* asset)
	{
		if (!asset)
		{
			return zonetool::iw8::SMODEL_SURF_CULL_OPAQUE;
		}

		asset = find_loaded(asset);
		const auto back_face = (asset->stateFlags & STATE_FLAG_CULL_MASK) == STATE_FLAG_CULL_BACK;
		const auto cull_type = (asset->stateFlags & STATE_FLAG_DECAL)
			? (back_face ? zonetool::iw8::SMODEL_SURF_CULL_DECAL : zonetool::iw8::SMODEL_SURF_CULL_DECAL_DOUBLE_SIDED)
			: (back_face ? zonetool::iw8::SMODEL_SURF_CULL_OPAQUE : zonetool::iw8::SMODEL_SURF_CULL_DOUBLE_SIDED);
		return is_animated(asset) ? static_cast<zonetool::iw8::GfxSModelSurfCullType>(cull_type & ~zonetool::iw8::SMODEL_SURF_CULL_ENABLED) : cull_type;
	}

	zonetool::iw8::CameraRegion get_smodel_camera_region(Material* asset)
	{
		asset = asset ? find_loaded(asset) : nullptr;
		const auto* native = asset ? techset::native::convert(asset, techset::native::geometry::static_model) : nullptr;
		return native ? get_camera_region(asset, *native) : zonetool::iw8::CAMERA_REGION_LIT_OPAQUE;
	}

	bool is_animated(Material* asset)
	{
		asset = asset ? find_loaded(asset) : nullptr;
		return asset && has_techset_token(asset, "flagext") && find_constant(asset, "flagParms");
	}

	bool is_visible(Material* asset)
	{
		asset = asset ? find_loaded(asset) : nullptr;
		return asset && (is_scope_stencil(asset) || !is_shadow_only(asset));
	}

	bool is_native_effect(Material* asset)
	{
		asset = asset ? find_loaded(asset) : nullptr;
		return asset && techset::native::convert(asset, get_effect_geometry(asset));
	}

	zonetool::iw8::GfxSModelSurfEmitType get_smodel_emit_type(Material* asset)
	{
		auto emit_type = zonetool::iw8::SMODEL_SURF_EMIT_NONE | zonetool::iw8::SMODEL_SURF_EMIT_MAIN_VIEW | zonetool::iw8::SMODEL_SURF_EMIT_SHADOW;
		asset = asset ? find_loaded(asset) : nullptr;
		const auto* native = asset ? techset::native::convert(asset, techset::native::geometry::static_model) : nullptr;
		if (native && !native->visible)
		{
			emit_type &= ~zonetool::iw8::SMODEL_SURF_EMIT_MAIN_VIEW;
		}

		if (native && !native->casts_shadow)
		{
			emit_type &= ~zonetool::iw8::SMODEL_SURF_EMIT_SHADOW;
		}

		return static_cast<zonetool::iw8::GfxSModelSurfEmitType>(emit_type);
	}

	shader::vertex_layer_format get_world_layer_format(Material* asset)
	{
		asset = asset ? find_loaded(asset) : nullptr;
		const auto* techset = asset ? techset::native::find_loaded_techset(asset) : nullptr;
		return shader::get_vertex_layer_format(techset ? techset->worldVertFormat : 0);
	}

}
