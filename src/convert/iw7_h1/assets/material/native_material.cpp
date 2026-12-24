#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "../map_data/map_data.hpp"
#include "../techset/shader_stage.hpp"
#include "decal_order.hpp"
#include "native_material.hpp"
#include "state_bits.hpp"

namespace zonetool::iw7::converter::h1::material
{
	namespace
	{
		namespace target = zonetool::h1;

		std::uint8_t convert_sort_key(const std::uint8_t sort_key, const bool lit)
		{
			static const std::unordered_map<std::uint8_t, target::MaterialSortKey> moved_keys
			{
				{25, target::MTL_SORTKEY_WINDOW_INSIDE},
				{26, target::MTL_SORTKEY_WINDOW_OUTSIDE},
				{27, target::MTL_SORTKEY_UNKNOWN28},
				{28, target::MTL_SORTKEY_UNKNOWN29},
				{29, target::MTL_SORTKEY_UNKNOWN30},
				{30, target::MTL_SORTKEY_BLEND_BOTTOM},
				{31, target::MTL_SORTKEY_BLEND_MIDDLE},
				{32, target::MTL_SORTKEY_BLEND_TOP},
				{33, target::MTL_SORTKEY_UNKNOWN34},
				{34, target::MTL_SORTKEY_VIEWMODEL_EFFECT},
				{35, target::MTL_SORTKEY_EFFECT_AUTO_SORT},
				{36, target::MTL_SORTKEY_UNKNOWN54},
				{37, target::MTL_SORTKEY_UNKNOWN55},
				{38, target::MTL_SORTKEY_UNKNOWN55},
				{39, target::MTL_SORTKEY_UNKNOWN56},
				{40, target::MTL_SORTKEY_UNKNOWN57},
				{41, target::MTL_SORTKEY_2D},
			};

			if (sort_key == target::MTL_SORTKEY_OPAQUE && !lit)
			{
				return target::MTL_SORTKEY_UNKNOWN38;
			}

			const auto moved = moved_keys.find(sort_key);
			return moved == moved_keys.end() ? sort_key : static_cast<std::uint8_t>(moved->second);
		}

		bool reads_scene_copy(const target::MaterialTechniqueSet* techset)
		{
			return std::ranges::any_of(techset->techniques, [](const target::MaterialTechnique* technique)
			{
				return technique && (technique->hdr.flags & target::MTL_TECHFLAG_NEEDS_RESOLVED_POST_SUN);
			});
		}

		std::uint8_t convert_camera_region(const std::uint8_t camera_region, const target::MaterialTechniqueSet* techset)
		{
			switch (camera_region)
			{
			case CAMERA_REGION_LIT_OPAQUE:
			case CAMERA_REGION_LIT_OPAQUE_SSS:
				return target::CAMERA_REGION_LIT_OPAQUE;
			case CAMERA_REGION_LIT_DECAL:
				return target::CAMERA_REGION_LIT_DECAL;
			case CAMERA_REGION_LIT_TRANS:
				return reads_scene_copy(techset) ? target::CAMERA_REGION_EMISSIVE : target::CAMERA_REGION_LIT_TRANS;
			case CAMERA_REGION_EMISSIVE:
				return techset->techniques[target::TECHNIQUE_EMISSIVE] ? target::CAMERA_REGION_EMISSIVE : target::CAMERA_REGION_LIT_TRANS;
			default:
				return target::CAMERA_REGION_NONE;
			}
		}

		std::uint8_t fit_sort_key(const std::uint8_t sort_key, const std::uint8_t camera_region) // no lit technique above 37 (0x1405EBFC0)
		{
			switch (camera_region)
			{
			case target::CAMERA_REGION_LIT_OPAQUE:
				return std::min<std::uint8_t>(sort_key, target::MTL_SORTKEY_HORIZON);
			case target::CAMERA_REGION_LIT_DECAL:
				return std::clamp<std::uint8_t>(sort_key, target::MTL_SORTKEY_DECAL_BOTTOM_1, target::MTL_SORTKEY_DECAL_TOP_3);
			case target::CAMERA_REGION_LIT_TRANS:
				return std::clamp<std::uint8_t>(sort_key, target::MTL_SORTKEY_HAIR, target::MTL_SORTKEY_UNKNOWN37);
			case target::CAMERA_REGION_EMISSIVE:
				return std::max<std::uint8_t>(sort_key, target::MTL_SORTKEY_UNKNOWN49);
			default:
				return sort_key == target::MTL_SORTKEY_2D ? sort_key : static_cast<std::uint8_t>(target::MTL_SORTKEY_UNKNOWN38);
			}
		}

