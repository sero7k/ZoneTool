#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"

#include "gfximage.hpp"

#include <iw9/zone/loader.hpp>

#include <game.hpp>
#include <io/game_files.hpp>

#include <DirectXPackedVector.h>
#include <objidl.h>
#include <dxcapi.h>

#include <bit>
#include <filesystem>

namespace zonetool::iw9
{
	const game& definition();
}

namespace zonetool::iw8::converter::iw9::material
{
	namespace
	{
		namespace target = zonetool::iw9;

		// TODO: replace the stock IW9 techsets with a native techset port
		const char* const stock_material_zone = "mp_fort";
		const char* const stock_techset_zone = "techsets_mp_fort";
		const char* const common_techset_zones[] = {"techsets_global", "techsets_global_shared_mp", "techsets_global_stream_mp", "techsets_ingame",
			"techsets_ingame_base_mp", "techsets_ingame_mp", "techsets_ingame_shared_mp"};

		const std::uint64_t identity_normal_image = 0x5C2D1C3E952CB190;
		constexpr std::uint64_t effect_donor_techset = 0x0E918D0B921DDBDD;

		std::unordered_set<std::uint64_t> donor_techsets;
		bool needs_smodel_effect_techset = false;
		std::unordered_set<std::uint64_t> common_techsets;
		std::unordered_set<std::uint64_t> alpha_test_techsets;
		std::unordered_set<std::uint64_t> wind_techsets;
		std::unordered_set<std::uint64_t> two_sided_techsets;
		std::unordered_set<std::string> dumped_materials;

		std::uint64_t hash_value(const target::XHash hash)
		{
			return hash.value & 0x7FFFFFFFFFFFFFFF;
		}

		std::uint64_t builtin_image(const std::string_view name)
		{
			return target::xhash(name).value;
		}

		int popcount_layers(const unsigned char mask)
		{
			return std::popcount(static_cast<unsigned int>(mask & 0xF));
		}

		bool is_unused_layer_image(const std::uint64_t image)
		{
			return image == builtin_image("$white");
		}

		std::unordered_set<std::uint64_t> inline_hashes(const target::loaded_zone& zone, const target::XAssetType type)
		{
			std::unordered_set<std::uint64_t> hashes;
			for (const auto& asset : zone.assets)
			{
				if (!asset.referenced && asset.type == type)
				{
					hashes.emplace(hash_value(*target::get_asset_loader(type).hash(asset.header)));
				}
			}

			return hashes;
		}

		std::unordered_set<std::uint64_t> inline_techset_hashes(const target::loaded_zone& zone)
		{
			std::unordered_set<std::uint64_t> hashes;
			for (const auto& asset : zone.assets)
			{
				if (asset.referenced || asset.type != target::ASSET_TYPE_TECHNIQUE_SET)
				{
					continue;
				}

				const auto* techset = static_cast<const target::MaterialTechniqueSet*>(asset.header);
				if (techset->unknown8 & 0x1001)
				{
					continue;
				}

				hashes.emplace(hash_value(techset->name));
				if (techset->unknown8 & target::TECHSET_FLAG_ALPHA_TEST)
				{
					alpha_test_techsets.emplace(hash_value(techset->name));
				}

				if (techset->unknown8 & target::TECHSET_FLAG_WIND)
				{
					wind_techsets.emplace(hash_value(techset->name));
				}

				if (techset->maskedTechniques && target::get_technique_count(techset) && techset->maskedTechniques[0]
					&& (techset->maskedTechniques[0]->unknown88 & 1) == 0)
				{
					two_sided_techsets.emplace(hash_value(techset->name));
				}
			}

			return hashes;
		}

		std::unique_ptr<target::loaded_zone> load_iw9_zone(const char* zone_name)
		{
			const auto path = game_files::find_zone(zone_name);
			if (!path)
			{
				ZONETOOL_WARNING("IW9 zone \"%s\" is missing", zone_name);
				return {};
			}

			return target::load_zone(*path);
		}

		stock_material make_stock_material(const target::Material* material, const std::unordered_set<std::uint64_t>& map_images)
		{
			stock_material stock{};
			stock.techset = hash_value(material->techniqueSet->name);
			stock.techset_common = common_techsets.contains(stock.techset);
			stock.material_type = material->unknown10;
			stock.contents = material->contents;
			stock.camera_region = material->cameraRegion;
			stock.sort_key = material->sortKey;
			stock.unknown17 = material->unknown17;
			stock.unknown1A = material->unknown1A;
			std::memcpy(stock.unknown40, material->unknown40, sizeof(stock.unknown40));
			stock.layer_count = popcount_layers(static_cast<unsigned char>(material->unknown40[3]));

			for (auto i = 0; material->textureTable && i < material->textureCount; i++)
			{
				const auto& texture = material->textureTable[i];
				const auto image = texture.image ? hash_value(texture.image->name) : 0;
				stock.textures.push_back({texture.index, image, !map_images.contains(image)});
				if (texture.index < 4 && !is_unused_layer_image(image))
				{
					stock.used_layer_count++;
				}

				stock.alpha |= texture.index == target::MATERIAL_TEXTURE_LAYER_ALPHA;
				stock.sky |= texture.index == target::MATERIAL_TEXTURE_SKY;
			}

			stock.no_cull = (material->surfaceFlags & 0x10000u) != 0;
			stock.two_sided = stock.no_cull || two_sided_techsets.contains(stock.techset);
			stock.atlas = material->textureAtlasRowCount > 1 || material->textureAtlasColumnCount > 1;
			for (auto i = 0; material->constantTable && i < material->constantCount; i++)
			{
				const auto& constant = material->constantTable[i];
				if (constant.index == target::MATERIAL_CONSTANT_LAYER_FLAGS)
				{
					const auto* flags = reinterpret_cast<const target::MaterialLayerFlagsConstant*>(constant.literal);
					stock.alpha_test |= (flags->flags & target::MATERIAL_LAYER_ALPHA_TEST) != 0 && alpha_test_techsets.contains(stock.techset);
				}

				if (constant.index == target::MATERIAL_CONSTANT_FLAG_PARMS)
				{
					stock.wind |= wind_techsets.contains(stock.techset);
				}

				if (constant.index == 56)
				{
					stock.has_fade = true;
				}

				if (constant.index >= 40 && constant.index <= 42)
				{
					stock.has_glass_parms = true;
				}

				stock.constants.push_back(constant);
			}

			return stock;
		}