		std::uint8_t convert_effect_sort_key(const std::uint8_t sort_key, const target::MaterialTechniqueSet* techset)
		{
			if (reads_scene_copy(techset))
			{
				return target::MTL_SORTKEY_UNKNOWN48; // copies the scene (sub_1400EAA30)
			}

			if (sort_key <= 26)
			{
				return target::MTL_SORTKEY_UNKNOWN49;
			}

			if (sort_key <= 29)
			{
				return target::MTL_SORTKEY_UNKNOWN51;
			}

			return sort_key <= 34 ? static_cast<std::uint8_t>(target::MTL_SORTKEY_UNKNOWN52) : convert_sort_key(sort_key, false);
		}

		bool needs_own_shadow(const target::MaterialTechniqueSet* techset)
		{
			const auto* technique = techset->techniques[target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH];
			return technique && technique->passArray[0].vertexDecl && technique->passArray[0].vertexDecl->streamCount > 1;
		}

		std::uint8_t convert_game_flags(const std::uint8_t game_flags, const techset::native::usage usage, const target::MaterialTechniqueSet* techset)
		{
			auto result = game_flags & ~MTL_GAMEFLAG_CASTS_SHADOW;
			if (game_flags & MTL_GAMEFLAG_CASTS_SHADOW)
			{
				result |= needs_own_shadow(techset) ? target::MTL_GAMEFLAG_CASTS_SHADOW_EFFECT : target::MTL_GAMEFLAG_CASTS_SHADOW;
			}

			if (usage == techset::native::usage::world_model)
			{
				result |= target::MTL_GAMEFLAG_MARK_HAS_LIGHTMAP; // takes surface lights (0x1405AC9A0)
			}
			else if (techset::native::is_effect(usage))
			{
				result &= ~target::MTL_GAMEFLAG_MARK_HAS_LIGHTMAP; // not drawn (sub_1405B2110)
			}

			return static_cast<std::uint8_t>(result);
		}

		const load_bits* find_main_state(const state_table& states)
		{
			if (const auto* lit = states.find(target::TECHNIQUE_LIT))
			{
				return lit;
			}

			return states.states.empty() ? nullptr : &states.states.front();
		}

		std::uint8_t convert_state_flags(const std::uint8_t state_flags, const state_table& states)
		{
			std::uint8_t result{};
			result |= state_flags & STATE_FLAG_DECAL ? target::STATE_FLAG_DECAL : 0;
			result |= state_flags & STATE_FLAG_WRITES_DEPTH ? target::STATE_FLAG_WRITES_DEPTH : 0;
			result |= state_flags & STATE_FLAG_USES_DEPTH_BUFFER ? target::STATE_FLAG_USES_DEPTH_BUFFER : 0;
			result |= state_flags & STATE_FLAG_USES_STENCIL_BUFFER ? target::STATE_FLAG_USES_STENCIL_BUFFER : 0;

			const auto* state = find_main_state(states);
			switch (state ? (*state)[0] & target::GFXS0_CULL_MASK : 0u)
			{
			case target::GFXS0_CULL_BACK:
				return result | target::STATE_FLAG_CULL_BACK;
			case target::GFXS0_CULL_FRONT:
				return result | target::STATE_FLAG_CULL_FRONT;
			default:
				return result;
			}
		}

		std::uint8_t convert_material_type(const std::string_view iw7_techset)
		{
			const auto prefix = iw7_techset.substr(0, iw7_techset.find('_'));
			const auto vertex_color = prefix.contains('c');
			if (prefix.starts_with('w'))
			{
				return vertex_color ? target::MTL_TYPE_WORLD_VERTCOL : target::MTL_TYPE_WORLD;
			}

			if (prefix.starts_with('m'))
			{
				return vertex_color ? target::MTL_TYPE_MODEL_VERTCOL : target::MTL_TYPE_MODEL;
			}

			return target::MTL_TYPE_DEFAULT;
		}