		std::vector<stock_material> load_stock_materials()
		{
			std::vector<stock_material> materials;

			auto previous_files = game_files::exchange(target::definition().open_files(iw9_folder()));
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			for (const auto* zone_name : common_techset_zones)
			{
				const auto database = db_create();
				db_scope scope(*database);
				if (const auto zone = load_iw9_zone(zone_name))
				{
					common_techsets.merge(inline_techset_hashes(*zone));
				}
			}

			std::unordered_set<std::uint64_t> donor_available;
			{
				const auto database = db_create();
				db_scope scope(*database);
				if (const auto zone = load_iw9_zone(stock_techset_zone))
				{
					donor_available = inline_techset_hashes(*zone);
				}
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = load_iw9_zone(stock_material_zone);
			if (!zone)
			{
				return materials;
			}

			const auto map_images = inline_hashes(*zone, target::ASSET_TYPE_IMAGE);
			for (const auto& asset : zone->assets)
			{
				const auto* material = static_cast<const target::Material*>(asset.header);
				if (asset.referenced || asset.type != target::ASSET_TYPE_MATERIAL || material->unknown10 == target::MATERIAL_UNKNOWN10_DECAL_VOLUME
					|| !material->techniqueSet)
				{
					continue;
				}

				const auto techset = hash_value(material->techniqueSet->name);
				if (common_techsets.contains(techset) || donor_available.contains(techset))
				{
					materials.emplace_back(make_stock_material(material, map_images));
				}
			}

			std::unordered_map<std::uint64_t, int> uses;
			for (const auto& stock : materials)
			{
				uses[stock.techset]++;
			}

			std::ranges::stable_sort(materials, [&uses](const stock_material& a, const stock_material& b) { return uses[a.techset] > uses[b.techset]; });
			return materials;
		}

		const std::vector<stock_material>& stock_materials()
		{
			static const auto materials = load_stock_materials();
			return materials;
		}

		int convert_texture_index(const unsigned char index)
		{
			const std::pair<int, int> layer_textures[] =
			{
				{MATERIAL_TEXTURE_LAYER_COLOR, target::MATERIAL_TEXTURE_LAYER_COLOR},
				{MATERIAL_TEXTURE_LAYER_NORMAL, target::MATERIAL_TEXTURE_LAYER_NORMAL},
				{MATERIAL_TEXTURE_LAYER_EMISSIVE, target::MATERIAL_TEXTURE_LAYER_EMISSIVE},
				{MATERIAL_TEXTURE_LAYER_MASK, target::MATERIAL_TEXTURE_LAYER_MASK},
				{MATERIAL_TEXTURE_LAYER_TINT_MASK, target::MATERIAL_TEXTURE_LAYER_TINT_MASK},
				{MATERIAL_TEXTURE_LAYER_ALPHA, target::MATERIAL_TEXTURE_LAYER_ALPHA},
			};

			for (const auto& [source, converted] : layer_textures)
			{
				if (index >= source && index < source + 4)
				{
					return converted + index - source;
				}
			}

			switch (index)
			{
			case MATERIAL_TEXTURE_SKY: return target::MATERIAL_TEXTURE_SKY;
			case MATERIAL_TEXTURE_SKY_THERMAL: return target::MATERIAL_TEXTURE_SKY_THERMAL;
			case MATERIAL_TEXTURE_PROXY_UNKNOWN159: return target::MATERIAL_TEXTURE_PROXY_UNKNOWN79;
			case MATERIAL_TEXTURE_PROXY_UNKNOWN160: return target::MATERIAL_TEXTURE_PROXY_UNKNOWN80;
			case MATERIAL_TEXTURE_PROXY_UNKNOWN161: return target::MATERIAL_TEXTURE_PROXY_UNKNOWN81;
			case MATERIAL_TEXTURE_PROXY_SPECULAR: return target::MATERIAL_TEXTURE_PROXY_SPECULAR;
			case MATERIAL_TEXTURE_PROXY_UNKNOWN163: return target::MATERIAL_TEXTURE_PROXY_UNKNOWN83;
			case MATERIAL_TEXTURE_PROXY_UNKNOWN164: return target::MATERIAL_TEXTURE_PROXY_UNKNOWN84;
			default: return -1;
			}
		}

		int convert_constant_index(const unsigned char index)
		{
			switch (index)
			{
			case MATERIAL_CONSTANT_FLAG_PARMS:
			case MATERIAL_CONSTANT_FLAG_WAVE_0:
			case MATERIAL_CONSTANT_FLAG_WAVE_1:
			case MATERIAL_CONSTANT_FLAG_WAVE_2:
				return index - 48;
			case 87:
			case 88:
			case 89:
			case 94:
			case 95:
				return index - 47;
			case 107:
			case 108:
			case 109:
				return index - 46;
			case 128:
				return target::MATERIAL_CONSTANT_SKY;
			case 130:
			case 131:
				return index - 50;
			default:
				return -1;
			}
		}

		unsigned int convert_material_type(const unsigned int type)
		{
			auto base = type & 0xFFFF0000;
			if (base == 0xB0000)
			{
				base = 0x90000;
			}

			return base | ((type & 0x0C) >> 1);
		}

		unsigned char convert_camera_region(const CameraRegion region)
		{
			switch (region)
			{
			case CAMERA_REGION_LIT_TRANS:
				return 1;
			case CAMERA_REGION_EMISSIVE:
				return 2;
			default:
				return 0;
			}
		}

		unsigned int convert_contents(const Material* asset)
		{
			if (asset->contents == 0x2010)
			{
				return 0x810;
			}

			if (asset->contents & 1)
			{
				return 0x2C73B6C0;
			}

			if (asset->contents)
			{
				ZONETOOL_WARNING("material \"%s\": contents 0x%X have no IW9 value", asset->name, asset->contents);
			}

			return 0;
		}

		std::optional<std::uint64_t> default_image(const unsigned char index)
		{
			if (index < 4 || (index >= 12 && index < 16) || (index >= 34 && index < 42))
			{
				return builtin_image("$white");
			}

			if (index < 8)
			{
				return identity_normal_image;
			}

			if (index < 12 || (index >= 16 && index < 20) || (index >= 30 && index < 34) || index == 50)
			{
				return builtin_image("$black");
			}

			return {};
		}

		std::map<int, const GfxImage*> get_textures(const Material* asset)
		{
			std::map<int, const GfxImage*> textures;
			std::vector<int> dropped;
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				if (!texture.image || !texture.image->name)
				{
					continue;
				}

				if (const auto index = convert_texture_index(texture.index); index >= 0)
				{
					textures[index] = texture.image;
				}
				else if (texture.image->name[0] != '$')
				{
					dropped.push_back(texture.index);
				}
			}

			if (!dropped.empty())
			{
				std::string indexes;
				for (const auto index : dropped)
				{
					indexes += std::format(" {}", index);
				}

				ZONETOOL_WARNING("material \"%s\": IW8 texture slots%s have no IW9 slot", asset->name, indexes.data());
			}

			if ((asset->surfaceFlags & SURFACE_FLAG_SKY) != 0 && !textures.contains(target::MATERIAL_TEXTURE_SKY))
			{
				if (const auto it = textures.find(target::MATERIAL_TEXTURE_LAYER_COLOR); it != textures.end())
				{
					textures[target::MATERIAL_TEXTURE_SKY] = it->second;
					textures.erase(it);
				}
			}

			return textures;
		}

		int get_layer_count(const std::map<int, const GfxImage*>& textures)
		{
			auto count = 0;
			for (auto index = 0; index < 4; index++)
			{
				count += textures.contains(index);
			}

			return count;
		}

		int count_foreign_textures(const stock_material& stock, const std::map<int, const GfxImage*>& textures)
		{
			auto count = 0;
			for (const auto& texture : stock.textures)
			{
				count += !texture.common && !textures.contains(texture.index) && !default_image(texture.index);
			}

			return count;
		}

		int count_missing_textures(const stock_material& stock, const std::map<int, const GfxImage*>& textures)
		{
			auto count = 0;
			for (const auto& [index, image] : textures)
			{
				count += image->name[0] != '$'
					&& std::ranges::none_of(stock.textures, [index](const stock_texture& texture) { return texture.index == index; });
			}

			return count;
		}

		int get_sort_class(const unsigned char sort_key)
		{
			return sort_key < 7 ? 0 : sort_key < 24 ? 1 : 2; // opaque, decal, blend
		}

		std::uint64_t get_techset_features(const Material* asset)
		{
			if (!asset->techniqueSet || !asset->techniqueSet->name)
			{
				return 0;
			}

			const std::string_view name = asset->techniqueSet->name;
			for (const auto* alpha : {"_ta0_", "_ta1_", "_tca_", "_tom_"})
			{
				if (const auto pos = name.find(alpha); pos != std::string_view::npos)
				{
					auto features = 0ull;
					std::from_chars(name.data() + pos + 5, name.data() + name.size(), features, 16);
					return features;
				}
			}

			return 0;
		}

		bool has_flag_wind(const Material* asset, const std::uint64_t features)
		{
			if (!(features & TECHSET_FEATURE_WIND))
			{
				return false;
			}

			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (asset->constantTable[i].index == MATERIAL_CONSTANT_FLAG_PARMS)
				{
					return true;
				}
			}

			return false;
		}

		bool has_techset_substring(const Material* asset, const std::string_view token)
		{
			return asset && asset->techniqueSet && asset->techniqueSet->name
				&& std::string_view(asset->techniqueSet->name).find(token) != std::string_view::npos;
		}

		bool is_multiply_material(const Material* asset)
		{
			return has_techset_substring(asset, "_multiply_");
		}

		bool is_unlit_additive_material(const Material* asset)
		{
			return has_techset_substring(asset, "_unlit_add_");
		}

		bool is_unlit_opaque_material(const Material* asset)
		{
			return has_techset_substring(asset, "_unlit_opaque");
		}

		bool is_smodel_unlit_add_effect(const Material* asset)
		{
			return asset && convert_material_type(asset->materialType) == 0x00090000
				&& has_techset_substring(asset, "_unlit_add_effect");
		}

		std::uint64_t smodel_effect_techset_hash()
		{
			return hash_value(target::xhash("iw8_iw9_smodel_effect_add_2s"));
		}

		std::uint64_t smodel_effect_ps_hash()
		{
			return hash_value(target::xhash("iw8_iw9_smodel_effect_add_ps"));
		}

		const stock_material* find_stock_material(const Material* asset, const std::map<int, const GfxImage*>& textures)
		{
			if (is_smodel_unlit_add_effect(asset))
			{
				for (const auto& stock : stock_materials())
				{
					if (stock.techset == effect_donor_techset && stock.constants.size() == 22 && stock.textures.size() == 30
						&& stock.textures[8].index == target::MATERIAL_TEXTURE_LAYER_EMISSIVE)
					{
						return &stock;
					}
				}
			}

			const auto type = convert_material_type(asset->materialType);
			const auto multiply = is_multiply_material(asset);
			const auto unlit_add = is_unlit_additive_material(asset);
			const auto region = (unlit_add || multiply) ? static_cast<unsigned char>(1)
				: convert_camera_region(asset->cameraRegion);
			const auto alpha = unlit_add || textures.contains(target::MATERIAL_TEXTURE_LAYER_ALPHA);
			const auto alpha_test = has_techset_substring(asset, "_alt_");
			const auto features = get_techset_features(asset);
			const auto wind = has_flag_wind(asset, features);
			const auto two_sided = (features & TECHSET_FEATURE_TWO_SIDED) != 0 || has_techset_substring(asset, "_2s");
			const auto layers = get_layer_count(textures);
			const auto sort_class = (unlit_add || multiply) ? 2 : get_sort_class(asset->sortKey);
			const auto sky = textures.contains(target::MATERIAL_TEXTURE_SKY);
			const auto atlas = asset->textureAtlasRowCount > 1 || asset->textureAtlasColumnCount > 1;
			auto has_fade = false;
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (asset->constantTable[i].index == 109)
				{
					has_fade = true;
					break;
				}
			}