		std::vector<std::uint32_t> collect_hashes(const target::MaterialTechniqueSet* techset, const std::initializer_list<std::uint8_t> types)
		{
			std::set<std::uint32_t> hashes;
			for (const auto* technique : techset->techniques)
			{
				for (auto pass = 0; technique && pass < technique->hdr.passCount; pass++)
				{
					const auto& data = technique->passArray[pass];
					for (auto i = 0; i < data.perPrimArgCount + data.perObjArgCount + data.stableArgCount; i++)
					{
						if (std::ranges::find(types, data.args[i].type) != types.end())
						{
							hashes.insert(data.args[i].u.nameHash);
						}
					}
				}
			}

			return {hashes.begin(), hashes.end()};
		}

		template <typename T>
		const T* find_by_hash(const T* table, const std::size_t count, const std::uint32_t hash)
		{
			const auto entry = std::find_if(table, table + count, [&](const T& value) { return value.nameHash == hash; });
			return entry == table + count ? nullptr : entry;
		}

		void add_missing(std::map<std::uint32_t, missing_argument>& missing, const std::uint32_t hash, const std::string& material)
		{
			auto& entry = missing.try_emplace(hash, missing_argument{0, material}).first->second;
			entry.count++;
		}

		std::vector<material_constant> get_own_constants(const Material* asset, const material_variant& variant)
		{
			auto result = variant.constants;
			if (techset::native::is_effect(variant.usage) && !std::ranges::contains(result, "effectAtlas", &material_constant::name))
			{
				const auto columns = std::max<float>(asset->info.textureAtlasColumnCount, 1.0f);
				const auto rows = std::max<float>(asset->info.textureAtlasRowCount, 1.0f);
				result.emplace_back("effectAtlas", std::array{columns, rows, 0.0f, 0.0f});
			}

			return result;
		}

		const material_constant* find_own_constant(const std::vector<material_constant>& own_constants, const std::uint32_t hash)
		{
			const auto entry = std::ranges::find_if(own_constants, [&](const material_constant& constant)
			{
				return techset::native::hash_name(constant.name.data()) == hash;
			});

			return entry == own_constants.end() ? nullptr : &*entry;
		}

		bool has_all_values(const Material* asset, const std::vector<std::uint32_t>& textures, const std::vector<std::uint32_t>& constants,
			const std::vector<material_constant>& own_constants, native_stats& stats)
		{
			auto result = true;
			for (const auto hash : textures)
			{
				if (!find_by_hash(asset->textureTable, asset->textureCount, hash) && !map_data::find_texture(hash))
				{
					add_missing(stats.missing_textures, hash, asset->name);
					result = false;
				}
			}

			for (const auto hash : constants)
			{
				if (!find_by_hash(asset->constantTable, asset->constantCount, hash) && !find_own_constant(own_constants, hash) && !map_data::find_constant(hash))
				{
					add_missing(stats.missing_constants, hash, asset->name);
					result = false;
				}
			}

			return result;
		}

		std::optional<std::string> convert_image(const GfxImage* image)
		{
			if (!image || !image->name)
			{
				return {};
			}

			if (const auto name = gfximage::dump_native(image))
			{
				return name;
			}

			return image->name[0] == '$' ? std::optional<std::string>(image->name) : std::nullopt;
		}

		void set_image(target::MaterialTextureDef& texture, const std::string& name, utils::memory::allocator& allocator)
		{
			texture.u.image = allocator.allocate<target::GfxImage>();
			texture.u.image->name = allocator.duplicate_string(name);
			if (name.starts_with('$'))
			{
				add_csv_row("image", name, true);
			}
		}

		void convert_texture(const Material* asset, target::MaterialTextureDef& texture, native_stats& stats, utils::memory::allocator& allocator)
		{
			if (const auto* source = find_by_hash(asset->textureTable, asset->textureCount, texture.nameHash))
			{
				const auto image = convert_image(source->image);
				if (!image)
				{
					ZONETOOL_WARNING("Material \"%s\": texture 0x%08X has no pixels and becomes \"$white\"", asset->name, texture.nameHash);
				}

				texture.nameStart = source->nameStart;
				texture.nameEnd = source->nameEnd;
				texture.samplerState = source->samplerState;
				texture.semantic = static_cast<unsigned char>(gfximage::convert_semantic(static_cast<TextureSemantic>(source->semantic)));
				set_image(texture, image.value_or("$white"), allocator);
				stats.source_textures++;
				return;
			}

			const auto* map_texture = map_data::find_texture(texture.nameHash);
			const std::string_view name(map_texture->name);
			texture.nameStart = name.front();
			texture.nameEnd = name.back();
			texture.samplerState = map_texture->sampler_state;
			texture.semantic = static_cast<unsigned char>(map_texture->semantic);
			set_image(texture, map_texture->image, allocator);
			stats.map_textures++;
		}

		void convert_textures(const Material* asset, const std::vector<std::uint32_t>& hashes, target::Material* material, native_stats& stats,
			utils::memory::allocator& allocator)
		{
			material->textureCount = static_cast<unsigned char>(hashes.size());
			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(hashes.size());
			for (auto i = 0u; i < hashes.size(); i++)
			{
				material->textureTable[i].nameHash = hashes[i];
				convert_texture(asset, material->textureTable[i], stats, allocator);
			}
		}

		void convert_constants(const Material* asset, const std::vector<std::uint32_t>& hashes, const std::vector<material_constant>& own_constants,
			target::Material* material, native_stats& stats, utils::memory::allocator& allocator)
		{
			material->constantCount = static_cast<unsigned char>(hashes.size());
			material->constantTable = allocator.allocate_array<target::MaterialConstantDef>(hashes.size());
			for (auto i = 0u; i < hashes.size(); i++)
			{
				auto& constant = material->constantTable[i];
				constant.nameHash = hashes[i];
				if (const auto* source = find_by_hash(asset->constantTable, asset->constantCount, hashes[i]))
				{
					std::ranges::copy(source->name, constant.name);
					std::ranges::copy(source->literal, constant.literal);
					stats.source_constants++;
					continue;
				}

				if (const auto* own_constant = find_own_constant(own_constants, hashes[i]))
				{
					std::strncpy(constant.name, own_constant->name.data(), sizeof(constant.name));
					std::ranges::copy(own_constant->value, constant.literal);
					continue;
				}

				const auto* map_constant = map_data::find_constant(hashes[i]);
				std::strncpy(constant.name, map_constant->name, sizeof(constant.name));
				std::ranges::copy(map_constant->value, constant.literal);
				stats.map_constants++;
			}
		}

		buffer_layout make_buffer_layout(const target::MaterialTechnique* technique, const std::vector<std::uint32_t>& constants)
		{
			buffer_layout layout{};
			layout.vs.registers.assign(constants.size(), 0xFFFF);
			layout.ps.registers.assign(constants.size(), 0xFFFF);

			for (auto pass = 0; pass < technique->hdr.passCount; pass++)
			{
				const auto& data = technique->passArray[pass];
				for (auto i = 0; i < data.perPrimArgCount + data.perObjArgCount + data.stableArgCount; i++)
				{
					const auto& arg = data.args[i];
					if (arg.type != target::MTL_ARG_MATERIAL_CONST)
					{
						continue;
					}

					const auto index = std::ranges::lower_bound(constants, arg.u.nameHash) - constants.begin();
					for (const auto& [stage, buffer] : {std::pair{target::MTL_SHADER_STAGE_VERTEX, &layout.vs}, std::pair{target::MTL_SHADER_STAGE_PIXEL, &layout.ps}})
					{
						if (arg.shader & stage)
						{
							buffer->registers[index] = arg.dest;
							buffer->size = std::max<std::uint16_t>(buffer->size, static_cast<std::uint16_t>((arg.dest + 1) * sizeof(vec4_t)));
						}
					}
				}
			}

			return layout;
		}