			using filter = std::function<bool(const stock_material&)>;
			const filter filters[] =
			{
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!wind || s.wind) && s.two_sided == two_sided && s.alpha == alpha; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!wind || s.wind) && s.two_sided == two_sided; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && s.two_sided == two_sided && s.alpha == alpha; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && s.two_sided == two_sided; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!wind || s.wind) && (!two_sided || s.two_sided) && s.alpha == alpha; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!wind || s.wind) && (!two_sided || s.two_sided); },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!two_sided || s.two_sided) && s.alpha == alpha; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && (!two_sided || s.two_sided); },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region && s.alpha == alpha; },
				[&](const stock_material& s) { return s.material_type == type && s.camera_region == region; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!wind || s.wind) && s.two_sided == two_sided && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!wind || s.wind) && s.two_sided == two_sided; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && s.two_sided == two_sided && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && s.two_sided == two_sided; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!wind || s.wind) && (!two_sided || s.two_sided) && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!wind || s.wind) && (!two_sided || s.two_sided); },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!two_sided || s.two_sided) && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && (!two_sided || s.two_sided); },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && s.camera_region == region; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000) && (!two_sided || s.two_sided) && s.alpha == alpha; },
				[&](const stock_material& s) { return (s.material_type & 0xFFFF0000) == (type & 0xFFFF0000); },
			};

			const auto score = [&](const stock_material& s)
			{
				return std::tuple(unlit_add && s.has_glass_parms, !has_fade && s.has_fade, s.sort_key != asset->sortKey,
					count_missing_textures(s, textures), count_foreign_textures(s, textures),
					std::abs(s.used_layer_count - layers), std::abs(s.layer_count - layers));
			};

			if ((type & 0xFFFF0004) == 0x00090004)
			{
				for (const auto same_alpha_test : {true, false})
				{
					for (const auto same_sort_class : {true, false})
					{
						const stock_material* best{};
						for (const auto& stock : stock_materials())
						{
							if (stock.sky == sky && (stock.material_type & 0xFFFF0004) == 0x00090004 && stock.camera_region == region
								&& (!same_alpha_test || stock.alpha_test == alpha_test)
								&& (!same_sort_class || get_sort_class(stock.sort_key) == sort_class)
								&& (!best || score(stock) < score(*best)))
							{
								best = &stock;
							}
						}

						if (best)
						{
							return best;
						}
					}
				}
			}

			for (const auto same_atlas : {true, false})
			{
				for (const auto same_alpha_test : {true, false})
				{
					for (const auto same_sort_class : {true, false})
					{
						for (const auto& accept : filters)
						{
							const stock_material* best{};
							for (const auto& stock : stock_materials())
							{
								if (stock.sky == sky && (!same_atlas || stock.atlas == atlas)
									&& (!same_alpha_test || stock.alpha_test == alpha_test)
									&& (!same_sort_class || get_sort_class(stock.sort_key) == sort_class)
									&& (!unlit_add || stock.alpha) && accept(stock)
									&& (!best || score(stock) < score(*best)))
								{
									best = &stock;
								}
							}

							if (best)
							{
								return best;
							}
						}
					}
				}
			}

			for (const auto same_alpha_test : {true, false})
			{
				for (const auto same_sort_class : {true, false})
				{
					const stock_material* best{};
					for (const auto& stock : stock_materials())
					{
						if (stock.sky == sky && stock.camera_region == region
							&& (!same_alpha_test || stock.alpha_test == alpha_test)
							&& (!same_sort_class || get_sort_class(stock.sort_key) == sort_class)
							&& (!best || score(stock) < score(*best)))
						{
							best = &stock;
						}
					}

					if (best)
					{
						return best;
					}
				}
			}

			return nullptr;
		}

		target::GfxImage* image_reference(const std::uint64_t hash, utils::memory::allocator& allocator)
		{
			const auto image = allocator.allocate<target::GfxImage>();
			image->name.value = hash;
			add_csv_row(target::type_to_string(target::ASSET_TYPE_IMAGE), ","s + target::xhash_name(image->name));
			return image;
		}

		target::GfxImage* convert_image(const GfxImage* image, utils::memory::allocator& allocator)
		{
			if (image->name[0] == '$')
			{
				return image_reference(builtin_image(image->name), allocator);
			}

			if (auto* loaded = static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image->name)))
			{
				gfximage::dump(loaded);
			}

			const auto result = allocator.allocate<target::GfxImage>();
			result->name = name(image->name);
			return result;
		}

		bool is_2d_material(const Material* asset)
		{
			return asset->techniqueSet && asset->techniqueSet->name && std::string_view(asset->techniqueSet->name).find("_2d_rpl_") != std::string_view::npos
				&& asset->textureCount == 1 && asset->textureTable && asset->textureTable[0].image && asset->textureTable[0].image->name;
		}

		target::Material* convert_2d(const char* material_name, const GfxImage* image, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::Material>();
			result->name = name(material_name);
			result->contents = 0x2C73B6C0;
			result->surfaceFlags = 0x00010000;
			result->cameraRegion = 1;
			result->sortKey = 0x1E;
			result->textureAtlasRowCount = 1;
			result->textureAtlasColumnCount = 1;
			result->unknown40[10] = 0x08;
			result->unknown40[22] = 0x04;
			result->unknown58 = 0x2C;

			constexpr std::uint64_t techset_2d = 0x64804A97DAD66DC8;
			result->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			result->techniqueSet->name.value = techset_2d;
			add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), ","s + target::xhash_name(result->techniqueSet->name));

			result->textureCount = 1;
			result->textureTable = allocator.allocate_array<target::MaterialTextureDef>(1);
			result->textureTable[0].index = 0x4D;
			result->textureTable[0].image = convert_image(image, allocator);

			result->constantCount = 1;
			result->constantTable = allocator.allocate_array<target::MaterialConstantDef>(1);
			result->constantTable[0].index = 0x4C;
			std::fill_n(result->constantTable[0].literal, 4, 1.0f);
			return result;
		}

		bool is_iw7_sky_material(const Material* asset)
		{
			if (!asset || (asset->surfaceFlags & SURFACE_FLAG_SKY) == 0 || !asset->textureTable)
			{
				return false;
			}

			auto has_color = false;
			auto has_sky = false;
			for (auto i = 0; i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable[i];
				if (!texture.image || !texture.image->name)
				{
					continue;
				}

				has_color |= texture.index == MATERIAL_TEXTURE_LAYER_COLOR;
				has_sky |= texture.index == MATERIAL_TEXTURE_SKY;
			}

			return has_color && !has_sky;
		}

		target::MaterialTextureDef* convert_textures(const Material* asset, const stock_material& stock, const std::map<int, const GfxImage*>& textures,
			utils::memory::allocator& allocator)
		{
			const auto iw7_sky = is_iw7_sky_material(asset);
			const auto multiply = is_multiply_material(asset);
			const auto smodel_effect = is_smodel_unlit_add_effect(asset) && stock.techset == effect_donor_techset;
			const auto unlit_add = is_unlit_additive_material(asset) && !smodel_effect;
			const auto unlit_opaque = is_unlit_opaque_material(asset);
			std::pair<target::GfxImage*, target::GfxImage*> add_images{};
			if (unlit_add)
			{
				const auto color_it = textures.find(target::MATERIAL_TEXTURE_LAYER_COLOR);
				if (color_it != textures.end())
				{
					add_images = gfximage::dump_additive_emissive_mask(color_it->second, allocator);
				}
			}

			const auto result = allocator.allocate_array<target::MaterialTextureDef>(stock.textures.size());
			for (std::size_t i = 0; i < stock.textures.size(); i++)
			{
				const auto& texture = stock.textures[i];
				result[i].index = texture.index;
				if (smodel_effect)
				{
					if (texture.index == target::MATERIAL_TEXTURE_LAYER_EMISSIVE)
					{
						const auto color_it = textures.find(target::MATERIAL_TEXTURE_LAYER_COLOR);
						result[i].image = color_it != textures.end() ? convert_image(color_it->second, allocator)
							: image_reference(builtin_image("$black"), allocator);
					}
					else if (const auto image = default_image(texture.index))
					{
						result[i].image = image_reference(*image, allocator);
					}
					else if (texture.common)
					{
						result[i].image = image_reference(texture.image, allocator);
					}
					else
					{
						result[i].image = image_reference(builtin_image("$white"), allocator);
					}
				}
				else if (multiply && texture.index == target::MATERIAL_TEXTURE_LAYER_COLOR)
				{
					result[i].image = image_reference(builtin_image("$black"), allocator);
				}
				else if (multiply && texture.index == target::MATERIAL_TEXTURE_LAYER_MASK)
				{
					const auto color_it = textures.find(target::MATERIAL_TEXTURE_LAYER_COLOR);
					const auto alpha_img = color_it != textures.end() ? gfximage::dump_multiply_alpha(color_it->second, allocator) : nullptr;
					result[i].image = alpha_img ? alpha_img : image_reference(builtin_image("$black"), allocator);
				}
				else if (unlit_add && texture.index == target::MATERIAL_TEXTURE_LAYER_COLOR)
				{
					result[i].image = image_reference(builtin_image("$black"), allocator);
				}
				else if (unlit_add && texture.index == target::MATERIAL_TEXTURE_LAYER_MASK)
				{
					result[i].image = add_images.second ? add_images.second : image_reference(builtin_image("$black"), allocator);
				}
				else if (unlit_add && texture.index == target::MATERIAL_TEXTURE_LAYER_ALPHA)
				{
					result[i].image = image_reference(builtin_image("$white"), allocator);
				}
				else if (unlit_add && texture.index == target::MATERIAL_TEXTURE_LAYER_EMISSIVE)
				{
					result[i].image = add_images.first ? add_images.first : image_reference(builtin_image("$black"), allocator);
				}
				else if (unlit_opaque && texture.index == target::MATERIAL_TEXTURE_LAYER_EMISSIVE)
				{
					const auto color_it = textures.find(target::MATERIAL_TEXTURE_LAYER_COLOR);
					result[i].image = color_it != textures.end() ? convert_image(color_it->second, allocator)
						: image_reference(builtin_image("$black"), allocator);
				}
				else if (const auto found = textures.find(texture.index); found != textures.end())
				{
					if (iw7_sky && texture.index == target::MATERIAL_TEXTURE_SKY)
					{
						if (auto* loaded = static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, found->second->name)))
						{
							gfximage::dump_octahedron_sky(loaded);
						}
					}

					result[i].image = convert_image(found->second, allocator);
				}
				else if (const auto image = default_image(texture.index))
				{
					result[i].image = image_reference(*image, allocator);
				}
				else if (texture.common)
				{
					result[i].image = image_reference(texture.image, allocator);
				}
				else
				{
					ZONETOOL_WARNING("material \"%s\": IW9 texture slot %d has no image, it uses $white", asset->name, texture.index);
					result[i].image = image_reference(builtin_image("$white"), allocator);
				}
			}

			return result;
		}

		template <typename T>
		const T* find_constant(const Material* asset, const int index)
		{
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				if (asset->constantTable[i].index == index)
				{
					return reinterpret_cast<const T*>(asset->constantTable[i].literal);
				}
			}

			return nullptr;
		}

		template <typename T>
		T* find_constant(const target::Material* material, const int index)
		{
			for (auto i = 0; i < material->constantCount; i++)
			{
				if (material->constantTable[i].index == index)
				{
					return reinterpret_cast<T*>(material->constantTable[i].literal);
				}
			}

			return nullptr;
		}

		bool has_texture(const target::Material* material, const int index)
		{
			for (auto i = 0; i < material->textureCount; i++)
			{
				const auto& texture = material->textureTable[i];
				if (texture.index == index)
				{
					return hash_value(texture.image->name) != default_image(texture.index);
				}
			}

			return false;
		}

		bool has_texture_slot(const target::Material* material, const int index)
		{
			for (auto i = 0; i < material->textureCount; i++)
			{
				if (material->textureTable[i].index == index)
				{
					return true;
				}
			}

			return false;
		}

		unsigned int get_layer_texture_flags(const target::Material* material, const int layer)
		{
			const std::pair<int, unsigned int> textures[] =
			{
				{target::MATERIAL_TEXTURE_LAYER_COLOR, target::MATERIAL_LAYER_HAS_COLOR},
				{target::MATERIAL_TEXTURE_LAYER_NORMAL, target::MATERIAL_LAYER_HAS_NORMAL},
				{target::MATERIAL_TEXTURE_LAYER_EMISSIVE, target::MATERIAL_LAYER_HAS_EMISSIVE},
				{target::MATERIAL_TEXTURE_LAYER_MASK, target::MATERIAL_LAYER_HAS_MASK},
				{target::MATERIAL_TEXTURE_LAYER_HEIGHT, target::MATERIAL_LAYER_HAS_HEIGHT},
				{target::MATERIAL_TEXTURE_LAYER_TINT_MASK, target::MATERIAL_LAYER_HAS_TINT_MASK},
				{target::MATERIAL_TEXTURE_LAYER_ALPHA, target::MATERIAL_LAYER_HAS_ALPHA},
				{target::MATERIAL_TEXTURE_LAYER_UNKNOWN38, target::MATERIAL_LAYER_HAS_UNKNOWN38},
			};

			auto flags = 0u;
			for (const auto& [index, flag] : textures)
			{
				flags |= has_texture(material, index + layer) ? flag : 0;
			}

			return flags;
		}

		unsigned int pack_r11g11b10f(const float x, const float y, const float z)
		{
			DirectX::PackedVector::XMFLOAT3PK packed;
			DirectX::PackedVector::XMStoreFloat3PK(&packed, DirectX::XMVectorSet(x, y, z, 0.0f));
			return packed.v;
		}

		unsigned char linear_to_srgb(const unsigned char value)
		{
			const auto linear = value / 255.0f;
			const auto srgb = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
			return static_cast<unsigned char>(std::lround(srgb * 255.0f));
		}

		unsigned char srgb_to_gamma2(const unsigned char value)
		{
			const auto srgb = value / 255.0f;
			const auto linear = srgb <= 0.04045f ? srgb / 12.92f : std::pow((srgb + 0.055f) / 1.055f, 2.4f);
			return static_cast<unsigned char>(std::lround(std::sqrt(linear) * 255.0f));
		}

		std::optional<std::array<unsigned char, 4>> get_average_color(const std::map<int, const GfxImage*>& textures, const int index)
		{
			const auto texture = textures.find(index);
			return texture != textures.end() ? gfximage::get_average_color(texture->second) : std::optional<std::array<unsigned char, 4>>{};
		}

		void clear_layer_constants(const target::Material* material, const int layer)
		{
			for (const auto index : {target::MATERIAL_CONSTANT_LAYER_FLAGS, target::MATERIAL_CONSTANT_LAYER_RANGES, target::MATERIAL_CONSTANT_LAYER_EMISSIVE,
				target::MATERIAL_CONSTANT_LAYER_COLOR, target::MATERIAL_CONSTANT_LAYER_GLOSS})
			{
				if (const auto literal = find_constant<vec4_t>(material, index + layer))
				{
					std::memset(literal, 0, sizeof(vec4_t));
				}
			}
		}

		void set_default_layer_constants(const target::Material* material, const int layer)
		{
			if (const auto ranges = find_constant<target::MaterialLayerRangesConstant>(material, target::MATERIAL_CONSTANT_LAYER_RANGES + layer))
			{
				*ranges = {.unknown0 = 0x0A, .unknown2 = 0x0101, .glossScale = 0xFF, .normalScale = 0xFF, .revealSharpness = pack_r11g11b10f(1.0f, 0.5f, 0.0f)};
			}

			if (const auto emissive = find_constant<target::MaterialLayerEmissiveConstant>(material, target::MATERIAL_CONSTANT_LAYER_EMISSIVE + layer))
			{
				*emissive = {.tint = {0xFF, 0xFF, 0xFF}, .color = 0x781E03C0, .unknown8 = 0x781E03C0, .unknownC = 0x3C00};
			}

			if (const auto color = find_constant<target::MaterialLayerColorConstant>(material, target::MATERIAL_CONSTANT_LAYER_COLOR + layer))
			{
				*color = {.tint = {0xFF, 0xFF, 0xFF}, .unknown7 = 0x0A, .unknown8 = {0x3C00, 0x3C00, 0x3C00, 0x3C00}};
			}

			if (const auto gloss = find_constant<target::MaterialLayerGlossConstant>(material, target::MATERIAL_CONSTANT_LAYER_GLOSS + layer))
			{
				*gloss = {.unknownC = {0x3C00, 0x3C00}};
			}
		}

		void convert_layer_ranges(const Material* asset, const target::Material* material, const int layer, const bool has_normal)
		{
			const auto ranges = find_constant<target::MaterialLayerRangesConstant>(material, target::MATERIAL_CONSTANT_LAYER_RANGES + layer);
			if (!ranges)
			{
				return;
			}

			if (const auto source = find_constant<MaterialLayerRangesConstant>(asset, MATERIAL_CONSTANT_LAYER_RANGES + layer))
			{
				ranges->unknown0 = source->unknown0 == 9 ? 0x0A : source->unknown0; // stock default
				ranges->glossScale = source->glossScale;
				ranges->glossOffset = source->glossOffset;
				ranges->normalScale = source->normalScale;
				ranges->unknown7 = source->unknown7;
			}

			if (!has_normal)
			{
				ranges->glossScale = 0;
				ranges->glossOffset = 0;
				ranges->normalScale = 0;
				ranges->unknown7 = 0;
			}

			if (layer == 0 && is_unlit_additive_material(asset))
			{
				ranges->unknown0 = 0;
				ranges->unknown2 = 0x0101;
			}

			if (const auto tint = find_constant<MaterialLayerTintConstant>(asset, MATERIAL_CONSTANT_LAYER_TINT + layer))
			{
				ranges->unknown8 = tint->unknown4;
				ranges->revealSharpness = pack_r11g11b10f(tint->revealSharpness / 255.0f, 0.5f, 0.0f);
			}
		}

		void convert_layer_color(const Material* asset, const target::Material* material, const std::map<int, const GfxImage*>& textures, const int layer)
		{
			const auto color = find_constant<target::MaterialLayerColorConstant>(material, target::MATERIAL_CONSTANT_LAYER_COLOR + layer);
			if (!color)
			{
				return;
			}

			if (layer == 0 && (is_multiply_material(asset) || is_unlit_additive_material(asset)))
			{
				color->tint[0] = color->tint[1] = color->tint[2] = 0xFF;
				color->averageColor[0] = color->averageColor[1] = color->averageColor[2] = 0;
				if (is_unlit_additive_material(asset))
				{
					color->unknown7 = 0;
				}
				return;
			}

			if (const auto tint = find_constant<MaterialLayerTintConstant>(asset, MATERIAL_CONSTANT_LAYER_TINT + layer))
			{
				std::ranges::transform(tint->tint, color->tint, linear_to_srgb);
			}

			if (const auto average = get_average_color(textures, target::MATERIAL_TEXTURE_LAYER_COLOR + layer))
			{
				std::transform(average->begin(), average->begin() + 3, color->averageColor, srgb_to_gamma2);
			}
		}

		void convert_layer_emissive(const Material* asset, const target::Material* material, const int layer)
		{
			const auto emissive = find_constant<target::MaterialLayerEmissiveConstant>(material, target::MATERIAL_CONSTANT_LAYER_EMISSIVE + layer);
			if (!emissive)
			{
				return;
			}

			if (layer == 0 && (is_unlit_additive_material(asset) || is_unlit_opaque_material(asset)))
			{
				const auto* tint = find_constant<vec4_t>(asset, 36);
				const auto* falloff = is_unlit_additive_material(asset) ? find_constant<vec4_t>(asset, 227) : nullptr;
				const auto r = (tint ? (*tint)[0] : 1.0f) * (falloff ? (*falloff)[0] : 1.0f);
				const auto g = (tint ? (*tint)[1] : 1.0f) * (falloff ? (*falloff)[1] : 1.0f);
				const auto b = (tint ? (*tint)[2] : 1.0f) * (falloff ? (*falloff)[2] : 1.0f);
				emissive->tint[0] = emissive->tint[1] = emissive->tint[2] = 0xFF;
				emissive->color = pack_r11g11b10f(r, g, b);
				return;
			}

			if (const auto source = find_constant<vec4_t>(asset, MATERIAL_CONSTANT_LAYER_EMISSIVE + layer))
			{
				const auto& color = *source;
				emissive->color = pack_r11g11b10f(color[0] * color[3], color[1] * color[3], color[2] * color[3]);
			}
		}

		void convert_layer_gloss(const target::Material* material, const std::map<int, const GfxImage*>& textures, const int layer, const bool has_normal)
		{
			const auto gloss = find_constant<target::MaterialLayerGlossConstant>(material, target::MATERIAL_CONSTANT_LAYER_GLOSS + layer);
			if (!gloss)
			{
				return;
			}

			if (!has_normal)
			{
				gloss->unknown0 = 0;
				gloss->averageGloss = 0;
				return;
			}

			const auto ranges = find_constant<target::MaterialLayerRangesConstant>(material, target::MATERIAL_CONSTANT_LAYER_RANGES + layer);
			const auto average = get_average_color(textures, target::MATERIAL_TEXTURE_LAYER_NORMAL + layer);
			if (ranges && average)
			{
				gloss->averageGloss = half_float::float_to_half((*average)[0] / 255.0f * ranges->glossScale / 255.0f + ranges->glossOffset / 255.0f);
			}
		}

		bool is_micro_detail_layer(const Material* asset, const int layer)
		{
			if (layer <= 0 || !asset->techniqueSet || !asset->techniqueSet->name)
			{
				return false;
			}

			const std::string_view name = asset->techniqueSet->name;
			auto marker = std::string_view::npos;
			for (std::size_t search = 4; (marker = name.find("_1_0_0_", search)) != std::string_view::npos; search = marker + 1)
			{
				if (name[marker - 4] == '_' && name[marker - 3] == '0' && name[marker - 2] == '_' &&
					name[marker - 1] >= '1' && name[marker - 1] <= '4')
				{
					break;
				}
			}

			if (marker == std::string_view::npos)
			{
				return false;
			}

			auto pos = marker + 7;
			const auto target_token = static_cast<std::size_t>(layer) * 8;
			for (std::size_t token = 0; token < target_token; token++)
			{
				const auto sep = name.find('_', pos);
				if (sep == std::string_view::npos)
				{
					return false;
				}
				pos = sep + 1;
			}

			const auto end = name.find('_', pos);
			const auto hex = name.substr(pos, end == std::string_view::npos ? name.size() - pos : end - pos);
			unsigned int value = 0;
			const auto [ptr, ec] = std::from_chars(hex.data(), hex.data() + hex.size(), value, 16);
			return ec == std::errc{} && ptr == hex.data() + hex.size() && (value & 0x04000000u) != 0;
		}

		unsigned int convert_layer_blend_flags(const MaterialLayerFlagsConstant* source)
		{
			auto result = 0u;
			if (source->blendNormal)
			{
				result |= target::MATERIAL_LAYER_BLEND_NORMAL;
			}

			if (source->blendOcclusion)
			{
				result |= target::MATERIAL_LAYER_BLEND_OCCLUSION;
			}

			if (source->blendGloss)
			{
				result |= target::MATERIAL_LAYER_BLEND_GLOSS;
			}

			switch (source->colorBlendMode)
			{
			case MATERIAL_LAYER_BLEND_MULTIPLY:
				result |= target::MATERIAL_LAYER_COLOR_BLEND_MULTIPLY;
				break;
			case MATERIAL_LAYER_BLEND_OVERLAY:
				result |= target::MATERIAL_LAYER_COLOR_BLEND_OVERLAY;
				break;
			case MATERIAL_LAYER_BLEND_NONE:
				result |= target::MATERIAL_LAYER_COLOR_BLEND_NONE;
				break;
			}

			switch (source->normalBlendMode)
			{
			case MATERIAL_LAYER_NORMAL_BLEND_ADD:
				result |= target::MATERIAL_LAYER_NORMAL_BLEND_ADD;
				break;
			case MATERIAL_LAYER_NORMAL_BLEND_NONE:
				result |= target::MATERIAL_LAYER_NORMAL_BLEND_NONE;
				break;
			}

			return result;
		}

		bool uses_vertex_color_blend(const Material* asset)
		{
			if (!asset || !asset->name)
			{
				return false;
			}

			const std::string_view name(asset->name);
			const auto slash = name.find('/');
			return slash != std::string_view::npos && name.substr(0, slash).find('c') != std::string_view::npos;
		}

		void convert_layer_constants(const Material* asset, const target::Material* material, const std::map<int, const GfxImage*>& textures)
		{
			const auto alpha_test = asset->techniqueSet && asset->techniqueSet->name
				&& std::string_view(asset->techniqueSet->name).find("_alt_") != std::string_view::npos;
			auto layer_count = 0u;
			for (auto layer = 0; layer < 4; layer++)
			{
				const auto flags = find_constant<target::MaterialLayerFlagsConstant>(material, target::MATERIAL_CONSTANT_LAYER_FLAGS + layer);
				if (!flags)
				{
					continue;
				}

				auto texture_flags = get_layer_texture_flags(material, layer);
				if (layer == 0 && is_unlit_additive_material(asset))
				{
					if (has_texture_slot(material, target::MATERIAL_TEXTURE_LAYER_MASK))
					{
						texture_flags |= target::MATERIAL_LAYER_HAS_MASK;
					}
					if (has_texture_slot(material, target::MATERIAL_TEXTURE_LAYER_ALPHA))
					{
						texture_flags |= target::MATERIAL_LAYER_HAS_ALPHA;
					}
				}
				if (layer && !(texture_flags & (target::MATERIAL_LAYER_HAS_COLOR | target::MATERIAL_LAYER_HAS_NORMAL)))
				{
					clear_layer_constants(material, layer);
					continue;
				}

				if (!flags->flags)
				{
					*flags = {.uvScale = pack_r11g11b10f(1.0f, 1.0f, 0.0f)};
					set_default_layer_constants(material, layer);
				}

				const auto blend_channels = target::MATERIAL_LAYER_BLEND_NORMAL | target::MATERIAL_LAYER_BLEND_OCCLUSION | target::MATERIAL_LAYER_BLEND_GLOSS;
				auto unknown_flags = flags->flags & ~(target::MATERIAL_LAYER_BLEND_MODES | blend_channels | target::MATERIAL_LAYER_HAS_COLOR
					| target::MATERIAL_LAYER_HAS_NORMAL | target::MATERIAL_LAYER_HAS_EMISSIVE | target::MATERIAL_LAYER_HAS_MASK
					| target::MATERIAL_LAYER_HAS_HEIGHT | target::MATERIAL_LAYER_HAS_TINT_MASK | target::MATERIAL_LAYER_HAS_ALPHA
					| target::MATERIAL_LAYER_HAS_UNKNOWN38 | target::MATERIAL_LAYER_USE_SECONDARY_UV);
				if (!alpha_test && (material->unknown10 & 0xFFFF0004) == 0x00090004)
				{
					unknown_flags &= ~target::MATERIAL_LAYER_ALPHA_TEST;
				}
				flags->flags = unknown_flags | target::MATERIAL_LAYER_ACTIVE | texture_flags;
				const auto source = find_constant<MaterialLayerFlagsConstant>(asset, MATERIAL_CONSTANT_LAYER_FLAGS + layer);
				if (layer && is_micro_detail_layer(asset, layer))
				{
					flags->flags |= target::MATERIAL_LAYER_COLOR_BLEND_OVERLAY | target::MATERIAL_LAYER_NORMAL_BLEND_ADD_COMBINE_GLOSS | blend_channels;
				}
				else
				{
					flags->flags |= source ? convert_layer_blend_flags(source) : blend_channels;
				}
				if (source)
				{
					flags->uvScale = pack_r11g11b10f(half_float::half_to_float(source->uvScale[0]), half_float::half_to_float(source->uvScale[1]), 0.0f);
				}
				else if (layer == 0 && (is_multiply_material(asset) || is_unlit_additive_material(asset) || is_unlit_opaque_material(asset)))
				{
					flags->uvScale = pack_r11g11b10f(1.0f, 1.0f, 0.0f);
				}

				const auto has_normal = (texture_flags & target::MATERIAL_LAYER_HAS_NORMAL) != 0;
				convert_layer_ranges(asset, material, layer, has_normal);
				convert_layer_color(asset, material, textures, layer);
				if (texture_flags & target::MATERIAL_LAYER_HAS_EMISSIVE)
				{
					convert_layer_emissive(asset, material, layer);
				}
				convert_layer_gloss(material, textures, layer, has_normal);
				layer_count++;
			}

			if (const auto count = find_constant<target::MaterialLayerCountConstant>(material, target::MATERIAL_CONSTANT_LAYER_COUNT); count && layer_count)
			{
				count->layerCount = layer_count;
				if (!textures.contains(target::MATERIAL_TEXTURE_UNKNOWN50) && uses_vertex_color_blend(asset))
				{
					count->flags &= ~target::MATERIAL_LAYER_COUNT_USE_BLEND_MAP;
				}
			}
		}

		target::MaterialConstantDef* convert_constants(const Material* asset, const stock_material& stock, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::MaterialConstantDef>(stock.constants.size());
			std::memcpy(result, stock.constants.data(), stock.constants.size() * sizeof(target::MaterialConstantDef));
			std::vector<bool> converted(stock.constants.size());
			for (auto i = 0; asset->constantTable && i < asset->constantCount; i++)
			{
				const auto& constant = asset->constantTable[i];
				const auto index = convert_constant_index(constant.index);
				for (std::size_t j = 0; index >= 0 && j < stock.constants.size(); j++)
				{
					if (result[j].index == index)
					{
						converted[j] = true;
						if (index == target::MATERIAL_CONSTANT_SKY)
						{
							result[j].literal[0] = constant.literal[0];
						}
						else
						{
							std::memcpy(result[j].literal, constant.literal, sizeof(constant.literal));
						}
					}
				}
			}

			for (std::size_t j = 0; j < stock.constants.size(); j++)
			{
				if (!converted[j] && result[j].index >= target::MATERIAL_CONSTANT_FLAG_PARMS && result[j].index <= target::MATERIAL_CONSTANT_FLAG_UNKNOWN35)
				{
					std::memset(result[j].literal, 0, sizeof(result[j].literal));
				}
				else if (!converted[j] && result[j].index == target::MATERIAL_CONSTANT_SKY)
				{
					result[j].literal[0] = 1.0f; // iw7_sky uses 1.0 multiplier
				}
			}

			return result;
		}

		unsigned char get_decal_size_log2(const Material* asset)
		{
			const auto* channel = asset->decalVolumeMaterial->channels[0];
			const auto* loaded = channel ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, channel->name)) : nullptr;
			if (!loaded || !loaded->width || !loaded->height)
			{
				ZONETOOL_WARNING("material \"%s\": the decal color image size is not known, it uses 1024", asset->name);
				return 10;
			}

			return static_cast<unsigned char>(std::bit_width(static_cast<unsigned int>(std::max(loaded->width, loaded->height))) - 1);
		}

		target::GfxDecalVolumeMaterial* convert_decal_volume_material(const Material* asset, const target::XHash name, utils::memory::allocator& allocator)
		{
			const auto* source = asset->decalVolumeMaterial;
			const auto result = allocator.allocate<target::GfxDecalVolumeMaterial>();
			result->name = name;
			for (auto i = 0; i < 6; i++)
			{
				if (source->channels[i])
				{
					result->channels[i] = convert_image(source->channels[i], allocator);
				}
				else if (i == 1)
				{
					result->channels[i] = image_reference(identity_normal_image, allocator); // 0x4ac607c
				}
				else
				{
					result->channels[i] = image_reference(builtin_image(i % 2 ? "$black" : "$white"), allocator);
				}
			}

			result->flags = source->flags & 0xFF;
			std::memcpy(result->colorTint, source->colorTint, sizeof(result->colorTint));
			result->alphaDissolveParms = source->alphaDissolveParms;
			result->emissiveScale = half_float::float_to_half(source->emissiveScale);
			result->packedDisplacementScaleAndBias = source->packedDisplacementScaleAndBias;
			result->displacementCutoffDistance = source->displacementCutoffDistance;
			result->displacementCutoffFalloff = source->displacementCutoffFalloff;
			result->packedTemperatureBaseAndScale = source->packedTemperatureBaseAndScale;
			result->textureAtlasRowCount = source->textureAtlasRowCount;
			result->textureAtlasColumnCount = source->textureAtlasColumnCount;
			result->unknown86 = get_decal_size_log2(asset);
			return result;
		}

		target::Material* convert_decal_volume(const Material* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::Material>();
			result->name = name(asset->name);
			result->unknown10 = target::MATERIAL_UNKNOWN10_DECAL_VOLUME;
			result->sortKey = 43;
			result->textureAtlasRowCount = 1;
			result->textureAtlasColumnCount = 1;
			result->decalVolumeMaterial = convert_decal_volume_material(asset, result->name, allocator);
			target::decal_volume_material::dump(result->decalVolumeMaterial);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL), target::xhash_name(result->name));
			return result;
		}

		void apply_smodel_effect_constants(const Material* asset, target::Material* material)
		{
			const auto set_vec4 = [material](const std::size_t slot, const vec4_t* value, const std::array<float, 4>& fallback)
			{
				if (slot < material->constantCount)
				{
					std::memcpy(material->constantTable[slot].literal, value ? *value : fallback.data(), sizeof(vec4_t));
				}
			};

			if (const auto flags = find_constant<target::MaterialLayerFlagsConstant>(material, target::MATERIAL_CONSTANT_LAYER_FLAGS))
			{
				flags->flags = 0x00F008D0u;
				flags->unknown4 = 0;
				flags->uvScale = pack_r11g11b10f(1.0f, 1.0f, 0.0f);
				flags->unknownC = 0;
			}

			if (const auto count = find_constant<target::MaterialLayerCountConstant>(material, target::MATERIAL_CONSTANT_LAYER_COUNT))
			{
				count->layerCount = 1;
				count->flags = 0x00300001u;
			}

			set_vec4(1, find_constant<vec4_t>(asset, 226), {0.0f, 0.0f, 0.0f, 1.0f});
			set_vec4(2, find_constant<vec4_t>(asset, 227), {1.0f, 1.0f, 1.0f, 1.0f});
			set_vec4(3, find_constant<vec4_t>(asset, 228), {0.0f, 0.0f, 0.0f, 1.0f});
			set_vec4(4, has_techset_substring(asset, "_fade") ? find_constant<vec4_t>(asset, 229) : nullptr, {0.0f, 0.0f, 0.0f, 0.0f});
			set_vec4(5, find_constant<vec4_t>(asset, 36), {1.0f, 1.0f, 1.0f, 1.0f});
		}

		target::Material* convert(const Material* asset, const stock_material& stock, const std::map<int, const GfxImage*>& textures,
			utils::memory::allocator& allocator)
		{
			const auto smodel_effect = is_smodel_unlit_add_effect(asset) && stock.techset == effect_donor_techset;
			const auto result = allocator.allocate<target::Material>();
			result->name = name(asset->name);
			result->contents = convert_contents(asset);
			result->surfaceFlags = (stock.no_cull || smodel_effect) ? (asset->surfaceFlags | 0x10000u) : (asset->surfaceFlags & ~0x10000u);
			result->unknown10 = static_cast<target::MaterialUnknown10>(stock.material_type);
			result->cameraRegion = stock.camera_region;
			result->sortKey = asset->techniqueSet ? asset->sortKey : stock.sort_key;
			result->unknown16 = asset->flags & 0x10 ? 2 : 0;
			result->unknown17 = stock.unknown17;
			result->unknown1A = stock.unknown1A;
			result->textureAtlasRowCount = asset->textureAtlasRowCount;
			result->textureAtlasColumnCount = asset->textureAtlasColumnCount;
			result->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			result->techniqueSet->name.value = smodel_effect ? smodel_effect_techset_hash() : stock.techset;
			result->textureCount = static_cast<unsigned char>(stock.textures.size());
			result->textureTable = convert_textures(asset, stock, textures, allocator);
			result->constantCount = static_cast<unsigned char>(stock.constants.size());
			result->constantTable = convert_constants(asset, stock, allocator);
			if (smodel_effect)
			{
				apply_smodel_effect_constants(asset, result);
			}
			else
			{
				convert_layer_constants(asset, result, textures);
			}
			std::memcpy(result->unknown40, stock.unknown40, sizeof(result->unknown40));
			result->unknown58 = 24 + 16 * result->constantCount + 4 * result->textureCount;
			return result;
		}

		void dump_shaders(const target::loaded_zone& zone, const std::unordered_set<std::string>& shaders)
		{
			for (const auto& asset : zone.assets)
			{
				if (asset.type != target::ASSET_TYPE_VERTEXSHADER && asset.type != target::ASSET_TYPE_HULLSHADER
					&& asset.type != target::ASSET_TYPE_DOMAINSHADER && asset.type != target::ASSET_TYPE_PIXELSHADER)
				{
					continue;
				}

				const auto shader = target::get_asset_name(asset.type, asset.header);
				if (!shaders.contains(shader))
				{
					continue;
				}

				if (asset.referenced)
				{
					add_csv_row(target::type_to_string(asset.type), ","s + shader);
					continue;
				}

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
				default:
					target::pixel_shader::dump(static_cast<target::MaterialPixelShader*>(asset.header));
					break;
				}

				add_csv_row(target::type_to_string(asset.type), shader);
			}
		}

		const char* const smodel_effect_add_ps_hlsl = R"(