		void fill_stage(const stage_layout& layout, const target::MaterialConstantDef* constants, unsigned int& data_size, unsigned char*& data,
			unsigned int& offset_count, unsigned short*& offsets, utils::memory::allocator& allocator)
		{
			if (!layout.size)
			{
				return;
			}

			data_size = layout.size;
			data = allocator.allocate_array<unsigned char>(layout.size);
			offset_count = static_cast<unsigned int>(layout.registers.size());
			offsets = allocator.allocate_array<unsigned short>(layout.registers.size());
			for (auto i = 0u; i < layout.registers.size(); i++)
			{
				if (layout.registers[i] == 0xFFFF)
				{
					offsets[i] = 0xFFFF;
					continue;
				}

				offsets[i] = static_cast<unsigned short>(layout.registers[i] * sizeof(vec4_t));
				std::memcpy(data + offsets[i], constants[i].literal, sizeof(constants[i].literal));
			}
		}

		void convert_constant_buffers(const target::MaterialTechniqueSet* techset, const std::vector<std::uint32_t>& constants, target::Material* material,
			utils::memory::allocator& allocator)
		{
			std::ranges::fill(material->constantBufferIndex, static_cast<unsigned char>(0xFF));

			std::vector<buffer_layout> layouts;
			for (auto slot = 0; slot < target::TECHNIQUE_COUNT; slot++)
			{
				const auto* technique = techset->techniques[slot];
				if (!technique)
				{
					continue;
				}

				const auto layout = make_buffer_layout(technique, constants);
				if (!layout.vs.size && !layout.ps.size)
				{
					continue;
				}

				const auto entry = std::ranges::find(layouts, layout);
				material->constantBufferIndex[slot] = static_cast<unsigned char>(entry - layouts.begin());
				if (entry == layouts.end())
				{
					layouts.emplace_back(layout);
				}
			}

			material->constantBufferCount = static_cast<unsigned char>(layouts.size());
			material->constantBufferTable = allocator.allocate_array<target::MaterialConstantBufferDef>(layouts.size());
			for (auto i = 0u; i < layouts.size(); i++)
			{
				auto& buffer = material->constantBufferTable[i];
				fill_stage(layouts[i].vs, material->constantTable, buffer.vsDataSize, buffer.vsData, buffer.vsOffsetDataSize, buffer.vsOffsetData, allocator);
				fill_stage(layouts[i].ps, material->constantTable, buffer.psDataSize, buffer.psData, buffer.psOffsetDataSize, buffer.psOffsetData, allocator);
			}
		}

		void log_missing(const std::string_view kind, const std::map<std::uint32_t, missing_argument>& missing)
		{
			for (const auto& [hash, argument] : missing)
			{
				ZONETOOL_WARNING("%s 0x%08X has no IW7 value and no map data, %zu materials are not native, first \"%s\"", kind.data(), hash, argument.count,
					argument.material.data());
			}
		}
	}

	std::string get_native_name(const Material* asset, const techset::native::usage usage)
	{
		switch (usage)
		{
		case techset::native::usage::static_model:
			return std::format("{}_sm", asset->name);
		case techset::native::usage::world_model:
			return std::format("{}_wm", asset->name);
		default:
			return asset->name;
		}
	}