cbuffer StableConsts : register(b2)
{
	float4 stable_data[12];
};

cbuffer SceneConsts : register(b3)
{
	float4 scene_data[260];
};

SamplerState material_samplers[4] : register(s7);
Texture2D<float4> bindless_textures[] : register(t0, space3);
ByteAddressBuffer material_data : register(t37, space1);

struct ps_input
{
	float4 position : SV_Position;
	float4 color : COLOR0;
	float4 texcoords : TEXCOORDS0;
	float3 normal : NORMAL0;
	float4 tangent : TANGENT0;
	float4 sh_red : SH_RED0;
	float4 sh_green : SH_GREEN0;
	float4 sh_blue : SH_BLUE0;
	float2 secondary_texcoords : SECONDARY_TEXCOORDS0;
	float4 secondary_normal : SCEONDARY_NORMAL0;
	nointerpolation uint4 packed_tri_data : PACKED_TRI_DATA0;
};

float4 ps_main(ps_input input) : SV_Target0
{
	const uint base = input.packed_tri_data.x;
	const float4 falloff_parms = asfloat(material_data.Load4(base + 40));
	const float4 falloff_begin_color = asfloat(material_data.Load4(base + 56));
	const float4 falloff_end_color = asfloat(material_data.Load4(base + 72));
	const float4 feather_parms = asfloat(material_data.Load4(base + 88));
	const float4 color_tint = asfloat(material_data.Load4(base + 104));
	const uint tex_index = material_data.Load(base + 408);

	const float2 screen_uv = input.position.xy * stable_data[7].x;
	const float2 ndc = 1.0 - 2.0 * screen_uv * stable_data[6].zw;
	const float3 view_ray = ndc.x * scene_data[93].xyz + ndc.y * scene_data[94].xyz + scene_data[95].xyz;
	const float3 view_dir = normalize(view_ray);
	const float3 normal = normalize(input.normal);

	const float n_dot_v = dot(normal, view_dir);
	const float falloff = saturate(n_dot_v * n_dot_v * falloff_parms.z + falloff_parms.w);
	const float3 falloff_color = falloff * lerp(falloff_end_color.rgb, falloff_begin_color.rgb, falloff);
	const float near_fade = feather_parms.x > 0.0 ? saturate(input.position.w * feather_parms.x) : 1.0;
	const float alpha = falloff * near_fade;

	const float3 albedo = bindless_textures[tex_index].Sample(material_samplers[1], input.texcoords.xy).rgb;
	const float exposure = scene_data[15].x;
	const float3 color = albedo * falloff_color * falloff_color * color_tint.rgb * exposure;
	if (max(color.r, max(color.g, color.b)) * alpha <= 0.000061)
	{
		discard;
	}

	return float4(min(color * alpha, 32255.0), 0.0);
}
)";

		std::uint32_t fnv1a_32(const void* data, const std::size_t size)
		{
			auto hash = 0x811C9DC5u;
			const auto* bytes = static_cast<const unsigned char*>(data);
			for (std::size_t i = 0; i < size; i++)
			{
				hash ^= bytes[i];
				hash *= 0x01000193u;
			}
			return hash ? hash : 1u;
		}

		HMODULE load_dxcompiler()
		{
			if (const auto loaded = LoadLibraryW(L"dxcompiler.dll"))
			{
				LoadLibraryW(L"dxil.dll");
				return loaded;
			}

			std::filesystem::path kits_root;
			wchar_t reg_path[MAX_PATH]{};
			DWORD reg_size = sizeof(reg_path);
			if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots", L"KitsRoot10",
					RRF_RT_REG_SZ, nullptr, reg_path, &reg_size) == ERROR_SUCCESS)
			{
				kits_root = reg_path;
			}
			else if (wchar_t pf86[MAX_PATH]{}; GetEnvironmentVariableW(L"ProgramFiles(x86)", pf86, MAX_PATH))
			{
				kits_root = std::filesystem::path(pf86) / L"Windows Kits" / L"10";
			}

			const auto bin_dir = kits_root / L"bin";
			std::vector<std::filesystem::path> versions;
			std::error_code ec;
			for (const auto& entry : std::filesystem::directory_iterator(bin_dir, ec))
			{
				if (entry.is_directory(ec))
				{
					const auto candidate = entry.path() / L"x64" / L"dxcompiler.dll";
					if (std::filesystem::exists(candidate, ec))
					{
						versions.push_back(entry.path() / L"x64");
					}
				}
			}

			std::ranges::sort(versions, [](const auto& a, const auto& b) { return a.parent_path().filename() > b.parent_path().filename(); });
			for (const auto& dir : versions)
			{
				const auto dxil_path = dir / L"dxil.dll";
				if (std::filesystem::exists(dxil_path, ec))
				{
					LoadLibraryW(dxil_path.c_str());
				}

				if (const auto handle = LoadLibraryW((dir / L"dxcompiler.dll").c_str()))
				{
					return handle;
				}
			}

			return nullptr;
		}

		const std::vector<std::uint8_t>& compile_smodel_effect_ps_dxil()
		{
			static const auto bytecode = []() -> std::vector<std::uint8_t>
			{
				const auto module = load_dxcompiler();
				if (!module)
				{
					throw std::runtime_error("cannot load dxcompiler.dll for IW9 effect shader compilation");
				}

				const auto create_instance = reinterpret_cast<DxcCreateInstanceProc>(GetProcAddress(module, "DxcCreateInstance"));
				if (!create_instance)
				{
					throw std::runtime_error("dxcompiler.dll has no DxcCreateInstance");
				}

				IDxcUtils* utils{};
				IDxcCompiler3* compiler{};
				if (FAILED(create_instance(CLSID_DxcUtils, IID_PPV_ARGS(&utils))) || FAILED(create_instance(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler))))
				{
					if (utils) utils->Release();
					if (compiler) compiler->Release();
					throw std::runtime_error("cannot create DXC compiler instances");
				}

				DxcBuffer source{};
				source.Ptr = smodel_effect_add_ps_hlsl;
				source.Size = std::strlen(smodel_effect_add_ps_hlsl);
				source.Encoding = DXC_CP_UTF8;

				const wchar_t* args[] = {L"-E", L"ps_main", L"-T", L"ps_6_1", L"-O3"};
				IDxcResult* result{};
				const auto hr = compiler->Compile(&source, args, static_cast<UINT32>(std::size(args)), nullptr, IID_PPV_ARGS(&result));
				compiler->Release();
				utils->Release();

				if (FAILED(hr) || !result)
				{
					if (result) result->Release();
					throw std::runtime_error("DXC Compile call failed for IW9 effect shader");
				}

				HRESULT status = E_FAIL;
				result->GetStatus(&status);
				if (FAILED(status))
				{
					IDxcBlobUtf8* errors{};
					std::string err_msg;
					if (SUCCEEDED(result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errors), nullptr)) && errors)
					{
						err_msg.assign(errors->GetStringPointer(), errors->GetStringLength());
						errors->Release();
					}
					result->Release();
					throw std::runtime_error("IW9 effect shader compilation failed: " + err_msg);
				}

				IDxcBlob* dxil{};
				if (FAILED(result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&dxil), nullptr)) || !dxil)
				{
					result->Release();
					throw std::runtime_error("cannot retrieve compiled DXIL object for IW9 effect shader");
				}

				const auto* ptr = static_cast<const std::uint8_t*>(dxil->GetBufferPointer());
				std::vector<std::uint8_t> out(ptr, ptr + dxil->GetBufferSize());
				dxil->Release();
				result->Release();

				if (out.size() < 20 || std::memcmp(out.data(), "DXBC", 4) != 0
					|| std::all_of(out.begin() + 4, out.begin() + 20, [](const std::uint8_t b) { return b == 0; }))
				{
					throw std::runtime_error("compiled IW9 effect DXIL is unsigned (dxil.dll missing or failed to sign)");
				}

				return out;
			}();
			return bytecode;
		}

		void dump_smodel_effect_techset(const target::loaded_zone& zone, std::unordered_set<std::string>& shaders)
		{
			const target::MaterialTechniqueSet* donor_ts{};
			for (const auto& asset : zone.assets)
			{
				if (!asset.referenced && asset.type == target::ASSET_TYPE_TECHNIQUE_SET
					&& hash_value(static_cast<const target::MaterialTechniqueSet*>(asset.header)->name) == effect_donor_techset)
				{
					donor_ts = static_cast<const target::MaterialTechniqueSet*>(asset.header);
					break;
				}
			}

			if (!donor_ts || !donor_ts->maskedTechniques)
			{
				ZONETOOL_WARNING("IW9 effect donor techset \"%s\" is missing from \"%s\"",
					target::xhash_name({effect_donor_techset}).data(), stock_techset_zone);
				return;
			}

			const auto& dxil = compile_smodel_effect_ps_dxil();
			const auto dxil_hash = fnv1a_32(dxil.data(), dxil.size());

			utils::memory::allocator allocator;
			auto* custom_ps = allocator.allocate<target::MaterialPixelShader>();
			const target::MaterialPixelShader* donor_ps{};
			const auto count = target::get_technique_count(donor_ts);
			for (std::size_t i = 0; i < count; i++)
			{
				if (donor_ts->maskedTechniques[i] && donor_ts->maskedTechniques[i]->pixelShader)
				{
					donor_ps = donor_ts->maskedTechniques[i]->pixelShader;
					break;
				}
			}

			if (donor_ps)
			{
				std::memcpy(custom_ps, donor_ps, sizeof(target::MaterialPixelShader));
			}

			custom_ps->name.value = smodel_effect_ps_hash();
			custom_ps->debugName = const_cast<char*>("");
			custom_ps->prog.shader = nullptr;
			custom_ps->prog.loadDef.program = reinterpret_cast<char*>(const_cast<std::uint8_t*>(dxil.data()));
			custom_ps->prog.loadDef.programSize = static_cast<unsigned int>(dxil.size());
			std::memcpy(custom_ps->prog.unknown18 + 12, &dxil_hash, sizeof(dxil_hash)); // offset +0x24
			target::pixel_shader::dump(custom_ps);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_PIXELSHADER), target::xhash_name(custom_ps->name));

			auto* custom_ts = allocator.allocate<target::MaterialTechniqueSet>();
			*custom_ts = *donor_ts;
			custom_ts->name.value = smodel_effect_techset_hash();
			custom_ts->maskedTechniques = allocator.allocate_array<target::MaterialTechnique*>(count);
			for (std::size_t i = 0; i < count; i++)
			{
				const auto* src_tech = donor_ts->maskedTechniques[i];
				if (!src_tech)
				{
					continue;
				}

				auto* dst_tech = allocator.allocate<target::MaterialTechnique>();
				*dst_tech = *src_tech;
				dst_tech->name.value = hash_value(target::xhash("iw8_iw9_smodel_effect_add_t" + std::to_string(i)));
				dst_tech->unknown88 &= ~3u; // GFX_RASTERIZER_CULL_NONE (two-sided)
				dst_tech->pixelShader = custom_ps;

				const auto pso_count = static_cast<std::size_t>(dst_tech->pipelineStateInputLayoutCount) * dst_tech->renderTargetFormatCount;
				if (pso_count)
				{
					dst_tech->pipelineStates = allocator.allocate_array<target::Packed128>(pso_count);
					for (std::size_t p = 0; p < pso_count; p++)
					{
						dst_tech->pipelineStates[p].p0 = hash_value(target::xhash("iw8_iw9_smodel_effect_pso_" + std::to_string(i) + "_" + std::to_string(p)));
						dst_tech->pipelineStates[p].p1 = 0;
					}
				}

				if (dst_tech->vertexShader)
				{
					shaders.emplace(target::get_asset_name(target::ASSET_TYPE_VERTEXSHADER, dst_tech->vertexShader));
				}

				custom_ts->maskedTechniques[i] = dst_tech;
			}

			target::technique_set::dump(custom_ts);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), target::xhash_name(custom_ts->name));
		}

		void dump_zone_donor_techsets(const target::loaded_zone& zone)
		{
			std::unordered_set<std::string> shaders;
			if (needs_smodel_effect_techset)
			{
				dump_smodel_effect_techset(zone, shaders);
				needs_smodel_effect_techset = false;
			}

			for (const auto& asset : zone.assets)
			{
				auto* techset = static_cast<target::MaterialTechniqueSet*>(asset.header);
				if (asset.referenced || asset.type != target::ASSET_TYPE_TECHNIQUE_SET || !donor_techsets.erase(hash_value(techset->name)))
				{
					continue;
				}

				target::technique_set::dump(techset);
				add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), target::xhash_name(techset->name));
				for (std::size_t i = 0; techset->maskedTechniques && i < target::get_technique_count(techset); i++)
				{
					const auto* technique = techset->maskedTechniques[i];
					if (!technique)
					{
						continue;
					}

					const std::pair<target::XAssetType, const void*> stages[] =
					{
						{target::ASSET_TYPE_VERTEXSHADER, technique->vertexShader},
						{target::ASSET_TYPE_HULLSHADER, technique->hullShader},
						{target::ASSET_TYPE_DOMAINSHADER, technique->domainShader},
						{target::ASSET_TYPE_PIXELSHADER, technique->pixelShader},
					};

					for (const auto& [type, shader] : stages)
					{
						if (shader)
						{
							shaders.emplace(target::get_asset_name(type, shader));
						}
					}
				}
			}

			dump_shaders(zone, shaders);
		}
	}

	target::XHash name(const char* name)
	{
		return std::string_view(name).find('*') != std::string_view::npos ? target::xhash(name) : target::xhash_named(name);
	}

	target::Material* reference(const Material* asset, utils::memory::allocator& allocator)
	{
		if (!asset)
		{
			return nullptr;
		}

		if (auto* loaded = static_cast<Material*>(db_find_asset(ASSET_TYPE_MATERIAL, asset->name)))
		{
			dump(loaded);
		}

		const auto result = allocator.allocate<target::Material>();
		result->name = name(asset->name);
		return result;
	}

	target::Material* convert(const Material* asset, utils::memory::allocator& allocator)
	{
		if (asset->decalVolumeMaterial)
		{
			return convert_decal_volume(asset, allocator);
		}

		if (is_2d_material(asset))
		{
			return convert_2d(asset->name, asset->textureTable[0].image, allocator);
		}

		if (!asset->techniqueSet)
		{
			ZONETOOL_WARNING("material \"%s\": the source material is not loaded, it uses a stock template without textures", asset->name);
		}

		const auto textures = get_textures(asset);
		const auto* stock = find_stock_material(asset, textures);
		if (!stock)
		{
			ZONETOOL_WARNING("material \"%s\": no stock IW9 techset for \"%s\"", asset->name,
				asset->techniqueSet && asset->techniqueSet->name ? asset->techniqueSet->name : "");
			return nullptr;
		}

		if (is_smodel_unlit_add_effect(asset) && stock->techset == effect_donor_techset)
		{
			needs_smodel_effect_techset = true;
		}
		else if (stock->techset_common)
		{
			add_csv_row(target::type_to_string(target::ASSET_TYPE_TECHNIQUE_SET), ","s + target::xhash_name({stock->techset}));
		}
		else
		{
			donor_techsets.emplace(stock->techset);
		}

		return convert(asset, *stock, textures, allocator);
	}

	void dump(Material* asset)
	{
		if (!dumped_materials.emplace(asset->name).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			return;
		}

		target::material::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), target::xhash_name(converted->name));
	}

	void dump_compass_material(GfxImage* image)
	{
		if (!image || !image->name || !dumped_materials.emplace(image->name).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto result = convert_2d(image->name, image, allocator);
		target::material::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), target::xhash_name(result->name));
	}

	target::Material* dump_sky_material(GfxImage* image, utils::memory::allocator& allocator, const Material* source_sky)
	{
		if (!image || !image->name)
		{
			return nullptr;
		}

		if (dumped_materials.emplace(image->name).second)
		{
			utils::memory::allocator dump_alloc;
			const auto result = dump_alloc.allocate<target::Material>();
			result->name = name(image->name);
			result->contents = 0x2871B6C0;
			result->surfaceFlags = 0x34;
			result->cameraRegion = 0;
			result->sortKey = 3;
			result->unknown16 = 2;
			result->textureAtlasRowCount = 1;
			result->textureAtlasColumnCount = 1;
			result->unknown40[10] = 0x01;
			result->unknown40[23] = 0x03;
			result->unknown58 = 0x30;

			constexpr std::uint64_t sky_techset = 0x0BCEC1A222D7854D;
			result->techniqueSet = dump_alloc.allocate<target::MaterialTechniqueSet>();
			result->techniqueSet->name.value = sky_techset;
			donor_techsets.emplace(sky_techset);

			auto sky_intensity = 128.0f;
			const auto* sky_mat = source_sky ? source_sky : static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, ("tw/"s + image->name).data()));
			if (sky_mat)
			{
				if (is_iw7_sky_material(sky_mat))
				{
					gfximage::dump_octahedron_sky(image);
				}

				if (const auto* sky_const = find_constant<vec4_t>(sky_mat, 128))
				{
					sky_intensity = (*sky_const)[0];
				}
				else
				{
					sky_intensity = 1.0f; // iw7_sky has no const[128] and uses 1.0 multiplier
				}
			}

			result->textureCount = 2;
			result->textureTable = dump_alloc.allocate_array<target::MaterialTextureDef>(2);
			result->textureTable[0].index = 0x46;
			result->textureTable[0].image = convert_image(image, dump_alloc);
			result->textureTable[1].index = 0x47;
			result->textureTable[1].image = image_reference(builtin_image("$black"), dump_alloc);

			result->constantCount = 1;
			result->constantTable = dump_alloc.allocate_array<target::MaterialConstantDef>(1);
			result->constantTable[0].index = target::MATERIAL_CONSTANT_SKY;
			result->constantTable[0].literal[0] = sky_intensity;
			const auto mode = 3u;
			std::memcpy(&result->constantTable[0].literal[1], &mode, sizeof(mode));

			target::material::dump(result);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_MATERIAL), target::xhash_name(result->name));
		}

		const auto ref = allocator.allocate<target::Material>();
		ref->name = name(image->name);
		return ref;
	}

	void dump_donor_techsets()
	{
		if (donor_techsets.empty() && !needs_smodel_effect_techset)
		{
			return;
		}

		auto previous_files = game_files::exchange(target::definition().open_files(iw9_folder()));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		const auto database = db_create();
		db_scope scope(*database);
		if (const auto zone = load_iw9_zone(stock_techset_zone))
		{
			dump_zone_donor_techsets(*zone);
		}

		for (const auto techset : donor_techsets)
		{
			ZONETOOL_WARNING("IW9 techset \"%s\" is not in \"%s\"", target::xhash_name({techset}).data(), stock_techset_zone);
		}

		donor_techsets.clear();
	}
}