	std::optional<native_material> convert_native(const Material* asset, const std::string& name, const material_variant& variant, native_stats& stats)
	{
		const auto usage = variant.usage;
		const auto effect = techset::native::is_effect(usage);
		const auto free_decal = !effect && decal_order::is_free(asset);
		const auto camera_region = static_cast<std::uint8_t>(effect ? CAMERA_REGION_EMISSIVE : free_decal ? CAMERA_REGION_LIT_TRANS : asset->cameraRegion);
		const auto* techset = techset::native::convert(asset->techniqueSet, usage, camera_region);
		if (!techset)
		{
			return {};
		}

		const auto textures = collect_hashes(techset, {target::MTL_ARG_MATERIAL_TEXTURE, target::MTL_ARG_MATERIAL_SAMPLER});
		const auto constants = collect_hashes(techset, {target::MTL_ARG_MATERIAL_CONST});
		const auto own_constants = get_own_constants(asset, variant);
		if (!has_all_values(asset, textures, constants, own_constants, stats))
		{
			return {};
		}

		utils::memory::allocator allocator;
		const auto states = convert_states(asset, techset);
		const auto lit = techset->techniques[target::TECHNIQUE_LIT] != nullptr;

		auto* material = allocator.allocate<target::Material>();
		material->info.name = name.data();
		material->info.gameFlags = convert_game_flags(asset->info.gameFlags, usage, techset);
		material->info.textureAtlasRowCount = asset->info.textureAtlasRowCount;
		material->info.textureAtlasColumnCount = asset->info.textureAtlasColumnCount;
		material->info.textureAtlasFrameBlend = asset->info.textureAtlasFrameBlend;
		material->info.textureAtlasAsArray = asset->info.textureAtlasAsArray;
		material->info.surfaceTypeBits = static_cast<target::SurfaceTypeBits>(convert_surface_type_bits(asset->info.surfaceTypeBits));
		material->stateFlags = convert_state_flags(asset->stateFlags, states);
		material->cameraRegion = convert_camera_region(camera_region, techset);
		if (effect)
		{
			material->info.sortKey = convert_effect_sort_key(asset->info.sortKey, techset);
			material->cameraRegion = target::CAMERA_REGION_EMISSIVE;
		}
		else if (free_decal)
		{
			const auto decal_key = decal_order::find_sort_key(asset->name).value_or(asset->info.sortKey);
			material->info.sortKey = std::clamp<std::uint8_t>(decal_key + 11, target::MTL_SORTKEY_HAIR, target::MTL_SORTKEY_WINDOW_INSIDE - 1); // below 28: no depth sort (0x1405B4D30)
		}
		else if (const auto decal_key = decal_order::find_sort_key(asset->name); decal_key && material->cameraRegion == target::CAMERA_REGION_LIT_DECAL)
		{
			material->info.sortKey = *decal_key;
		}
		else
		{
			material->info.sortKey = reads_scene_copy(techset) ? static_cast<std::uint8_t>(target::MTL_SORTKEY_UNKNOWN48)
				: fit_sort_key(convert_sort_key(asset->info.sortKey, lit), material->cameraRegion);
		}
		material->materialType = convert_material_type(asset->techniqueSet->name);
		material->assetFlags = asset->assetFlags;
		material->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
		material->techniqueSet->name = techset->name;
		std::ranges::copy(states.entries, material->stateBitsEntry);

		convert_textures(asset, textures, material, stats, allocator);
		convert_constants(asset, constants, own_constants, material, stats, allocator);
		convert_constant_buffers(techset, constants, material, allocator);

		target::material::dump(material);
		dump_statebits_map(techset->name, name, states.states);
		add_csv_row("material", name);
		stats.materials++;

		const auto* prepass = states.find(target::TECHNIQUE_ZPREPASS);
		const auto occluder = material->cameraRegion == target::CAMERA_REGION_LIT_OPAQUE && prepass && is_solid(*prepass) && !name.contains("non_occluder");
		return native_material{name, material->cameraRegion, techset->worldVertFormat, occluder};
	}

	native_material dump_scene_copy_request()
	{
		target::MaterialTechniqueSet techset{};
		techset.name = "scene_copy_request_iw7";
		target::techset::dump(&techset);
		add_csv_row("techset", techset.name);

		target::Material material{};
		material.info.name = "scene_copy_request";
		material.info.sortKey = target::MTL_SORTKEY_UNKNOWN48; // copies the scene (0x1400EAA30)
		material.cameraRegion = target::CAMERA_REGION_EMISSIVE;
		material.techniqueSet = &techset;
		std::ranges::fill(material.stateBitsEntry, static_cast<unsigned char>(0xFF));
		target::material::dump(&material);
		dump_statebits_map(techset.name, material.info.name, {default_state()});
		add_csv_row("material", material.info.name);
		return {material.info.name, material.cameraRegion, techset.worldVertFormat, false};
	}

	void log_stats(const native_stats& stats)
	{
		ZONETOOL_INFO("Native materials: %zu; textures: %zu from IW7, %zu map; constants: %zu from IW7, %zu map", stats.materials, stats.source_textures,
			stats.map_textures, stats.source_constants, stats.map_constants);
		log_missing("Texture", stats.missing_textures);
		log_missing("Constant", stats.missing_constants);
	}
}
