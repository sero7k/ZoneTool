#include <std_include.hpp>
#include "converter.hpp"
#include "../look.hpp"
#include "sea.hpp"
#include "shader_patch.hpp"
#include "terrain.hpp"

#include <t7/zone/loader.hpp>
#include <utils/cryptography.hpp>
#include <utils/shader_compiler.hpp>

namespace zonetool::t9::converter::t7::material
{
	namespace
	{
		namespace target = zonetool::t7;

		std::filesystem::path bo3_folder;
		std::vector<std::unique_ptr<target::loaded_zone>> donor_zones;
		std::vector<std::unique_ptr<target::loaded_zone>> techset_zones;
		std::unordered_map<std::string, const target::Material*> donors;
		std::unordered_set<std::string> common_techsets;
		std::unordered_set<std::string> common_images;
		std::unordered_map<std::string, const target::MaterialTechniqueSet*> map_techsets;
		std::unordered_map<std::string, const target::MaterialTechniqueSet*> stock_techsets;
		std::map<std::string, unsigned int> mismatches;
		std::unordered_set<std::string> material_mismatches;
		std::unordered_map<const Material*, const TerrainLayer*> terrain_layers;
		std::unordered_map<const Material*, std::array<float, 3>> terrain_tints;
		std::unordered_map<const Material*, image::ground_blend> ground_blends;
		std::unordered_map<std::string, std::unique_ptr<material_variant>> variants;
		std::unordered_map<std::string, std::string> written_materials; // content without the name
		std::unordered_map<std::string, std::string> merged_materials;

		void add_mismatch(const std::string& text) // counts a mismatch one time for each material
		{
			if (material_mismatches.emplace(text).second)
			{
				mismatches[text]++;
			}
		}

		std::string strip_reference(const char* name)
		{
			return name && name[0] == ',' ? name + 1 : (name ? name : "");
		}

		void load_donor_zones(const std::initializer_list<std::string_view> zone_names)
		{
			static std::set<std::string_view> known_zones;
			for (const auto zone_name : zone_names)
			{
				if (!known_zones.emplace(zone_name).second)
				{
					continue;
				}

				const auto path = bo3_folder / "zone" / std::format("{}.ff", zone_name);
				if (!std::filesystem::exists(path))
				{
					ZONETOOL_WARNING("stock BO3 zone \"%s\" is missing, its techsets are not available", zone_name.data());
					continue;
				}

				auto zone = target::load_zone(path);
				const auto is_map_zone = zone_name.starts_with("mp_") && zone_name != "mp_common" && zone_name != "mp_patch";
				const auto is_donor_zone = zone_name.ends_with("_common") || zone_name == "mp_nuketown_x";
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
							stock_techsets.try_emplace(techset->name, techset);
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

				(is_donor_zone ? donor_zones : techset_zones).emplace_back(std::move(zone));
			}
		}

		void load_donors()
		{
			if (donor_zones.empty())
			{
				load_donor_zones({"core_common", "mp_common", "mp_patch", "mp_nuketown_x", "core_pre_gfx", "core_gfx", "core_patch", "core_ui", "mp_aerospace", "mp_biodome"});
			}
		}

		const char* get_techset_hash(const std::string_view kind);
		const MaterialTextureDef* find_texture(const Material* asset, const std::uint32_t slot);

		constexpr std::string_view weapon_camo_techset = "mc/lit_weapon_camo#e6142445";

		bool is_camo_map(const std::uint32_t slot) // the others come from the gun
		{
			return slot == TEXTURE_SLOT_COLOR_MAP || slot == TEXTURE_SLOT_NORMAL_MAP || slot == TEXTURE_SLOT_SPEC_COLOR_MAP || slot == target_slot_gloss_map;
		}

		void find_plain_camo() // a stock camo that takes the normal map of the gun
		{
			const auto is_plain = [](const target::Material* material)
			{
				return std::any_of(material->textureTable, material->textureTable + material->textureCount, [](const target::MaterialTextureDef& texture)
				{
					return texture.image && texture.image->name && std::string_view(texture.image->name).ends_with("$camo_base_normal");
				});
			};

			auto& donor = donors[std::string(weapon_camo_techset)];
			for (auto zone = donor_zones.begin(); zone != donor_zones.end() && (!donor || !is_plain(donor)); ++zone)
			{
				for (const auto& asset : (*zone)->assets)
				{
					const auto* material = static_cast<const target::Material*>(asset.header);
					if (asset.type == target::ASSET_TYPE_MATERIAL && material->techniqueSet && strip_reference(material->techniqueSet->name) == weapon_camo_techset && is_plain(material))
					{
						donor = material;
						break;
					}
				}
			}
		}

		std::string get_water_techset(const std::string_view kind, const Material* asset)
		{
			const auto has_decal = find_texture(asset, TEXTURE_SLOT_DECAL_MAP) != nullptr;
			const std::string name = kind == "mc/" ? "mc/lit_water_sim_flow_normal_only_sun#e6142445" : has_decal ? "wc/lit_water_sim_flow_normal_color#882572b8"
				: "wc/lit_water_sim_flow_normal_only_sun_expensive#882572b8";
			if (kind != "mcs/" && !donors.contains(name))
			{
				load_donor_zones({kind == "mc/" ? "mp_kung_fu" : has_decal ? "mp_redwood" : "mp_havoc"});
			}

			return kind != "mcs/" && donors.contains(name) ? name : std::string(kind) + "glass" + get_techset_hash(kind);
		}

		const MaterialTextureDef* find_emissive_texture(const Material* asset)
		{
			for (const auto slot : {TEXTURE_SLOT_EMISSIVE_MAP, TEXTURE_SLOT_EMISSIVE_MAP1, TEXTURE_SLOT_EMISSIVE_MAP0})
			{
				if (const auto* texture = find_texture(asset, slot))
				{
					return texture;
				}
			}

			return nullptr;
		}

		bool has_emissive_map(const Material* asset)
		{
			return find_emissive_texture(asset) != nullptr;
		}

		bool has_swapped_color_and_normal(const Material* asset);

		bool is_reticle(const Material* asset)
		{
			return find_texture(asset, TEXTURE_SLOT_RETICLE_COLOR_MAP) && find_texture(asset, TEXTURE_SLOT_RETICLE_DETAIL_MAP);
		}

		constexpr std::string_view reticle_techset = "mc/reticle_dynamic#e6142445";
		constexpr std::string_view glow_card_techset = "mc/lit_emissive_transparent#e6142445";
		constexpr std::string_view aimed_lens_techset = "mc/set_stencil_128#e6142445"; // all stock scopes, no scope blur inside
		constexpr std::string_view thermal_techset = "mc/thermal_scope#e6142445";

		bool is_glow_card(const Material* asset) // the reticle of a scope
		{
			return has_emissive_map(asset) && !find_texture(asset, TEXTURE_SLOT_COLOR_MAP) && !find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
		}

		const MaterialTechniqueSet* resolve_techset(const Material* asset)
		{
			if (!asset->techniqueSet)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const MaterialTechniqueSet*>(db_find_asset(ASSET_TYPE_TECHSET, xhash_name(asset->techniqueSet->name)));
			return loaded ? loaded : asset->techniqueSet;
		}

		const MaterialShaderProgram* get_program(const MaterialTechniqueSet* techset, const std::size_t technique_index, const shader_stage stage)
		{
			const auto* technique = techset && technique_index < std::size(techset->techniques) ? techset->techniques[technique_index] : nullptr;
			const auto* shader_set = technique ? technique->passes[0].shaderSet : nullptr;
			return shader_set ? shader_set->programs[stage == shader_stage::vertex ? 0 : 1] : nullptr;
		}

		const MaterialShaderProgram* get_pixel_program(const MaterialTechniqueSet* techset, const std::size_t technique_index)
		{
			return get_program(techset, technique_index, shader_stage::pixel);
		}

		std::span<const std::uint8_t> get_constant_data(const Material* asset, const std::size_t technique_index, const shader_stage stage)
		{
			const auto& physical = asset->physicalData;
			const auto* entries = technique_index < std::size(physical.entrySets) ? physical.entrySets[technique_index] : nullptr;
			const auto* entry = entries ? entries->entries[stage == shader_stage::vertex ? 0 : 2] : nullptr;
			if (!entry || !physical.data || entry->offset + entry->size > physical.dataSize)
			{
				return {};
			}

			return {physical.data + entry->offset, entry->size};
		}

		std::span<const std::uint8_t> get_pixel_constant_data(const Material* asset, const std::size_t technique_index)
		{
			return get_constant_data(asset, technique_index, shader_stage::pixel);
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

		std::unordered_map<const std::uint8_t*, shader_reflection> reflections;

		const std::vector<dxil::cbuffer>& get_constant_buffers(const std::uint8_t* bytecode, const std::size_t size)
		{
			if (const auto reflection = reflections.find(bytecode); reflection != reflections.end())
			{
				return reflection->second.constant_buffers;
			}

			static std::unordered_map<const std::uint8_t*, std::vector<dxil::cbuffer>> known;
			const auto [entry, added] = known.try_emplace(bytecode);
			if (added)
			{
				entry->second = dxil::read_cbuffers(bytecode, size);
			}

			return entry->second;
		}

		const std::vector<dxil::cbuffer>& get_structured_buffers(const std::uint8_t* bytecode, const std::size_t size)
		{
			static std::unordered_map<const std::uint8_t*, std::vector<dxil::cbuffer>> known;
			const auto [entry, added] = known.try_emplace(bytecode);
			if (added)
			{
				entry->second = dxil::read_structured_buffers(bytecode, size);
			}

			return entry->second;
		}

		bool reads_vertex_color(const MaterialTechniqueSet* techset) // rgb in a lit pixel shader
		{
			static std::unordered_map<const MaterialTechniqueSet*, bool> known;
			const auto [entry, added] = known.try_emplace(techset, false);
			for (const auto technique : {3u, 11u, 12u, 13u, 14u})
			{
				const auto* program = added ? get_pixel_program(techset, technique) : nullptr;
				const auto reflection = program ? reflections.find(program->bytecode) : reflections.end();
				entry->second |= reflection != reflections.end() ? (reflection->second.color_mask & 7) != 0
					: program && program->bytecode && (dxil::read_input_mask(program->bytecode, program->bytecodeSize, "COLOR", 0) & 7) != 0;
			}

			return entry->second;
		}

		bool fades_reveal_decal(const MaterialTechniqueSet* techset) // coverage = reveal law x mask x colour alpha
		{
			static std::unordered_map<const MaterialTechniqueSet*, bool> known;
			const auto [entry, added] = known.try_emplace(techset, false);
			const auto* program = added ? get_pixel_program(techset, 13) : nullptr;
			if (program && program->bytecode)
			{
				entry->second = dxil::scales_opacity_by_texture_alpha(program->bytecode, program->bytecodeSize);
			}

			return entry->second;
		}

		bool writes_only_normals(const MaterialTechniqueSet* techset) // gbuffer decal PS without a colour map
		{
			static std::unordered_map<const MaterialTechniqueSet*, bool> known;
			const auto [entry, added] = known.try_emplace(techset, false);
			const auto* program = added && !get_pixel_program(techset, 13) && !get_pixel_program(techset, 14) ? get_pixel_program(techset, 3) : nullptr;
			if (program && program->bytecode)
			{
				const auto reflection = reflections.find(program->bytecode);
				const auto names = reflection != reflections.end() ? reflection->second.texture_names : dxil::read_srv_names(program->bytecode, program->bytecodeSize);
				entry->second = std::ranges::contains(names, "normalMap") && std::ranges::none_of(names, [](const std::string& name) { return name.contains("olor"); });
			}

			return entry->second;
		}

		std::optional<material_instance> read_own_instance(const Material* asset)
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
				const auto buffers = program && program->bytecode ? get_structured_buffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* layout = dxil::find_cbuffer(buffers, "g_MaterialInstanceData");
				if (layout && layout->size == images->instanceDataCount * sizeof(std::uint32_t))
				{
					return material_instance{{reinterpret_cast<const std::uint8_t*>(images->instanceData), layout->size}, *layout, images};
				}
			}

			return {};
		}

		std::optional<material_instance> read_material_instance(const Material* asset)
		{
			auto instance = read_own_instance(asset);
			const auto layer = terrain_layers.find(asset);
			if (layer == terrain_layers.end())
			{
				return instance;
			}

			static std::unordered_map<const TerrainLayer*, std::vector<std::uint8_t>> layer_data; // of the material, then of its layer
			auto& data = layer_data[layer->second];
			const auto start = instance ? static_cast<std::uint32_t>(instance->data.size()) : 0u;
			const auto* bytes = reinterpret_cast<const std::uint8_t*>(layer->second);
			std::vector<std::uint8_t> joined;
			if (instance)
			{
				joined.assign(instance->data.begin(), instance->data.end());
			}

			joined.insert(joined.end(), bytes, bytes + sizeof(TerrainLayer));
			if (data != joined)
			{
				data = std::move(joined);
			}

			dxil::cbuffer layout{"TerrainLayer", static_cast<std::uint32_t>(data.size()),
			{
				{"perceptualRoughnessRange", "float2", start + static_cast<std::uint32_t>(offsetof(TerrainLayer, perceptualRoughnessRange)), sizeof(TerrainLayer::perceptualRoughnessRange), 0},
				{"diffuseConsts.colorTint", "float3", start + static_cast<std::uint32_t>(offsetof(TerrainLayer, colorTint)), sizeof(TerrainLayer::colorTint), 0},
			}};
			if (instance)
			{
				layout.fields.insert(layout.fields.end(), instance->layout.fields.begin(), instance->layout.fields.end());
			}

			return material_instance{data, layout, asset->imageSets[0]};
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
			if (const auto ground = terrain_tints.find(asset); ground != terrain_tints.end())
			{
				return color_tint{ground->second, nullptr, false};
			}

			if (const auto instance = read_material_instance(asset))
			{
				auto tint = read_constant<std::array<float, 3>>(instance->data, &instance->layout, "diffuseConsts.colorTint");
				const auto start = read_constant<std::array<float, 3>>(instance->data, &instance->layout, "terrainConsts.wldSpaceTintColorStart");
				const auto end = read_constant<std::array<float, 3>>(instance->data, &instance->layout, "terrainConsts.wldSpaceTintColorEnd");
				if (start && end)
				{
					const auto* mask = find_instance_image(*instance, "terrainConsts.wldSpaceTintTransitionMask");
					const auto weight = mask ? image::get_average_value(mask).value_or(0.5f) : 0.0f;
					tint = std::array{std::lerp((*start)[0], (*end)[0], weight), std::lerp((*start)[1], (*end)[1], weight), std::lerp((*start)[2], (*end)[2], weight)};
				}

				if (!tint || is_unit_tint(*tint))
				{
					return {};
				}

				const auto* mask = terrain_layers.contains(asset) ? find_texture(asset, TEXTURE_SLOT_TINT_MASK) : nullptr;
				const auto alpha_mask = !(start && end) && !terrain_layers.contains(asset) && !instance->layout.find("diffuseConsts.tintMask");
				return color_tint{*tint, mask ? mask->image : find_instance_image(*instance, "diffuseConsts.tintMask"), alpha_mask};
			}

			const auto* techset = resolve_techset(asset);
			for (const auto technique_index : {5u, 6u, 7u, 3u, 4u})
			{
				const auto* program = get_pixel_program(techset, technique_index);
				const auto cbuffers = program && program->bytecode ? get_constant_buffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto data = get_pixel_constant_data(asset, technique_index);
				auto tint = read_constant<std::array<float, 3>>(data, globals, "colorTint");
				if (!tint)
				{
					continue;
				}

				if (is_unit_tint(*tint))
				{
					return {};
				}

				const auto* mask = find_texture(asset, TEXTURE_SLOT_TINT_MASK);
				return color_tint{*tint, mask ? mask->image : nullptr, false};
			}

			return {};
		}

		bool is_two_sided(const Material* asset)
		{
			const auto* techset = resolve_techset(asset);
			const auto* technique = techset ? techset->techniques[5] : nullptr;
			const auto* shader_set = technique ? technique->passes[0].shaderSet : nullptr;
			return shader_set && shader_set->layout && !(shader_set->layout->rasterFlags & RASTER_FLAG_CULL_BACK);
		}

		std::uint32_t get_techset_flags(const Material* asset)
		{
			const auto* techset = resolve_techset(asset);
			return techset ? techset->flags : 0;
		}

		std::span<const std::uint8_t> find_constant(const Material* asset, const std::optional<material_instance>& instance, const std::string_view name,
			const shader_stage stage = shader_stage::pixel)
		{
			if (instance)
			{
				for (const auto& field : instance->layout.fields)
				{
					if (field.name.substr(field.name.rfind('.') + 1) == name && field.offset + field.size <= instance->data.size())
					{
						return instance->data.subspan(field.offset, field.size);
					}
				}

				return {};
			}

			const auto* techset = resolve_techset(asset);
			std::span<const std::uint8_t> unread;
			for (const auto technique_index : {3u, 4u, 5u, 6u, 7u}) // a technique holds 0 for what its shader does not read
			{
				const auto* program = get_program(techset, technique_index, stage);
				const auto cbuffers = program && program->bytecode ? get_constant_buffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto* field = globals ? globals->find(name) : nullptr;
				const auto data = get_constant_data(asset, technique_index, stage);
				if (field && field->offset + field->size <= data.size())
				{
					const auto value = data.subspan(field->offset, field->size);
					if (std::ranges::any_of(value, [](const std::uint8_t byte) { return byte != 0; }))
					{
						return value;
					}

					unread = unread.empty() ? value : unread;
				}
			}

			return unread;
		}

		template <typename T>
		std::optional<T> find_constant_value(const Material* asset, const std::optional<material_instance>& instance, const std::string_view name,
			const shader_stage stage = shader_stage::pixel)
		{
			const auto data = find_constant(asset, instance, name, stage);
			if (data.size() < sizeof(T))
			{
				return {};
			}

			T value{};
			std::memcpy(&value, data.data(), sizeof(T));
			return value;
		}

		constexpr std::array<gloss_layer, 3> gloss_layers
		{{
			{TEXTURE_SLOT_ROUGHNESS, "perceptualRoughnessRange", target_slot_gloss_map, "glossRange"},
			{TEXTURE_SLOT_ROUGHNESS_DETAIL2, "perceptualRoughnessRange2", target_slot_gloss_map_detail2, "glossRange2"},
			{TEXTURE_SLOT_ROUGHNESS_DETAIL3, "perceptualRoughnessRange3", target_slot_gloss_map_detail3, "glossRange3"},
		}};

		bool has_reveal_weight(const Material* asset) // without a mix map the reveal map weighs the second layer (PS of techset 51f3d589c5df66b4)
		{
			return !find_texture(asset, TEXTURE_SLOT_MIX_MAP) && find_texture(asset, TEXTURE_SLOT_REVEAL_MAP);
		}

		std::uint32_t get_layer_count(const Material* asset)
		{
			if ((!find_texture(asset, TEXTURE_SLOT_MIX_MAP) && !has_reveal_weight(asset)) || !find_texture(asset, TEXTURE_SLOT_COLOR_MAP_DETAIL2) || !find_texture(asset, TEXTURE_SLOT_DETAIL_MAP2))
			{
				return 1;
			}

			return find_texture(asset, TEXTURE_SLOT_COLOR_MAP_DETAIL3) && find_texture(asset, TEXTURE_SLOT_DETAIL_MAP3) ? 3 : 2;
		}

		const char* get_techset_hash(const std::string_view kind)
		{
			return kind == "wc/" ? "#882572b8" : kind == "vd/" ? "#36ede2cf" : kind == "mcs/" ? "#3713e906" : "#e6142445";
		}

		std::string add_two_sided_techset(const std::string& name, const std::string& donor_name) // TODO: stock BO3 techset without culling, convert natively
		{
			const auto donor = stock_techsets.find(donor_name);
			if (donors.contains(name) || donor == stock_techsets.end())
			{
				return donors.contains(name) ? name : donor_name;
			}

			static utils::memory::allocator allocator;
			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *donor->second;
			techset->name = allocator.duplicate_string(name);
			for (const auto index : {2u, 3u, 4u, 5u}) // as in mc/lit_nocull
			{
				auto*& technique = techset->techniques[index];
				if (!technique || !technique->stateMap)
				{
					continue;
				}

				const auto* source = technique;
				technique = allocator.allocate<target::MaterialTechnique>();
				*technique = *source;
				technique->stateMap = allocator.allocate<target::GfxStateMap>();
				*technique->stateMap = *source->stateMap;
				technique->stateMap->primitive.cullMode = 0;
			}

			const auto* material = donors.at(donor_name);
			donors.emplace(name, material);
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
			return name;
		}

		std::string add_shaded_techset(const std::string& name, const std::string& donor_name, const std::string_view pixel_shader) // technique 6 draws the color
		{
			const auto donor = stock_techsets.find(donor_name);
			if (donors.contains(name) || donor == stock_techsets.end() || !donor->second->techniques[6])
			{
				return donors.contains(name) ? name : donor_name;
			}

			static utils::memory::allocator allocator;
			const auto program = utils::shader_compiler::compile(pixel_shader, name.data(), "main", "ps_5_0");
			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *donor->second;
			techset->name = allocator.duplicate_string(name);
			auto* technique = allocator.allocate<target::MaterialTechnique>();
			*technique = *donor->second->techniques[6];
			technique->name = allocator.duplicate_string(name + "_lit");
			for (auto& method : technique->drawMethods)
			{
				if (!method.pixelShader)
				{
					continue;
				}

				method.pixelShader = allocator.allocate<target::MaterialPixelShader>(); // one for each method (sub_141CD4550)
				method.pixelShader->name = allocator.duplicate_string(name + "_ps");
				auto& definition = method.pixelShader->prog.loadDef;
				definition.program = allocator.allocate_array<target::byte>(program.size());
				std::memcpy(definition.program, program.data(), program.size());
				definition.programSize = static_cast<target::uint>(program.size());
				definition.microCodeCrc = utils::cryptography::crc32::compute(definition.program, program.size());
			}

			techset->techniques[6] = technique;
			const auto* material = donors.at(donor_name);
			donors.emplace(name, material);
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
			return name;
		}

		std::string add_patched_techset(const std::string& donor_name, const std::string_view suffix,
			const std::function<std::optional<std::vector<std::uint8_t>>(std::span<const std::uint8_t>, const target::MaterialDrawMethod&)>& patch)
		{
			const auto name = std::string(donor_name).insert(donor_name.find('#'), suffix);
			const auto donor = stock_techsets.find(donor_name);
			if (donors.contains(name) || donor == stock_techsets.end())
			{
				return donors.contains(name) ? name : donor_name;
			}

			static utils::memory::allocator allocator;
			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *donor->second;
			techset->name = allocator.duplicate_string(name);
			auto patched_count = 0u;
			for (auto k = 0u; k < std::size(techset->techniques); k++)
			{
				if (!techset->techniques[k])
				{
					continue;
				}

				auto* technique = allocator.allocate<target::MaterialTechnique>();
				*technique = *techset->techniques[k];
				const std::string donor_technique = technique->name;
				technique->name = allocator.duplicate_string(name + donor_technique.substr(donor_technique.find('.')));
				techset->techniques[k] = technique;
				for (auto& method : technique->drawMethods)
				{
					if (!method.pixelShader)
					{
						continue;
					}

					const auto& source = method.pixelShader->prog.loadDef;
					const auto program = patch({reinterpret_cast<const std::uint8_t*>(source.program), source.programSize}, method);
					if (!program)
					{
						continue;
					}

					patched_count++;
					method.pixelShader = allocator.allocate<target::MaterialPixelShader>(); // one for each method (sub_141CD4550)
					method.pixelShader->name = allocator.duplicate_string(std::format("{}_{}_ps", name, k));
					auto& definition = method.pixelShader->prog.loadDef;
					definition.program = allocator.allocate_array<target::byte>(program->size());
					std::memcpy(definition.program, program->data(), program->size());
					definition.programSize = static_cast<target::uint>(program->size());
				}
			}

			if (!patched_count)
			{
				ZONETOOL_WARNING("techset \"%s\": its pixel shaders cannot take the patch \"%s\"", donor_name.data(), suffix.data());
				return donor_name;
			}

			donors.emplace(name, donors.at(donor_name));
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
			return name;
		}

		std::optional<std::uint32_t> find_register(const target::MaterialDrawMethod& method, const std::uint32_t slot)
		{
			const auto arguments = std::span(method.args, method.stableArgCount);
			const auto argument = std::ranges::find_if(arguments, [slot](const target::MaterialShaderArgument& value)
			{
				return value.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && value.u.nameHash == slot;
			});
			return argument != arguments.end() ? std::optional<std::uint32_t>(argument->location) : std::nullopt;
		}

		std::vector<std::uint32_t> get_layer_registers(const target::MaterialDrawMethod& method)
		{
			std::vector<std::uint32_t> registers;
			for (const auto& argument : std::span(method.args, method.stableArgCount))
			{
				if (argument.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && (argument.u.nameHash == TEXTURE_SLOT_COLOR_MAP || argument.u.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL2))
				{
					registers.push_back(argument.location);
				}
			}

			return registers;
		}

		using texture_patch = std::function<std::optional<std::vector<std::uint8_t>>(const target::MaterialDrawMethod& method, std::span<const std::uint8_t> program, std::uint32_t free_register)>;

		bool add_textures(target::MaterialDrawMethod& method, const std::string& name, const std::span<const std::uint32_t> slots, const texture_patch& patch, utils::memory::allocator& allocator)
		{
			auto free_register = std::uint16_t{13};
			for (const auto& argument : std::span(method.args, method.stableArgCount))
			{
				if (argument.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && argument.location >= free_register)
				{
					free_register = static_cast<std::uint16_t>(argument.location + 1);
				}
			}

			const auto& source = method.pixelShader->prog.loadDef;
			const auto program = patch(method, {reinterpret_cast<const std::uint8_t*>(source.program), source.programSize}, free_register);
			if (!program)
			{
				return false;
			}

			method.pixelShader = allocator.allocate<target::MaterialPixelShader>(); // one for each method (sub_141CD4550)
			method.pixelShader->name = allocator.duplicate_string(name + "_ps");
			auto& definition = method.pixelShader->prog.loadDef;
			definition.program = allocator.allocate_array<target::byte>(program->size());
			std::memcpy(definition.program, program->data(), program->size());
			definition.programSize = static_cast<target::uint>(program->size());

			std::vector arguments(method.args, method.args + method.stableArgCount);
			for (const auto slot : slots)
			{
				target::MaterialShaderArgument added{};
				added.type = target::MTL_ARG_MATERIAL_PIXEL_TEXTURE;
				added.location = free_register++;
				added.size = 1;
				added.u.nameHash = slot;
				const auto position = std::ranges::find_if(arguments, [&](const target::MaterialShaderArgument& argument)
				{
					return argument.type > added.type || (argument.type == added.type && argument.u.nameHash > added.u.nameHash);
				});
				arguments.insert(position, added);
			}

			method.stableArgCount = static_cast<target::byte>(arguments.size());
			method.args = allocator.allocate_array<target::MaterialShaderArgument>(arguments.size());
			std::ranges::copy(arguments, method.args);
			return true;
		}

		target::MaterialTextureDef find_slot_model(const target::Material* donor, const std::uint32_t slot)
		{
			const auto find = [slot](const target::Material* material)
			{
				const std::span textures(material->textureTable, material->textureCount);
				const auto found = std::ranges::find(textures, slot, &target::MaterialTextureDef::nameHash);
				return found != textures.end() ? &*found : nullptr;
			};

			if (const auto* own = find(donor))
			{
				return *own;
			}

			for (const auto* material : donors | std::views::values)
			{
				if (const auto* other = find(material))
				{
					return *other;
				}
			}

			return donor->textureTable[0];
		}

		const target::Material* add_slot(const target::Material* donor, const std::uint32_t slot, const std::uint32_t model_slot, utils::memory::allocator& allocator)
		{
			std::vector textures(donor->textureTable, donor->textureTable + donor->textureCount);
			auto added = find_slot_model(donor, model_slot);
			added.nameHash = slot;
			textures.insert(std::ranges::lower_bound(textures, added.nameHash, {}, &target::MaterialTextureDef::nameHash), added);

			auto* material = allocator.allocate<target::Material>();
			*material = *donor;
			material->textureCount = static_cast<decltype(material->textureCount)>(textures.size());
			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(textures.size());
			std::ranges::copy(textures, material->textureTable);
			return material;
		}

		std::string add_textures_techset(const std::string& donor_name, const std::string_view suffix, const std::span<const std::uint32_t> slots, const std::uint32_t model_slot, const texture_patch& patch) // at the first free register and the next ones
		{
			const auto name = std::string(donor_name).insert(donor_name.find('#'), suffix);
			const auto donor = stock_techsets.find(donor_name);
			const auto gbuffer = 3u;
			if (donors.contains(name) || donor == stock_techsets.end() || !donor->second->techniques[gbuffer])
			{
				return donors.contains(name) ? name : donor_name;
			}

			static utils::memory::allocator allocator;
			auto* technique = allocator.allocate<target::MaterialTechnique>();
			*technique = *donor->second->techniques[gbuffer];
			technique->name = allocator.duplicate_string(name + ".gbuffer");
			for (auto& method : technique->drawMethods)
			{
				if (method.pixelShader && !add_textures(method, name, slots, patch, allocator))
				{
					ZONETOOL_WARNING("techset \"%s\": its pixel shader cannot take the texture \"%s\"", donor_name.data(), suffix.data());
					return donor_name;
				}
			}

			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *donor->second;
			techset->name = allocator.duplicate_string(name);
			techset->techniques[gbuffer] = technique;
			const auto* material = donors.at(donor_name);
			for (const auto slot : slots)
			{
				material = add_slot(material, slot, model_slot, allocator);
			}

			donors.emplace(name, material);
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
			return name;
		}

		std::string add_texture_techset(const std::string& donor_name, const std::string_view suffix, const std::uint32_t slot, const std::uint32_t model_slot, const texture_patch& patch)
		{
			return add_textures_techset(donor_name, suffix, std::array{slot}, model_slot, patch);
		}

		void add_world_triple_techset() // BO3 has the three layers with gloss and specular maps for models only
		{
			const auto gbuffer = 3u;
			const std::string name = "wc/lit_micro_tile_triple_mix_advanced#882572b8";
			const std::string world_name = "wc/lit_micro_tile_triple_mix#882572b8";
			const std::string model_name = "mc/lit_micro_tile_triple_mix_advanced#e6142445";
			const auto world = stock_techsets.find(world_name);
			const auto model = stock_techsets.find(model_name);
			if (donors.contains(name) || world == stock_techsets.end() || model == stock_techsets.end() || !donors.contains(world_name) || !donors.contains(model_name)
				|| !world->second->techniques[gbuffer] || !model->second->techniques[gbuffer])
			{
				return;
			}

			static utils::memory::allocator allocator;
			auto* technique = allocator.allocate<target::MaterialTechnique>();
			*technique = *world->second->techniques[gbuffer];
			technique->name = allocator.duplicate_string(name + ".gbuffer");
			for (auto i = 0u; i < std::size(technique->drawMethods); i++)
			{
				auto& method = technique->drawMethods[i];
				const auto& source = model->second->techniques[gbuffer]->drawMethods[i];
				if (!method.pixelShader)
				{
					continue;
				}

				std::vector<std::uint32_t> registers;
				for (const auto& argument : std::span(source.args, source.stableArgCount))
				{
					if (argument.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE
						&& (argument.u.nameHash == TEXTURE_SLOT_COLOR_MAP || argument.u.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL2 || argument.u.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL3))
					{
						registers.push_back(argument.location);
					}
				}

				const auto get_program = [](const target::MaterialPixelShader* shader)
				{
					return shader ? std::span(reinterpret_cast<const std::uint8_t*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize) : std::span<const std::uint8_t>{};
				};
				const auto program = source.pixelShader ? shader_patch::make_world(get_program(source.pixelShader), get_program(method.pixelShader), registers) : std::nullopt;
				if (!program)
				{
					ZONETOOL_WARNING("techset \"%s\": the pixel shader of draw method %u cannot be made", name.data(), i);
					return;
				}

				method.pixelShader = allocator.allocate<target::MaterialPixelShader>();
				method.pixelShader->name = allocator.duplicate_string(std::format("{}_{}_ps", name, i));
				auto& definition = method.pixelShader->prog.loadDef;
				definition.program = allocator.allocate_array<target::byte>(program->size());
				std::memcpy(definition.program, program->data(), program->size());
				definition.programSize = static_cast<target::uint>(program->size());
				method.stableArgCount = source.stableArgCount;
				method.args = source.args;
			}

			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *world->second;
			techset->name = allocator.duplicate_string(name);
			techset->techniques[gbuffer] = technique;
			auto* material = allocator.allocate<target::Material>();
			*material = *donors.at(world_name);
			const auto* model_material = donors.at(model_name);
			material->textureCount = model_material->textureCount;
			material->textureTable = model_material->textureTable;
			material->samplerCount = model_material->samplerCount;
			material->samplerTable = model_material->samplerTable;
			std::ranges::copy(model_material->constantBufferInfo.constantBuffers[gbuffer].psStatic, material->constantBufferInfo.constantBuffers[gbuffer].psStatic);
			donors.emplace(name, material);
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
		}

		std::string add_base_color_techset(const std::string& donor_name, const bool with_alpha = false, const std::string_view suffix = "_base")
		{
			return add_texture_techset(donor_name, suffix, TEXTURE_SLOT_BASE_COLOR_MAP, TEXTURE_SLOT_COLOR_MAP, [with_alpha](const target::MaterialDrawMethod& method, const auto program, const auto free_register)
			{
				return shader_patch::multiply_textures(program, get_layer_registers(method), free_register, with_alpha);
			});
		}

		std::string add_soft_light_techset(const std::string& donor_name)
		{
			return add_texture_techset(donor_name, "_soft", TEXTURE_SLOT_BASE_COLOR_MAP, TEXTURE_SLOT_COLOR_MAP, [](const target::MaterialDrawMethod&, const auto program, const auto free_register)
			{
				return shader_patch::soft_light(program, free_register);
			});
		}

		std::string add_gloss_techset(const std::string& donor_name, const std::string_view suffix, const std::uint32_t slot, const std::uint32_t color_slot, const std::string& range_name)
		{
			return add_texture_techset(donor_name, suffix, slot, slot, [&](const target::MaterialDrawMethod& method, const auto program, const auto free_register)
			{
				const auto arguments = std::span(method.args, method.stableArgCount);
				const auto color = std::ranges::find_if(arguments, [&](const target::MaterialShaderArgument& argument)
				{
					return argument.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && argument.u.nameHash == color_slot;
				});
				const auto cbuffers = get_constant_buffers(program.data(), program.size());
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto* range = globals ? globals->find(range_name) : nullptr;
				return color != arguments.end() && range ? shader_patch::read_gloss(program, color->location, free_register, range->offset) : std::nullopt;
			});
		}

		bool has_occlusion(const Material* asset);

		std::string add_missing_maps(std::string name, const Material* asset) // gloss and occlusion maps that the stock techset has no slot for
		{
			if (has_swapped_color_and_normal(asset))
			{
				return name;
			}

			const auto lacks = [&](const std::uint32_t slot, const std::uint32_t target_slot)
			{
				const auto* donor = donors.at(name);
				return find_texture(asset, slot) && std::ranges::none_of(std::span(donor->textureTable, donor->textureCount),
					[target_slot](const target::MaterialTextureDef& texture) { return texture.nameHash == target_slot; });
			};

			if (lacks(TEXTURE_SLOT_ROUGHNESS, target_slot_gloss_map))
			{
				name = add_gloss_techset(name, "_gloss1", target_slot_gloss_map, TEXTURE_SLOT_COLOR_MAP, "glossRange");
			}

			if (name.contains("micro_tile") && lacks(TEXTURE_SLOT_ROUGHNESS_DETAIL2, target_slot_gloss_map_detail2))
			{
				name = add_gloss_techset(name, "_gloss2", target_slot_gloss_map_detail2, TEXTURE_SLOT_COLOR_MAP_DETAIL2, "glossRange2");
			}

			if (name.contains("triple_mix") && lacks(TEXTURE_SLOT_ROUGHNESS_DETAIL3, target_slot_gloss_map_detail3))
			{
				name = add_gloss_techset(name, "_gloss3", target_slot_gloss_map_detail3, TEXTURE_SLOT_COLOR_MAP_DETAIL3, "glossRange3");
			}

			if (name.contains("/lit_alphatest_reveal") && lacks(TEXTURE_SLOT_SPEC_COLOR_MAP, TEXTURE_SLOT_SPEC_COLOR_MAP))
			{
				name = add_texture_techset(name, "_spec1", TEXTURE_SLOT_SPEC_COLOR_MAP, TEXTURE_SLOT_COLOR_MAP, [](const target::MaterialDrawMethod& method, const auto program, const auto free_register)
				{
					const auto color = find_register(method, TEXTURE_SLOT_COLOR_MAP);
					return color ? shader_patch::read_specular(program, std::array{shader_patch::specular_layer{*color, free_register}}) : std::nullopt;
				});
			}

			if (name.contains("/lit_micro_tile_mix_alphatest") && (lacks(TEXTURE_SLOT_SPEC_COLOR_MAP, TEXTURE_SLOT_SPEC_COLOR_MAP) || lacks(TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2, TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2))) // PS of techset 2558b47c01b83302
			{
				const std::array<std::uint32_t, 2> slots{TEXTURE_SLOT_SPEC_COLOR_MAP, TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2};
				name = add_textures_techset(name, "_spec2", slots, TEXTURE_SLOT_COLOR_MAP, [](const target::MaterialDrawMethod& method, const auto program, const auto free_register)
				{
					const auto color = find_register(method, TEXTURE_SLOT_COLOR_MAP);
					const auto color2 = find_register(method, TEXTURE_SLOT_COLOR_MAP_DETAIL2);
					const auto mix = find_register(method, TEXTURE_SLOT_MIX_MAP);
					return color && color2 && mix ? shader_patch::read_specular(program, std::array{shader_patch::specular_layer{*color, free_register}, shader_patch::specular_layer{*color2, free_register + 1}}, mix) : std::nullopt;
				});
			}

			if (!name.contains("/vegetation") && has_occlusion(asset) && lacks(TEXTURE_SLOT_AO_MAP, TEXTURE_SLOT_AO_MAP)) // vegetation has vertex occlusion
			{
				name = add_texture_techset(name, "_ao", TEXTURE_SLOT_AO_MAP, TEXTURE_SLOT_AO_MAP, [](const target::MaterialDrawMethod&, const auto program, const auto free_register)
				{
					return shader_patch::read_occlusion(program, free_register);
				});
			}

			return name;
		}

		std::optional<std::array<float, 3>> read_thin_film(const Material* asset) // added to the reflection colour (PS of techset 4c3a68bd2cf17bf9); TODO: the hue that changes with the view
		{
			const auto* map = has_swapped_color_and_normal(asset) ? nullptr : find_texture(asset, TEXTURE_SLOT_THIN_FILM_MAP);
			const auto* lookup = map ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(xhash("$thinfilm_lookup")))) : nullptr;
			if (!lookup)
			{
				return {};
			}

			const auto instance = read_material_instance(asset);
			const auto thickness = find_constant_value<float>(asset, instance, "thinFilmThickness").value_or(0.0f);
			const auto refraction = find_constant_value<float>(asset, instance, "thinFilmRefraction").value_or(0.0f);
			if (thickness <= 0.0f || refraction <= 1.0f)
			{
				return {};
			}

			const auto depth = std::min(refraction * 0.4f, 1.0f) * std::min(thickness * 0.0004f, 1.0f) * image::get_average_value(map->image).value_or(1.0f);
			const auto half_texel = 0.5f / static_cast<float>(std::max<std::uint32_t>(lookup->width, 1u));
			const auto color = image::read_color(lookup, std::clamp(depth, half_texel, 1.0f - half_texel), half_texel);
			return color ? std::optional(std::array{(*color)[0], (*color)[1], (*color)[2]}) : std::nullopt;
		}

		constexpr auto film_mask = 0.02f; // BO3 mixes 0.04 and specColorTint by the mask and takes it from the colour

		constexpr std::string_view multi_detail_base = "lit_multidetail";
		constexpr std::array<std::uint32_t, 4> detail_normal_slots{TEXTURE_SLOT_DETAIL_NORMAL1, TEXTURE_SLOT_DETAIL_NORMAL2, TEXTURE_SLOT_DETAIL_NORMAL3, TEXTURE_SLOT_DETAIL_NORMAL4};

		bool is_detail_normal(const std::uint32_t slot)
		{
			return std::ranges::contains(detail_normal_slots, slot);
		}

		bool has_detail_normals(const Material* asset) // four weaves that a mask lays on a character or a weapon
		{
			return !has_swapped_color_and_normal(asset) && find_texture(asset, TEXTURE_SLOT_DETAIL_NORMAL_MASK) && std::ranges::any_of(detail_normal_slots, [&](const std::uint32_t slot)
			{
				const auto* map = find_texture(asset, slot);
				return map && (map->image->name.value & 0x7FFFFFFFFFFFFFFFull) != 0x0C3C2DCAA1919434ull; // $identitynormalmap
			});
		}

		bool is_body_placeholder(const MaterialTextureDef& texture) // the game puts the maps of the gun there when a camo is on
		{
			const auto name = texture.image ? texture.image->name.value & 0x7FFFFFFFFFFFFFFFull : 0ull;
			return (static_cast<std::uint32_t>(texture.slot) == TEXTURE_SLOT_CAMO_BODY_NORMAL && name == 0x5AA32A1A1BDC48DDull)
				|| (static_cast<std::uint32_t>(texture.slot) == TEXTURE_SLOT_CAMO_BODY_ROUGHNESS && name == 0x0B73840D7F47FACCull);
		}

		constexpr std::string_view weapon_techset = "mc/lit_weapon#e6142445";

		bool is_weapon(const Material* asset) // the game hands the mask of the gun to its camo
		{
			return !has_swapped_color_and_normal(asset) && find_texture(asset, TEXTURE_SLOT_CAMO_MASK)
				&& (!find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) || find_constant_value<std::uint32_t>(asset, read_material_instance(asset), "useColorSpec").value_or(0));
		}

		std::string find_donor_techset(const std::string_view kind, const std::string& base, const Material* asset, const bool two_sided = false)
		{
			const auto prefix = std::string(kind) + base;
			const auto hash = get_techset_hash(kind);
			const auto has_specular = find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) && !has_swapped_color_and_normal(asset); // impostor atlases: transmission colour
			const auto has_gloss = find_texture(asset, TEXTURE_SLOT_ROUGHNESS) || find_texture(asset, target_slot_gloss_map) || find_texture(asset, TEXTURE_SLOT_AO_MAP);
			const auto full_specular = has_specular && find_constant_value<std::uint32_t>(asset, read_material_instance(asset), "useColorSpec").value_or(0);

			std::vector<const char*> suffixes;
			if (full_specular)
			{
				suffixes = {"_advanced_fullspec", "_advanced", "_plus", ""};
			}
			else if (has_specular || read_thin_film(asset))
			{
				suffixes = {"_advanced", "_plus", ""};
			}
			else if (has_gloss)
			{
				suffixes = {"_plus", "_advanced", ""};
			}
			else
			{
				suffixes = {"", "_plus", "_advanced"};
			}

			for (const auto* suffix : suffixes)
			{
				const auto tail = std::string(suffix) + (base == multi_detail_base ? "_cc" : "") + hash;
				if (const auto name = prefix + tail; donors.contains(name))
				{
					return two_sided ? add_two_sided_techset(prefix + "_nocull" + tail, name) : name;
				}
			}

			return {};
		}

		bool is_white_image(const GfxImage* image);

		bool is_tiled(const Material* asset) // one layer at the scale of a tile (PS of techsets 4ca887a501f1b58b, 5d0d1569a147e931), the detail techsets have no rotation
		{
			if (has_swapped_color_and_normal(asset) || get_layer_count(asset) != 1)
			{
				return false;
			}

			return find_texture(asset, TEXTURE_SLOT_BREAK_UP_MAP)
				|| (find_texture(asset, TEXTURE_SLOT_DETAIL_MAP) && find_constant_value<float>(asset, read_material_instance(asset), "detailRotation"));
		}

		bool has_under_color(const Material* asset)
		{
			const auto* under = find_texture(asset, TEXTURE_SLOT_UNDER_COLOR_MAP);
			return under && under->image && !is_white_image(under->image);
		}

		const MaterialTextureDef* find_tile_texture(const Material* asset, const std::uint32_t slot)
		{
			const auto* texture = find_texture(asset, slot);
			if (texture || !is_tiled(asset))
			{
				return texture;
			}

			return slot == TEXTURE_SLOT_DETAIL_MAP1 ? find_texture(asset, TEXTURE_SLOT_DETAIL_MAP) : slot == TEXTURE_SLOT_BASE_COLOR_MAP ? find_texture(asset, TEXTURE_SLOT_UNDER_COLOR_MAP) : nullptr;
		}

		std::string get_tile_constant(const Material* asset, const std::string& name) // T9 names of the techsets without weather grime
		{
			static const std::unordered_map<std::string, std::string> names
			{
				{"detailScale1", "detailScale"}, {"detailScaleHeight1", "detailScaleHeight"}, {"rotateUVs1", "detailRotation"}, {"useUVOffsets1", "useUVOffsets"},
			};
			const auto found = names.find(name);
			return found != names.end() && is_tiled(asset) && !find_texture(asset, TEXTURE_SLOT_BREAK_UP_MAP) ? found->second : name;
		}

		bool has_wind(const std::string_view kind, const Material* asset)
		{
			return kind == "mc/" && !has_swapped_color_and_normal(asset)
				&& find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "vertexColorScale").has_value();
		}

		bool has_canopy_scatter(const Material* asset)
		{
			return !has_swapped_color_and_normal(asset)
				&& find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "treeCanopyScatterColor").has_value();
		}

		bool is_backlit(const Material* asset) // thin cloth and lamp shades
		{
			return !has_swapped_color_and_normal(asset) && find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP)
				&& find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "backlightScatterColor").has_value();
		}

		bool is_white_image(const GfxImage* image)
		{
			const std::array white_hashes{0x1D5701BC91BB0951ull, 0x2BABF948C70FE584ull, 0x136E216E86EE1426ull};
			const auto name = xhash_name(image->name);
			return name == "$white" || name == "$white_diffuse" || name == "$white_reveal" || name == "$reveal"
				|| std::ranges::contains(white_hashes, image->name.value & 0x7FFFFFFFFFFFFFFFull);
		}

		bool has_occlusion(const Material* asset)
		{
			const std::array neutral_hashes{0x3FD1EB9D1E41B805ull, 0x0502721627507854ull}; // $white_ao, $occlusion
			const auto* map = find_texture(asset, TEXTURE_SLOT_AO_MAP);
			return map && map->image && !std::ranges::contains(neutral_hashes, map->image->name.value & 0x7FFFFFFFFFFFFFFFull);
		}

		bool has_base_color(const Material* asset) // T9 multiplies the first two layers by it, not the third (PS of techset 3f182ea9f40c4919)
		{
			const auto* base = find_texture(asset, TEXTURE_SLOT_BASE_COLOR_MAP);
			return base && base->image && !is_white_image(base->image);
		}

		bool has_base_alpha(const Material* asset)
		{
			const auto* alpha = find_texture(asset, TEXTURE_SLOT_BASE_ALPHA_MAP);
			return alpha && alpha->image && !is_white_image(alpha->image) && find_texture(asset, TEXTURE_SLOT_BASE_COLOR_MAP);
		}

		bool is_reveal_mix(const Material* asset) // the reveal map weighs the second layer and cuts nothing (PS of techsets 391f1b8c70d92270, 0af437804dcf552f)
		{
			return !has_swapped_color_and_normal(asset) && get_layer_count(asset) == 2 && find_texture(asset, TEXTURE_SLOT_REVEAL_MAP);
		}

		bool is_solid_tile(const Material* asset) // white thickness map, no light comes through (PS of techset 37c86fe23a7b0a6f)
		{
			const auto* thickness = find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP);
			return thickness && (thickness->image->name.value & 0x7FFFFFFFFFFFFFFFull) == 0x60AF8BB1ABFBF429ull && is_tiled(asset);
		}

		bool is_backlit_cutout(const Material* asset)
		{
			const auto flags = get_techset_flags(asset);
			return is_backlit(asset) && (flags & TECHSET_FLAG_ALPHA_TEST) && !(flags & TECHSET_FLAG_OPAQUE_DEPTH);
		}

		std::vector<std::string> get_backlit_bases(const std::string_view kind, const Material* asset) // their depth pass cuts by the thickness map, as in T9
		{
			const auto has_gloss = find_texture(asset, TEXTURE_SLOT_ROUGHNESS) || find_texture(asset, TEXTURE_SLOT_AO_MAP) || find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP);
			const auto is_layered = get_layer_count(asset) > 1;
			if (kind == "mc/" && is_layered && has_gloss)
			{
				load_donor_zones({"mp_miniature"});
			}
			else if (kind == "mcs/" && (is_layered || has_gloss))
			{
				load_donor_zones({is_layered ? "mp_infection" : "mp_kung_fu"});
			}

			if (is_layered)
			{
				return {"lit_backlit_micro_tile_blend", "lit_backlit"};
			}

			return find_texture(asset, TEXTURE_SLOT_DETAIL_MAP) ? std::vector<std::string>{"lit_detail_backlit", "lit_backlit"} : std::vector<std::string>{"lit_backlit"};
		}

		std::string add_under_color_techset(const std::string& donor_name, const Material* asset) // PS of techset 5e1eb19176957273
		{
			const auto instance = read_material_instance(asset);
			const auto scale = find_constant_value<std::array<float, 2>>(asset, instance, "baseTexScale").value_or(std::array{1.0f, 1.0f});
			const auto strength = find_constant_value<float>(asset, instance, "blendStrength").value_or(1.0f);
			if (scale == std::array{1.0f, 1.0f} && strength == 1.0f)
			{
				return add_base_color_techset(donor_name);
			}

			const auto suffix = std::format("_base{:.0f}x{:.0f}x{:.0f}", scale[0] * 100.0f, scale[1] * 100.0f, strength * 100.0f);
			return add_texture_techset(donor_name, suffix, TEXTURE_SLOT_BASE_COLOR_MAP, TEXTURE_SLOT_COLOR_MAP, [&](const target::MaterialDrawMethod& method, const auto program, const auto free_register)
			{
				return shader_patch::multiply_textures(program, get_layer_registers(method), free_register, false, scale, strength);
			});
		}

		bool is_cut_by_reveal(const Material* asset) // and not by the alpha of the colour (PS of techsets 4a8ca87639e93623, 371bd254ad3c2fbb)
		{
			return find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) && !find_texture(asset, TEXTURE_SLOT_ALPHA_MAP) && get_layer_count(asset) == 1
				&& !(get_techset_flags(asset) & TECHSET_FLAG_TWO_SIDED) && !has_swapped_color_and_normal(asset);
		}

		bool is_cut_in_picture(const Material* asset) // the others cut their shadow only (PS of techsets 506c33d4c073d7a7, 3a6f51143bec889a, 1d0b87f90a92be19)
		{
			return is_backlit_cutout(asset) && (find_texture(asset, TEXTURE_SLOT_TINT_MASK) || find_texture(asset, TEXTURE_SLOT_ALPHA_MAP));
		}

		std::string add_color_cut_techset(const std::string& donor_name)
		{
			return add_patched_techset(donor_name, "_cut", [](const auto program, const target::MaterialDrawMethod& method)
			{
				const auto registers = get_layer_registers(method);
				return registers.empty() ? std::nullopt : shader_patch::cut_out(program, registers[0]);
			});
		}

		bool has_detail_normal(const Material* asset)
		{
			const auto* map = find_texture(asset, TEXTURE_SLOT_DETAIL_MAP);
			const auto scale = find_constant_value<std::array<float, 2>>(asset, read_material_instance(asset), "detailScale");
			const auto is_flat = map && map->image && (map->image->name.value & 0x7FFFFFFFFFFFFFFFull) == 0x0C3C2DCAA1919434ull; // $identitynormalmap
			return map && map->image && !is_flat && scale && (*scale)[0] != 0.0f;
		}

		std::optional<float> read_velveteen(const Material* asset) // the same sheen in both games (PS of techset 0f07430bd4666b50 and of mc/cloth)
		{
			const auto factor = find_texture(asset, TEXTURE_SLOT_VELVETEEN_MASK) ? find_constant_value<float>(asset, read_material_instance(asset), "velveteenFactor") : std::nullopt;
			return factor && *factor > 0.0f ? factor : std::nullopt;
		}

		std::string get_opaque_donor_techset(const std::string_view kind, const Material* asset)
		{
			const auto flags = get_techset_flags(asset);
			const auto wind = has_wind(kind, asset);
			const auto has_detail = find_texture(asset, TEXTURE_SLOT_DETAIL_MAP) != nullptr;
			const auto backlit = is_backlit(asset) && !is_solid_tile(asset);
			std::vector<std::string> bases;
			if (is_reveal_mix(asset))
			{
				if (kind == "mc/")
				{
					load_donor_zones({"mp_shrine"});
				}

				bases = {"lit_micro_tile_mix_reveal", "lit_micro_tile_blend"};
			}
			else if ((flags & TECHSET_FLAG_ALPHA_TEST) && !(flags & TECHSET_FLAG_OPAQUE_DEPTH) && !terrain_layers.contains(asset) && find_texture(asset, TEXTURE_SLOT_COLOR_MAP))
			{
				if (!wind && !backlit && !has_swapped_color_and_normal(asset) && get_layer_count(asset) == 2)
				{
					bases.emplace_back("lit_micro_tile_mix_alphatest");
				}

				if (backlit && !wind)
				{
					bases = get_backlit_bases(kind, asset);
				}
				else if (backlit)
				{
					bases.emplace_back("fxanim_backlit_alphatest");
					if (kind == "mcs/" && !donors.contains(std::string("mcs/fxanim_backlit_alphatest") + get_techset_hash(kind)))
					{
						load_donor_zones({"mp_ruins"});
					}
				}

				if (wind)
				{
					bases.emplace_back("fxanim_vegetation");
				}
				else if (!backlit && is_cut_by_reveal(asset))
				{
					bases.emplace_back("lit_alphatest_reveal");
				}
				else if (!backlit && has_detail_normal(asset))
				{
					load_donor_zones({kind == "wc/" ? "mp_crucible" : kind == "mc/" ? "mp_sector" : "mp_shrine"});
					bases.emplace_back("lit_detail_alphatest");
				}

				bases.emplace_back("lit_alphatest");
			}
			else if (const auto layers = has_swapped_color_and_normal(asset) ? 1u : get_layer_count(asset); layers > 1)
			{
				if (layers == 3)
				{
					if (kind == "wc/")
					{
						add_world_triple_techset();
					}

					bases.emplace_back("lit_micro_tile_triple_mix");
				}

				if (backlit)
				{
					std::ranges::copy(get_backlit_bases(kind, asset), std::back_inserter(bases));
				}

				bases.emplace_back("lit_micro_tile_blend");
			}
			else if (is_tiled(asset) && !wind && !backlit)
			{
				if (const auto has_specular = find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) != nullptr; kind == "mc/" && has_specular)
				{
					load_donor_zones({"mp_ruins"});
				}
				else if (kind != "mc/")
				{
					load_donor_zones({kind == "wc/" || has_specular ? "mp_crucible" : "mp_freerun_03"});
				}

				const auto has_grime_specular = kind == "mc/" || find_texture(asset, TEXTURE_SLOT_BREAK_UP_MAP) || !find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP);
				bases = has_grime_specular ? std::vector<std::string>{"lit_micro_tile_grime_mix"} : std::vector<std::string>{"lit_micro_tiled", "lit_micro_tile_grime_mix"};
			}
			else if (kind == "mc/" && !wind && !backlit && read_velveteen(asset))
			{
				bases = {"cloth"};
			}
			else if (wind)
			{
				bases = {"fxanim_lit"};
			}
			else
			{
				if (backlit)
				{
					bases = get_backlit_bases(kind, asset);
				}

				if (kind == "mc/" && is_weapon(asset))
				{
					bases.emplace_back("lit_weapon");
				}

				if (kind == "mc/" && has_detail_normals(asset))
				{
					bases.emplace_back(multi_detail_base);
				}

				if (has_detail)
				{
					bases.emplace_back("lit_detail");
				}
			}

			bases.emplace_back("lit");
			if (has_canopy_scatter(asset) && get_layer_count(asset) == 1)
			{
				bases.insert(bases.begin(), wind ? "fxanim_vegetation" : "vegetation");
			}

			for (const auto& base : bases)
			{
				if (auto name = find_donor_techset(kind, base, asset, is_two_sided(asset)); !name.empty())
				{
					name = add_missing_maps(name, asset);
					if (name.contains("/lit_") && name.contains("backlit") && is_cut_in_picture(asset))
					{
						name = add_color_cut_techset(name);
					}

					if (name.contains("grime_mix") && has_under_color(asset))
					{
						return add_under_color_techset(name, asset);
					}

					if (name.contains("micro_tile_mix_alphatest") && has_base_alpha(asset)) // the cut too (PS of techset 2558b47c01b83302)
					{
						return add_base_color_techset(name, true, "_basecut");
					}

					if (!name.contains("micro_tile") || !has_base_color(asset))
					{
						return name;
					}

					return name.contains("grime_mix") ? add_soft_light_techset(name) : add_base_color_techset(name);
				}
			}

			return {};
		}

		bool is_normal_only_decal(const Material* asset)
		{
			const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			const auto* normal = find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			const auto same_map = color && normal && xhash_name(color->image->name) == xhash_name(normal->image->name);
			return same_map || writes_only_normals(resolve_techset(asset));
		}

		std::string add_siege_decal_techset(const std::string& model_name) // BO3 has the decals that change the normal only for models without a siege animation
		{
			const std::string siege_name = "mcs/lit_decal#3713e906";
			const auto name = "mcs" + model_name.substr(model_name.find('/'), model_name.find('#') - model_name.find('/')) + "#3713e906";
			const auto model = stock_techsets.find(model_name);
			const auto siege = stock_techsets.find(siege_name);
			if (donors.contains(name) || model == stock_techsets.end() || siege == stock_techsets.end() || !donors.contains(model_name) || !donors.contains(siege_name))
			{
				return donors.contains(name) ? name : std::string{};
			}

			static utils::memory::allocator allocator;
			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *model->second;
			techset->name = allocator.duplicate_string(name);
			for (auto k = 0u; k < std::size(techset->techniques); k++)
			{
				if (!techset->techniques[k])
				{
					continue;
				}

				const auto* siege_technique = siege->second->techniques[k];
				auto* technique = allocator.allocate<target::MaterialTechnique>();
				*technique = *techset->techniques[k];
				const std::string model_technique = technique->name;
				technique->name = allocator.duplicate_string(name + model_technique.substr(model_technique.find('.')));
				techset->techniques[k] = technique;
				for (auto i = 0u; i < std::size(technique->drawMethods); i++)
				{
					auto& method = technique->drawMethods[i];
					if (!method.vertexShader)
					{
						continue;
					}

					const auto get_program = [](const target::MaterialVertexShader* shader)
					{
						return std::span(reinterpret_cast<const std::uint8_t*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize);
					};
					const auto* siege_method = siege_technique ? &siege_technique->drawMethods[i] : nullptr;
					if (!siege_method || !siege_method->vertexShader || !shader_patch::has_same_outputs(get_program(method.vertexShader), get_program(siege_method->vertexShader)))
					{
						ZONETOOL_WARNING("techset \"%s\": technique %u has no vertex shader for siege models", name.data(), k);
						return {};
					}

					method.vertexShader = siege_method->vertexShader;
					method.vertexDecl = siege_method->vertexDecl;
					method.materialType = siege_method->materialType;
				}
			}

			auto* material = allocator.allocate<target::Material>();
			*material = *donors.at(siege_name);
			const auto* model_material = donors.at(model_name);
			material->textureCount = model_material->textureCount;
			material->textureTable = model_material->textureTable;
			material->samplerCount = model_material->samplerCount;
			material->samplerTable = model_material->samplerTable;
			for (auto k = 0u; k < std::size(material->constantBufferInfo.constantBuffers); k++)
			{
				std::ranges::copy(model_material->constantBufferInfo.constantBuffers[k].psStatic, material->constantBufferInfo.constantBuffers[k].psStatic);
			}

			donors.emplace(name, material);
			stock_techsets.emplace(name, techset);
			map_techsets.emplace(name, techset);
			return name;
		}

		std::string find_normal_decal_techset(const std::string_view kind, const Material* asset)
		{
			if (kind == "mcs/")
			{
				const auto name = find_normal_decal_techset("mc/", asset);
				return name.empty() ? name : add_siege_decal_techset(name);
			}

			const auto hash = get_techset_hash(kind);
			const auto* base = find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) ? "lit_decal_normal_gloss_reveal" : find_texture(asset, TEXTURE_SLOT_AO_MAP) ? "lit_decal_normal_ao" : "lit_decal_normal";
			if ((kind == "mc/" || kind == "vd/") && !donors.contains(std::string(kind) + base + hash))
			{
				load_donor_zones({kind == "mc/" ? "mp_waterpark" : "mp_miniature"});
			}

			for (const std::string name : {base, "lit_decal_normal"})
			{
				if (const auto techset = std::string(kind) + name + hash; donors.contains(techset))
				{
					return techset;
				}
			}

			return {};
		}

		constexpr std::string_view layered_glass_techset = "mc/lit_transparent_micro_tile_mix#e6142445";

		bool is_layered_glass(const std::string_view kind, const Material* asset) // clean and dirty glass (PS of techset 49f9091035c3d0e1)
		{
			if (kind != "mc/" || has_swapped_color_and_normal(asset) || get_layer_count(asset) != 2 || has_base_color(asset))
			{
				return false;
			}

			load_donor_zones({"mp_sector"});
			return donors.contains(std::string(layered_glass_techset));
		}

		std::string get_glass_techset(const std::string_view kind, const Material* asset)
		{
			const auto instance = read_material_instance(asset);
			const auto backscatter = find_constant_value<std::array<float, 3>>(asset, instance, "backscatterTint");
			if (backscatter && std::ranges::max(*backscatter) > 0.0f)
			{
				const auto backlit = std::string(kind) + "glass_backlit" + get_techset_hash(kind);
				if (kind == "wc/" && !donors.contains(backlit))
				{
					load_donor_zones({"mp_havoc"});
				}

				if (donors.contains(backlit))
				{
					return backlit;
				}
			}

			const auto add_mirror = [](const std::string& name)
			{
				return add_patched_techset(name, "_glazed", [](const auto program, const auto&) { return shader_patch::glaze(program); });
			};
			if (find_texture(asset, TEXTURE_SLOT_REVEAL_MAP)) // opacity = reveal law by vertex alpha (PS of techset 67db4813ceae9daf)
			{
				load_donor_zones({kind == "wc/" ? "mp_veiled" : "mp_city"});
				if (const auto name = find_donor_techset(kind, "lit_transparent_reveal", asset); !name.empty())
				{
					return add_mirror(name);
				}
			}

			const auto has_mirror = find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) && find_constant_value<std::array<float, 3>>(asset, instance, "specColorTint");
			const auto has_detail = has_detail_normal(asset);
			const auto has_maps = has_mirror || has_detail || has_occlusion(asset); // that BO3 glass has no slot for
			if (const auto mirror = has_maps ? find_donor_techset(kind, has_detail ? "lit_detail_transparent" : "lit_transparent", asset) : ""; !mirror.empty() && (mirror.contains("_advanced") || !has_mirror))
			{
				return add_mirror(mirror);
			}

			return std::string(kind) + "glass" + get_techset_hash(kind);
		}

		std::string add_glow_tint_techset(const std::string& donor_name)
		{
			return add_patched_techset(donor_name, "_tinted", [](const auto program, const auto&)
			{
				const auto cbuffers = get_constant_buffers(program.data(), program.size());
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto* tint = globals ? globals->find("specColorTint") : nullptr;
				return tint ? shader_patch::tint_glow(program, tint->offset) : std::nullopt;
			});
		}

		std::string find_detail_decal_techset(const std::string_view kind, const std::string& base, const Material* asset) // with the same maps
		{
			const auto has_detail = base.starts_with("lit_decal") && has_detail_normal(asset);
			if (has_detail)
			{
				load_donor_zones({"mp_city", "mp_crucible", "mp_waterpark"});
			}

			const auto name = find_donor_techset(kind, base, asset);
			const auto detailed = name.empty() ? name : std::string(kind) + "lit_detail_decal" + name.substr(kind.size() + std::string_view("lit_decal").size());
			return has_detail && donors.contains(detailed) ? detailed : name;
		}

		std::string get_decal_techset(const std::string_view kind, const std::string& base, const Material* asset)
		{
			const auto name = find_detail_decal_techset(kind, find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) ? base + "_reveal" : base, asset);
			if (name.empty() || !find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) || !fades_reveal_decal(resolve_techset(asset)))
			{
				return name;
			}

			return add_patched_techset(name, "_faded", [](const auto program, const target::MaterialDrawMethod& method)
			{
				const auto registers = get_layer_registers(method);
				return registers.empty() ? std::nullopt : shader_patch::fade_decal(program, registers[0]);
			});
		}

		std::string get_layered_decal_techset(const std::string_view kind, const Material* asset)
		{
			if (kind != "mc/" || has_swapped_color_and_normal(asset) || get_layer_count(asset) == 1)
			{
				return {};
			}

			if (!find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) || has_reveal_weight(asset))
			{
				const auto name = find_donor_techset(kind, "lit_decal_micro_tile_mix", asset);
				return !name.empty() && has_base_color(asset) ? add_base_color_techset(name, true) : name;
			}

			load_donor_zones({"mp_city"});
			return find_donor_techset(kind, "lit_decal_micro_tile_mix_reveal", asset);
		}

		bool has_moving_glow(const Material* asset)
		{
			const auto instance = read_material_instance(asset);
			const auto differs = [&](const std::string_view name, const float neutral)
			{
				const auto value = find_constant_value<std::array<float, 2>>(asset, instance, name);
				const auto is_unread = value && neutral != 0.0f && (*value)[0] == 0.0f && (*value)[1] == 0.0f;
				return value && !is_unread && ((*value)[0] != neutral || (*value)[1] != neutral);
			};
			const auto flips = find_constant_value<float>(asset, instance, "uvMotionToggle1").value_or(0.0f) > 0.5f
				&& find_constant_value<float>(asset, instance, "rowCount").value_or(1.0f) * find_constant_value<float>(asset, instance, "columnCount").value_or(1.0f) > 1.0f;
			return flips || differs("flickerRange", 1.0f) || differs("scrollUVs", 0.0f) || differs("rotateUVs", 0.0f) || differs("scaleUVs", 1.0f) || differs("offsetUVs", 0.0f) || differs("zoomUVs", 1.0f);
		}

		std::string find_glow_techset(const std::string_view kind, const std::string& surface, const Material* asset) // the scroll techsets have the uv motion, the flicker and the layers of T9
		{
			const std::string base = "lit_emissive";
			const auto still = find_donor_techset(kind, base + surface, asset);
			const auto layer_count = find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP1) ? 1 + (find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP0) != nullptr) + (find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP3) != nullptr) : 1;
			if (still.empty() || (layer_count == 1 && !has_moving_glow(asset)))
			{
				return still;
			}

			if (layer_count == 3 && kind == "mc/")
			{
				load_donor_zones({"mp_city"});
			}

			const auto has_specular = find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) != nullptr;
			if (layer_count == 1 && kind == "mc/" && !surface.empty() && !has_specular && still.contains("_advanced"))
			{
				load_donor_zones({"mp_sector"}); // has the gloss and occlusion maps without the specular map
			}

			const auto layers = layer_count > 1 ? std::format("_{}layer", layer_count) : "";
			const auto moving = find_donor_techset(kind, base + "_scroll" + layers + surface, asset);
			const auto get_maps = [&](const std::string& name, const std::string& start) { return name.substr(start.size()); };
			const auto same_maps = (moving.contains("_plus") && !has_specular) || (!moving.empty() && get_maps(moving, std::string(kind) + base + "_scroll" + layers + surface) == get_maps(still, std::string(kind) + base + surface));
			if (!same_maps)
			{
				ZONETOOL_WARNING("Material \"%s\": its glow stands still, BO3 has no techset with its maps (%s, %s)", xhash_name(asset->name).data(), still.data(), moving.empty() ? "none" : moving.data());
			}

			return same_maps ? moving : still;
		}

		std::string get_emissive_techset(const std::string_view kind, const Material* asset)
		{
			auto name = find_glow_techset(kind, "", asset);
			const auto is_cut = (get_techset_flags(asset) & TECHSET_FLAG_ALPHA_TEST) && find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			const auto cutout = is_cut && !name.empty() ? find_donor_techset(kind, "lit_alphatest", asset) : "";
			if (cutout.empty())
			{
				return name;
			}

			name = add_patched_techset(name, "_alphatest", [](const auto program, const target::MaterialDrawMethod& method)
			{
				const auto registers = get_layer_registers(method);
				return registers.empty() ? std::nullopt : shader_patch::cut_out(program, registers[0]);
			});
			if (!name.contains("_alphatest"))
			{
				return name;
			}

			const auto draws_pixels = [](const target::MaterialTechnique* technique)
			{
				return technique && std::ranges::any_of(technique->drawMethods, [](const auto& method) { return method.pixelShader != nullptr; });
			};
			static utils::memory::allocator allocator;
			auto* techset = allocator.allocate<target::MaterialTechniqueSet>();
			*techset = *stock_techsets.at(name);
			for (auto i = 0u; i < std::size(techset->techniques); i++) // depth and shadow
			{
				auto* technique = stock_techsets.at(cutout)->techniques[i];
				if (techset->techniques[i] && !draws_pixels(techset->techniques[i]) && draws_pixels(technique))
				{
					techset->techniques[i] = technique;
				}
			}

			stock_techsets[name] = techset;
			map_techsets[name] = techset;
			return name;
		}

		std::string get_donor_techset(const std::string_view kind, const Material* asset, const world_list list) // TODO: stock BO3 techsets, convert natively
		{
			load_donors();
			if (kind == "mc/" && is_reticle(asset))
			{
				return std::string(reticle_techset);
			}

			if (kind == "mc/" && is_lens_distortion(asset))
			{
				return std::string(aimed_lens_techset);
			}

			if (kind == "mc/" && list == world_list::trans && is_glow_card(asset))
			{
				return std::string(glow_card_techset);
			}

			switch (list)
			{
			case world_list::decal:
				if (kind == "mcs/")
				{
					load_donor_zones({"mp_freerun_03", "mp_western"});
				}

				if (is_normal_only_decal(asset))
				{
					return find_normal_decal_techset(kind, asset);
				}

				if (has_wind(kind, asset))
				{
					if (auto name = get_decal_techset(kind, "fxanim_decal", asset); !name.empty())
					{
						return name;
					}
				}

				if (auto name = get_layered_decal_techset(kind, asset); !name.empty())
				{
					return name;
				}

				return get_decal_techset(kind, "lit_decal", asset);
			case world_list::forward:
				if (kind == "mcs/" && find_donor_techset(kind, "lit_emissive", asset).empty())
				{
					load_donor_zones({"mp_waterpark"});
				}

				return get_emissive_techset(kind, asset);
			case world_list::water:
				return get_water_techset(kind, asset);
			case world_list::trans:
				if (is_layered_glass(kind, asset))
				{
					return std::string(layered_glass_techset);
				}

				if (find_texture(asset, TEXTURE_SLOT_FLOW_MAP)) // clear streams, the same shader in both games
				{
					if (kind == "wc/")
					{
						load_donor_zones({"mp_miniature"});
					}

					if (auto name = std::string(kind) + "lit_transparent_water_flow" + get_techset_hash(kind); donors.contains(name))
					{
						return name;
					}
				}

				if (auto name = has_emissive_map(asset) && find_texture(asset, TEXTURE_SLOT_COLOR_MAP) ? find_glow_techset(kind, "_transparent", asset) : std::string{}; !name.empty())
				{
					return name;
				}

				return get_glass_techset(kind, asset);
			default:
				return get_opaque_donor_techset(kind, asset);
			}
		}

		std::optional<std::array<float, 2>> read_roughness_range(const Material* asset, const std::optional<material_instance>& instance, const std::string_view name)
		{
			auto range = find_constant_value<std::array<float, 2>>(asset, instance, name);
			if (range)
			{
				(*range)[0] = std::max((*range)[0], 0.001f);
				(*range)[1] = std::max((*range)[1], (*range)[0] + 0.001f); // the T9 shader has no inverted range
			}

			return range;
		}

		float get_mapless_roughness(const Material* asset, const std::optional<material_instance>& instance, const std::array<float, 2>& range) // T9 spreads the normal variance over the range
		{
			const auto* normal = find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			if (!normal || has_swapped_color_and_normal(asset))
			{
				return range[0];
			}

			const auto height = find_constant_value<float>(asset, instance, "baseNormalHeight").value_or(1.0f);
			const auto variance = std::min(image::get_normal_variance(normal->image) * height * height, 1.0f);
			const auto widened = 1.0f + variance;
			const auto spread = std::pow((widened * widened * widened - widened) / (6.0f * widened * widened - 2.0f), 0.25f);
			const auto roughness = std::lerp(range[0], range[1], std::min(spread, 1.0f));
			const auto without_target_variance = std::pow(std::max(std::pow(roughness, 4.0f) - 2.0f * variance, 0.0f), 0.25f); // roughness^4 = 2 x 2^-gloss
			return std::clamp(without_target_variance, range[0], range[1]);
		}

		std::optional<std::array<float, 2>> get_gloss_range(const Material* asset, const std::optional<material_instance>& instance, const gloss_layer& layer, const target::Material* donor)
		{
			const auto roughness = read_roughness_range(asset, instance, layer.range);
			if (!roughness)
			{
				return {};
			}

			const auto* map = find_texture(asset, layer.slot);
			if (!map)
			{
				const auto gloss = image::roughness_to_gloss(layer.slot == TEXTURE_SLOT_ROUGHNESS ? get_mapless_roughness(asset, instance, *roughness) : (*roughness)[0]);
				return std::array<float, 2>{gloss, gloss};
			}

			const auto donor_reads_map = std::any_of(donor->textureTable, donor->textureTable + donor->textureCount,
				[&](const target::MaterialTextureDef& texture) { return texture.nameHash == layer.target_slot; });
			if (!donor_reads_map)
			{
				const auto average = image::get_average_value(map->image).value_or(0.5f);
				const auto gloss = image::roughness_to_gloss((*roughness)[0] + average * ((*roughness)[1] - (*roughness)[0]));
				return std::array<float, 2>{gloss, gloss};
			}

			return std::array<float, 2>{image::roughness_to_gloss((*roughness)[1]), image::roughness_to_gloss((*roughness)[0])};
		}

		std::optional<float> get_normal_roughening(const Material* asset) // T9 adds the normal variance before the roughness range, BO3 after it
		{
			const auto instance = read_material_instance(asset);
			const auto range = read_roughness_range(asset, instance, "perceptualRoughnessRange");
			const auto* map = find_texture(asset, TEXTURE_SLOT_ROUGHNESS);
			const auto* normal = find_texture(asset, TEXTURE_SLOT_NORMAL_MAP);
			if (!range || !map || !normal || has_swapped_color_and_normal(asset))
			{
				return {};
			}

			const auto average = image::get_average_value(map->image).value_or(0.5f);
			const auto plain = std::lerp((*range)[0], (*range)[1], average);
			if (plain > 0.5f)
			{
				return {};
			}

			const auto height = find_constant_value<float>(asset, instance, "baseNormalHeight").value_or(1.0f);
			auto variance = image::get_normal_variance(normal->image) * height * height;
			const auto* first_layer = find_texture(asset, TEXTURE_SLOT_DETAIL_MAP1);
			if (const auto* detail = first_layer ? first_layer : find_texture(asset, TEXTURE_SLOT_DETAIL_MAP))
			{
				variance += image::get_normal_variance(detail->image) * find_constant_value<float>(asset, instance, first_layer ? "detailScaleHeight1" : "detailScaleHeight").value_or(1.0f);
			}

			const auto widened = std::lerp((*range)[0], (*range)[1], std::min(std::pow(std::pow(average, 4.0f) + variance, 0.25f), 1.0f));
			const auto added = 2.0f * variance; // roughness^4 = 2 x 2^-gloss
			const auto source = std::pow(widened, 4.0f);
			const auto base = std::pow(plain, 4.0f);
			if (std::pow((base + added) / source, 0.25f) < 1.25f)
			{
				return {};
			}

			return std::round(std::sqrt(std::clamp((source - base) / added, 0.0f, 1.0f)) * 16.0f) / 16.0f; // few variants of a shared detail map
		}

		std::vector<float> get_neutral_constant(const std::string_view name, const std::size_t count)
		{
			for (const std::string_view prefix : {"colorTint", "specColorTint", "detailScale", "baseNormalHeight", "mixScale", "backsideGlossScale", "revealTiling", "weather", "breakUpMapTile", "normalTiling"})
			{
				if (name.starts_with(prefix))
				{
					return std::vector(count, 1.0f);
				}
			}

			for (const std::string_view prefix : {"rotateUVs", "useUVOffsets", "treeCanopyScatterColor", "useFoam", "noiseParams", "vertexColorScale", "skyBoxCenter", "normalScrolling", "scaleReveal", "layerDepth"})
			{
				if (name.starts_with(prefix))
				{
					return std::vector(count, 0.0f);
				}
			}

			if (name == "normalHeights") // of two samples of one map that scroll over each other
			{
				return {1.0f, 0.0f};
			}

			return {};
		}

		std::optional<float> get_backside_gloss_scale(const Material* asset, const std::optional<material_instance>& instance) // T9: 1 - scale x (1 - roughness)
		{
			const auto scale = find_constant_value<float>(asset, instance, "backsidePerceptualRoughnessScale");
			const auto range = read_roughness_range(asset, instance, "perceptualRoughnessRange");
			if (!scale || !range)
			{
				return {};
			}

			const auto* map = find_texture(asset, TEXTURE_SLOT_ROUGHNESS);
			const auto front = map ? std::lerp((*range)[0], (*range)[1], image::get_average_value(map->image).value_or(0.5f)) : get_mapless_roughness(asset, instance, *range);
			const auto gloss = image::roughness_to_gloss(front);
			return gloss > 0.0f ? std::clamp(image::roughness_to_gloss(1.0f - *scale * (1.0f - front)) / gloss, 0.0f, 1.0f) : 1.0f;
		}

		const MaterialTextureDef* find_color_texture(const Material* asset);
		const MaterialTextureDef* find_opacity_texture(const Material* asset);

		std::optional<image::leaf_scatter> convert_scatter_maps(const Material* asset)
		{
			const auto* color = find_color_texture(asset);
			const auto* alpha = find_opacity_texture(asset);
			const auto* thickness = find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP);
			thickness = thickness ? thickness : find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP_THICK); // PS of techset 5ab18c83de065fa8
			const auto tint = read_color_tint(asset).value_or(color_tint{{1.0f, 1.0f, 1.0f}, nullptr, false});
			return color ? image::convert_leaf_scatter(color->image, tint.value, tint.mask, alpha ? alpha->image : nullptr, tint.alpha_mask, thickness ? thickness->image : nullptr)
				: std::nullopt;
		}

		std::vector<float> convert_scatter_color(const Material* asset, const std::array<float, 3>& scatter) // T9: sqrt(albedo) x color, BO3: albedo x color
		{
			const auto maps = convert_scatter_maps(asset);
			std::vector values(scatter.begin(), scatter.end());
			for (auto c = 0u; c < values.size(); c++)
			{
				values[c] *= (maps ? maps->scale[c] : 1.0f) * get_look().leaf_light;
			}

			return values;
		}

		std::vector<float> convert_flow_constant(const Material* asset, const std::optional<material_instance>& instance, const std::string_view name) // TODO: one direction for the whole flow map
		{
			const auto* map = find_texture(asset, TEXTURE_SLOT_FLOW_MAP);
			const auto params = map ? find_constant_value<std::array<float, 4>>(asset, instance, "flowParams") : std::nullopt;
			const auto tiling = params ? find_constant_value<std::array<float, 2>>(asset, instance, "normalTileScale") : std::nullopt;
			const auto flow = tiling ? image::get_average_flow(map->image) : std::nullopt;
			if (!flow)
			{
				return {};
			}

			if (name == "normalTiling")
			{
				return {(*tiling)[0], (*tiling)[1]};
			}

			if (name == "normalScrolling")
			{
				return {(*flow)[0] * (*params)[1], (*flow)[1] * (*params)[1], 0.0f, 0.0f};
			}

			const auto adjust = find_constant_value<std::array<float, 3>>(asset, instance, "normalAdjustAndPerceptualRoughness").value_or(std::array{1.0f, 1.0f, 1.0f});
			const auto scale = find_constant_value<std::uint32_t>(asset, instance, "scaleNormalsWithFlow").value_or(0)
				? find_constant_value<std::array<float, 2>>(asset, instance, "normalsFlowScaleMin").value_or(std::array{1.0f, 0.0f}) : std::array{1.0f, 0.0f};
			const auto height = std::hypot(adjust[0], adjust[1]) * std::numbers::sqrt2_v<float> * 0.5f;
			return {height * (scale[0] + scale[1] * std::hypot((*flow)[0], (*flow)[1])), 0.0f};
		}

		std::vector<float> convert_reticle_color(const Material* asset, const std::optional<material_instance>& instance, const std::string& name) // T9 squares and saturates it (PS of techset 4b9a760f47836d0b)
		{
			const auto color = find_constant_value<std::array<float, 3>>(asset, instance, name);
			if (!color)
			{
				return {};
			}

			const auto multiplier = find_constant_value<float>(asset, instance, name + "_Multiplier").value_or(1.0f);
			std::vector<float> converted(color->begin(), color->end());
			std::ranges::transform(converted, converted.begin(), [multiplier](const float value) { return std::min(value * multiplier * value * multiplier, 1.0f); });
			return converted;
		}

		std::vector<float> convert_foam_movement(const Material* asset, const std::optional<material_instance>& instance, const std::string_view name) // VS of techset 7ed031da4288588d; dump_foam turns the picture
		{
			const auto scale = find_constant_value<std::array<float, 4>>(asset, instance, "foamMaskScale", shader_stage::vertex);
			const auto speed = find_constant_value<std::array<float, 4>>(asset, instance, "foamMaskScrollSpeed", shader_stage::vertex);
			if (!scale || !speed)
			{
				return {};
			}

			const auto first = name.ends_with("23") ? 2u : 0u;
			std::vector<float> values;
			for (auto i = first; i < first + 2; i++)
			{
				const auto turn = find_constant_value<std::array<float, 4>>(asset, instance, std::format("foamMaskRotate{}", i), shader_stage::vertex).value_or(std::array{1.0f, 0.0f, 0.0f, 1.0f});
				const auto step = -(*scale)[i] * (*speed)[i];
				const auto is_scroll = name.starts_with("foamMaskScroll");
				values.push_back(is_scroll ? step * turn[0] : (*scale)[i]);
				values.push_back(is_scroll ? step * turn[1] : (*scale)[i]);
			}

			return values;
		}

		std::vector<float> convert_constant(const Material* asset, const std::optional<material_instance>& instance, const dxil::cbuffer_field& field,
			const bool layered, const target::Material* donor, const shader_stage stage)
		{
			if (field.name == "glossRange2" && is_tiled(asset)) // of the grime
			{
				const auto grime = terrain::find_grime_layer();
				return grime ? std::vector{image::roughness_to_gloss(grime->consts->weatherRoughnessRange[1]), image::roughness_to_gloss(grime->consts->weatherRoughnessRange[0])} : std::vector{0.0f, 0.0f};
			}

			for (const auto& layer : gloss_layers)
			{
				if (field.name == layer.target_range)
				{
					if (const auto gloss = find_constant_value<std::array<float, 2>>(asset, instance, field.name)) // T8 has the gloss of BO3
					{
						return {gloss->begin(), gloss->end()};
					}

					const auto range = get_gloss_range(asset, instance, layer, donor);
					return range ? std::vector(range->begin(), range->end()) : std::vector<float>{};
				}
			}

			if (field.name == "baseNormalHeight" && is_tiled(asset)) // BO3 has no mask for the normal map under the tile
			{
				const auto height = find_constant_value<float>(asset, instance, field.name).value_or(1.0f);
				return {height * (1.0f - find_constant_value<float>(asset, instance, "normalHeightMask1").value_or(0.0f))};
			}

			if (field.name == "mixScale" && layered && has_reveal_weight(asset))
			{
				const auto scale = find_constant_value<std::array<float, 2>>(asset, instance, "revealScale").value_or(std::array{1.0f, 1.0f});
				return {scale.begin(), scale.end()};
			}

			if (field.name == "normalTiling" || field.name == "normalScrolling" || field.name == "normalHeights")
			{
				if (auto values = convert_flow_constant(asset, instance, field.name); !values.empty())
				{
					return values;
				}
			}

			if (field.name == "foamMaskScroll01" || field.name == "foamMaskScroll23" || field.name == "foamMaskScale01" || field.name == "foamMaskScale23")
			{
				return convert_foam_movement(asset, instance, field.name);
			}

			if (field.name == "normalMapScale")
			{
				const auto scale = find_constant_value<std::array<float, 2>>(asset, instance, "normalTileScale");
				return scale ? std::vector(scale->begin(), scale->end()) : std::vector<float>{};
			}

			if (field.name == "normalAdjustAndGloss")
			{
				const auto adjust = find_constant_value<std::array<float, 3>>(asset, instance, "normalAdjustAndPerceptualRoughness");
				return adjust ? std::vector{(*adjust)[0], (*adjust)[1], image::roughness_to_gloss((*adjust)[2]) / 17.0f} : std::vector<float>{};
			}

			if (field.name == "Reticle_Color" || field.name == "Glow_Color")
			{
				return convert_reticle_color(asset, instance, field.name);
			}

			if (field.name == "Color_Map_Noise") // BO3 darkens with it, T9 brightens
			{
				return {0.0f};
			}

			if (const auto falloff = field.name == "Glow_Falloff" ? find_constant_value<float>(asset, instance, field.name) : std::nullopt)
			{
				return {*falloff * 2.0f};
			}

			if (const auto velveteen = field.name == "waterRefractionAmount" ? read_velveteen(asset) : std::nullopt) // mc/cloth has the factor there
			{
				return {*velveteen};
			}

			if (field.name == "backsideGlossScale")
			{
				return {get_backside_gloss_scale(asset, instance).value_or(1.0f)};
			}

			if (const auto scatter = field.name == "treeCanopyScatterColor" ? find_constant_value<std::array<float, 3>>(asset, instance, field.name) : std::nullopt)
			{
				return convert_scatter_color(asset, *scatter);
			}

			auto values = get_neutral_constant(field.name, field.size / sizeof(float));
			if (!layered && field.name.starts_with("colorTint")) // dump_tinted bakes the tint of a single layer
			{
				return values;
			}

			const auto data = find_constant(asset, instance, get_tile_constant(asset, field.name), stage);
			if (!data.empty())
			{
				values.resize(field.size / sizeof(float));
				std::memcpy(values.data(), data.data(), std::min<std::size_t>(data.size(), field.size));
			}

			if (field.name == "hdrScale" && !values.empty() && find_constant_value<std::uint32_t>(asset, instance, "relativeHDR").value_or(0))
			{
				values[0] /= image::get_exposure_ratio();
			}

			return values;
		}

		template <typename Shader>
		const dxil::cbuffer* find_target_globals(const target::MaterialTechniqueSet* techset, const std::size_t technique_index, Shader* target::MaterialDrawMethod::* shader_type)
		{
			const auto* technique = techset ? techset->techniques[technique_index] : nullptr;
			for (auto i = 0u; technique && i < std::size(technique->drawMethods); i++)
			{
				const auto* shader = technique->drawMethods[i].*shader_type;
				if (shader && shader->prog.loadDef.program)
				{
					return dxil::find_cbuffer(get_constant_buffers(shader->prog.loadDef.program, shader->prog.loadDef.programSize), "$Globals");
				}
			}

			return nullptr;
		}

		std::optional<float> find_target_constant(const target::Material* material, const std::string& techset_name, const std::string_view name)
		{
			const auto found = stock_techsets.find(techset_name);
			for (auto k = 0u; found != stock_techsets.end() && k < std::size(material->constantBufferInfo.constantBuffers); k++)
			{
				const auto* globals = find_target_globals(found->second, k, &target::MaterialDrawMethod::pixelShader);
				for (const auto* slot : material->constantBufferInfo.constantBuffers[k].psStatic)
				{
					if (slot && slot->data.loadDef.initData)
					{
						if (const auto value = read_constant<float>({slot->data.loadDef.initData, slot->data.loadDef.initDataSize}, globals, name))
						{
							return value;
						}
					}
				}
			}

			return {};
		}

		const Material* find_first_material(const XModel* model)
		{
			if (model && !model->numLods)
			{
				model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name)));
			}

			if (!model || !model->numLods || !model->lodMaterials || !model->lodMaterials[0].count || !model->lodMaterials[0].materials)
			{
				return nullptr;
			}

			const auto* material = model->lodMaterials[0].materials[0];
			if (!material || material->techniqueSet || material->textureCount)
			{
				return material;
			}

			const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, xhash_name(material->name)));
			return loaded ? loaded : material;
		}

		using constant_reader = std::function<std::vector<float>(const dxil::cbuffer_field& field, shader_stage stage)>;

		std::string describe_floats(const std::span<const target::byte> data)
		{
			std::string text;
			for (auto i = 0ull; i + sizeof(float) <= std::min<std::size_t>(data.size(), sizeof(float[4])); i += sizeof(float))
			{
				float value;
				std::memcpy(&value, data.data() + i, sizeof(value));
				text += std::format(" {}", value);
			}

			return text;
		}

		void write_constants(const std::string& techset_name, target::Material* converted, const constant_reader& read, utils::memory::allocator& allocator)
		{
			const auto found = stock_techsets.find(techset_name);
			if (found == stock_techsets.end())
			{
				return;
			}

			const auto convert_buffers = [&](auto& slots, const dxil::cbuffer* globals, const shader_stage stage)
			{
				for (auto& slot : slots)
				{
					if (!globals || !slot || !slot->data.loadDef.initData || slot->data.loadDef.initDataSize != globals->size)
					{
						continue;
					}

					const auto& source = slot->data.loadDef;
					auto* buffer = allocator.allocate<target::MaterialStaticConstantBuffer>();
					*buffer = *slot;
					buffer->data.loadDef.initData = allocator.allocate_array<target::byte>(source.initDataSize);
					std::memcpy(buffer->data.loadDef.initData, source.initData, source.initDataSize);
					for (const auto& field : globals->fields)
					{
						const auto values = read(field, stage);
						const std::span kept(source.initData + std::min<std::size_t>(field.offset, source.initDataSize), field.offset + field.size <= source.initDataSize ? field.size : 0u);
						if (values.empty() && std::ranges::any_of(kept, [](const target::byte value) { return value != 0; }))
						{
							add_mismatch(std::format("{}: constant {} keeps the stock value{}", techset_name, field.name, describe_floats(kept)));
						}

						if (!values.empty() && field.offset + field.size <= source.initDataSize)
						{
							std::memcpy(buffer->data.loadDef.initData + field.offset, values.data(), std::min<std::size_t>(field.size, values.size() * sizeof(float)));
						}
					}

					slot = buffer;
				}
			};

			for (auto k = 0u; k < std::size(converted->constantBufferInfo.constantBuffers); k++)
			{
				auto& buffers = converted->constantBufferInfo.constantBuffers[k];
				convert_buffers(buffers.vsStatic, find_target_globals(found->second, k, &target::MaterialDrawMethod::vertexShader), shader_stage::vertex);
				convert_buffers(buffers.psStatic, find_target_globals(found->second, k, &target::MaterialDrawMethod::pixelShader), shader_stage::pixel);
			}
		}

		std::vector<float> get_still_glow(const dxil::cbuffer_field& field)
		{
			const auto count = field.size / sizeof(float);
			for (const std::string_view prefix : {"scaleUVs", "zoomUVs", "flickerRange", "flickerPower", "rowCount", "columnCount", "imageTime"})
			{
				if (field.name.starts_with(prefix))
				{
					return std::vector(count, 1.0f);
				}
			}

			for (const std::string_view prefix : {"scrollUVs", "offsetUVs", "zoomRate", "clampU", "clampV", "flickerSeed", "flickerSpeed", "uvMotionToggle", "emissiveTint2", "emissiveTint3"})
			{
				if (field.name.starts_with(prefix))
				{
					return std::vector(count, 0.0f);
				}
			}

			return {};
		}

		void convert_constants(const Material* asset, const target::Material* donor, const std::string& techset_name, target::Material* converted,
			const effect_sprite* effect, const std::optional<std::array<float, 2>>& turn, utils::memory::allocator& allocator)
		{
			const auto instance = read_material_instance(asset);
			const auto layered = (techset_name.contains("micro_tile") && techset_name != layered_glass_techset) || techset_name.contains("/lit_decal_normal"); // the shader applies the tint
			write_constants(techset_name, converted, [&](const dxil::cbuffer_field& field, const shader_stage stage)
			{
				if (turn && field.name == "uvScroll")
				{
					return std::vector(turn->begin(), turn->end());
				}

				if (effect && techset_name.contains("_tinted") && field.name == "specColorTint") // free in the sprite shaders, read by tint_glow
				{
					return std::vector(effect->glow_tint.begin(), effect->glow_tint.end());
				}

				if (const auto film = !effect && field.name.starts_with("specColorTint") ? read_thin_film(asset) : std::nullopt)
				{
					const auto is_masked = find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) != nullptr;
					auto values = is_masked ? convert_constant(asset, instance, field, layered, donor, stage) : std::vector(3u, 0.04f);
					for (auto i = 0u; i < 3u && i < values.size(); i++)
					{
						values[i] += is_masked ? (*film)[i] : (*film)[i] / film_mask;
					}

					return values;
				}

				if (field.name == "useFoam" && techset_name.contains("/lit_transparent_water_flow"))
				{
					return std::vector{std::bit_cast<float>(find_texture(asset, TEXTURE_SLOT_FOAM_BASE) ? 1u : 0u)};
				}

				if (effect && effect->shape == effect_shape::cloud && field.name == "alphaDissolve")
				{
					return std::vector{effect->alpha_dissolve};
				}

				if (effect && effect->hdr_scale && field.name == "hdrScale")
				{
					return std::vector{*effect->hdr_scale};
				}

				auto values = convert_constant(asset, instance, field, layered, donor, stage);
				return values.empty() && techset_name.contains("/lit_emissive_scroll") ? get_still_glow(field) : values;
			}, allocator);
		}

		image::mix_levels get_reveal_levels(const Material* asset, const std::optional<material_instance>& instance) // full vertex alpha, as on all models that use it
		{
			const auto shown = 0.999f;
			const auto soft_edge = find_constant_value<float>(asset, instance, "alphaRevealSoftEdge").value_or(0.0f);
			const auto ramp = std::clamp(find_constant_value<float>(asset, instance, "alphaRevealRamp").value_or(0.0f), 0.0f, 1.0f);
			const auto low = std::clamp(1.0f - shown - soft_edge * std::pow(shown, ramp), 0.0f, 1.0f);
			const auto high = std::clamp(1.0f - shown + soft_edge * std::pow(1.0f - shown, ramp), 0.0f, 1.0f);
			const auto is_inverted = find_constant_value<std::uint32_t>(asset, instance, "invertRevealMap").value_or(0) != 0;
			return is_inverted ? image::mix_levels{1.0f - high, 1.0f - low, 1.0f, 0.0f} : image::mix_levels{low, high, 0.0f, 1.0f};
		}

		std::optional<std::string> convert_mask(const Material* asset, const std::uint32_t slot)
		{
			for (const auto& layer : gloss_layers)
			{
				if (slot != layer.target_slot)
				{
					continue;
				}

				const auto* map = find_texture(asset, layer.slot);
				const auto range = read_roughness_range(asset, read_material_instance(asset), layer.range);
				return map && range ? image::dump_gloss(map->image, *range) : std::nullopt;
			}

			if (slot != TEXTURE_SLOT_MIX_MAP)
			{
				return {};
			}

			const auto instance = read_material_instance(asset);
			const image::mix_levels no_levels{0.0f, 1.0f, 0.0f, 1.0f};
			if (has_reveal_weight(asset))
			{
				return image::dump_mix(find_texture(asset, TEXTURE_SLOT_REVEAL_MAP)->image, get_reveal_levels(asset, instance), nullptr, no_levels);
			}

			const auto* mix = find_texture(asset, TEXTURE_SLOT_MIX_MAP);
			const auto has_third = get_layer_count(asset) == 3;
			const auto* mix1 = has_third ? find_texture(asset, TEXTURE_SLOT_MIX_MAP1) : nullptr;
			if (mix && has_third && !mix1) // red and green weigh the second and the third layer (PS of techset 67e804c51932356f)
			{
				return image::dump_double_mix(mix->image);
			}

			return mix ? image::dump_mix(mix->image, find_constant_value<image::mix_levels>(asset, instance, "mixLevelsControls").value_or(no_levels),
				mix1 ? mix1->image : nullptr, find_constant_value<image::mix_levels>(asset, instance, "mixLevelsControls1").value_or(no_levels)) : std::nullopt;
		}

		std::string convert_glass_layer(const Material* asset, const bool second_layer) // BO3 has one alpha for tint and opacity
		{
			const auto instance = read_material_instance(asset);
			const auto* color = find_texture(asset, second_layer ? TEXTURE_SLOT_COLOR_MAP_DETAIL2 : TEXTURE_SLOT_COLOR_MAP);
			const auto* alpha = find_texture(asset, second_layer ? TEXTURE_SLOT_ALPHA_MAP_DETAIL2 : TEXTURE_SLOT_ALPHA_MAP);
			const auto tint = find_constant_value<std::array<float, 3>>(asset, instance, second_layer ? "colorTint1" : "colorTint").value_or(std::array{1.0f, 1.0f, 1.0f});
			const auto opacity = find_constant_value<float>(asset, instance, second_layer ? "alphaScalar2" : "alphaScalar").value_or(1.0f);
			if (is_white_image(color->image) && (!alpha || is_white_image(alpha->image)))
			{
				return image::dump_flat_color(tint, std::clamp(opacity, 0.0f, 1.0f));
			}

			return image::dump_tinted(color->image, tint, nullptr, alpha ? alpha->image : nullptr, zonetool::t7::IMG_SEMANTIC_DIFFUSE_MAP, opacity, true).value_or(",$white_diffuse");
		}

		std::string convert_tint_mask(const Material* asset, const bool second_layer) // without a mask T9 takes the alpha of the colour
		{
			const auto* mask = find_texture(asset, second_layer ? TEXTURE_SLOT_TINT_MASK1 : TEXTURE_SLOT_TINT_MASK);
			if (mask && image::dump(mask->image))
			{
				return xhash_name(mask->image->name);
			}

			const auto* color = find_texture(asset, second_layer ? TEXTURE_SLOT_COLOR_MAP_DETAIL2 : TEXTURE_SLOT_COLOR_MAP);
			return color ? image::dump_alpha(color->image).value_or(",$white") : ",$white";
		}

		std::optional<image::frosted_glass> read_frosted_glass(const Material* asset)
		{
			const auto instance = read_material_instance(asset);
			const auto* thickness = find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP);
			const auto scatter = find_constant_value<std::array<float, 3>>(asset, instance, "backlightScatterColor");
			const auto depth = find_constant_value<float>(asset, instance, "ssScatterThickness");
			const auto absorption = find_constant_value<float>(asset, instance, "ssScatterAbsorption");
			const auto transmittance = find_constant_value<float>(asset, instance, "ssScatterTransmittance");
			if (!thickness || !scatter || !depth || !absorption || !transmittance)
			{
				return {};
			}

			const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
			const auto* alpha = find_opacity_texture(asset);
			const auto tint = read_color_tint(asset).value_or(color_tint{{1.0f, 1.0f, 1.0f}, nullptr, false});
			const auto scale = *depth * *absorption;
			const auto amount = color ? std::nullopt : find_constant_value<float>(asset, instance, "tintAmount");
			return image::frosted_glass{color ? color->image : nullptr, tint.mask && !is_white_image(tint.mask) ? tint.mask : nullptr, alpha ? alpha->image : nullptr, thickness->image,
				tint.value, {(*scatter)[0] * scale, (*scatter)[1] * scale, (*scatter)[2] * scale}, *transmittance,
				amount ? *amount * 0.92f + 0.08f : find_constant_value<float>(asset, instance, "alphaScalar").value_or(1.0f)};
		}

		bool is_baked_tint_mask(const Material* asset, const std::uint32_t slot, const std::string& techset_name, const bool techset_reads_masks)
		{
			if (slot != TEXTURE_SLOT_TINT_MASK && slot != TEXTURE_SLOT_TINT_MASK1)
			{
				return false;
			}

			if (techset_reads_masks || techset_name.contains("/lit_decal_normal")) // those decals write no colour
			{
				return true;
			}

			const auto tint = read_color_tint(asset);
			return slot == TEXTURE_SLOT_TINT_MASK && !techset_name.contains("micro_tile") && (!tint || tint->mask);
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
				mismatches[std::format("techset \"{}\" is in no stock BO3 zone that the converter reads", name)]++;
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
			case TEXTURE_SLOT_DETAIL_MAP:
			case TEXTURE_SLOT_DETAIL_MAP1:
			case TEXTURE_SLOT_DETAIL_MAP2:
			case TEXTURE_SLOT_DETAIL_MAP3:
			case TEXTURE_SLOT_DETAIL_NORMAL1:
			case TEXTURE_SLOT_DETAIL_NORMAL2:
			case TEXTURE_SLOT_DETAIL_NORMAL3:
			case TEXTURE_SLOT_DETAIL_NORMAL4:
				return ",$identitynormalmap";
			case 0xA0AB1041:
			case TEXTURE_SLOT_COLOR_MAP_DETAIL2:
			case TEXTURE_SLOT_COLOR_MAP_DETAIL3:
				return ",$white_diffuse";
			case TEXTURE_SLOT_AO_MAP:
				return ",$white_ao";
			case TEXTURE_SLOT_SPEC_COLOR_MAP:
			case TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2:
			case TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL3:
				return ",$black_specular";
			case target_slot_gloss_map:
			case target_slot_gloss_map_detail2:
			case target_slot_gloss_map_detail3:
				return ",$black";
			case TEXTURE_SLOT_MIX_MAP:
				return ",$black_reveal";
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

			if (common_images.contains(image->name))
			{
				return "," + std::string(image->name);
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
			if (!color || is_color_image(resolve_image(color->image)) || find_texture(asset, TEXTURE_SLOT_UNDER_COLOR_MAP))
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

		std::optional<image::detail_color> find_detail_color(const Material* asset)
		{
			if (const auto* under = find_texture(asset, TEXTURE_SLOT_UNDER_COLOR_MAP); under && under->image && !is_white_image(under->image)) // PS of techset 5e1eb19176957273
			{
				const auto constants = read_material_instance(asset);
				return image::detail_color{under->image, find_constant_value<std::array<float, 2>>(asset, constants, "baseTexScale").value_or(std::array{1.0f, 1.0f}), false, {}, false,
					find_constant_value<float>(asset, constants, "blendStrength").value_or(1.0f)};
			}

			const auto* detail = find_texture(asset, TEXTURE_SLOT_DETAIL_COLOR_MAP);
			const auto* softlight = find_texture(asset, TEXTURE_SLOT_DETAIL_SOFTLIGHT_MAP);
			const auto* base = find_texture(asset, TEXTURE_SLOT_DETAIL_SOFTLIGHT_BASE_MAP);
			if (!detail && !softlight && !base)
			{
				if (const auto light = find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "colorTintColorLight"))
				{
					return image::detail_color{nullptr, {1.0f, 1.0f}, false, *light, true};
				}

				const auto tint = find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "colorTintSoftLight");
				return tint ? std::optional(image::detail_color{nullptr, {1.0f, 1.0f}, true, *tint}) : std::nullopt;
			}

			const auto scale = find_constant_value<std::array<float, 2>>(asset, read_material_instance(asset), "detailColorMapScale").value_or(std::array{1.0f, 1.0f});
			if (!detail && !softlight)
			{
				return image::detail_color{base->image, scale, false, {}, false, 1.0f, true};
			}

			return image::detail_color{detail ? detail->image : softlight->image, scale, !detail, {}};
		}

		const MaterialTextureDef* find_opacity_texture(const Material* asset)
		{
			if (const auto* alpha = find_texture(asset, TEXTURE_SLOT_ALPHA_MAP))
			{
				return alpha;
			}

			const auto* mask = get_world_list(asset) == world_list::decal ? find_texture(asset, TEXTURE_SLOT_ALPHA_MASK_MAP) : nullptr;
			return mask && !is_white_image(mask->image) ? mask : nullptr;
		}

		zonetool::t7::GfxImageSemantic get_semantic(const std::uint32_t slot)
		{
			switch (slot)
			{
			case TEXTURE_SLOT_COLOR_MAP:
			case TEXTURE_SLOT_BASE_COLOR_MAP:
			case TEXTURE_SLOT_COLOR_MAP_DETAIL2:
			case TEXTURE_SLOT_COLOR_MAP_DETAIL3:
				return zonetool::t7::IMG_SEMANTIC_DIFFUSE_MAP;
			case TEXTURE_SLOT_NORMAL_MAP:
			case TEXTURE_SLOT_DETAIL_MAP:
			case TEXTURE_SLOT_DETAIL_MAP1:
			case TEXTURE_SLOT_DETAIL_MAP2:
			case TEXTURE_SLOT_DETAIL_MAP3:
			case TEXTURE_SLOT_DETAIL_NORMAL1:
			case TEXTURE_SLOT_DETAIL_NORMAL2:
			case TEXTURE_SLOT_DETAIL_NORMAL3:
			case TEXTURE_SLOT_DETAIL_NORMAL4:
				return zonetool::t7::IMG_SEMANTIC_NORMAL_MAP;
			case TEXTURE_SLOT_AO_MAP:
				return zonetool::t7::IMG_SEMANTIC_OCCLUSION_MAP;
			case TEXTURE_SLOT_SPEC_COLOR_MAP:
			case TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2:
			case TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL3:
				return zonetool::t7::IMG_SEMANTIC_SPECULAR_MASK;
			case target_slot_gloss_map:
			case target_slot_gloss_map_detail2:
			case target_slot_gloss_map_detail3:
				return zonetool::t7::IMG_SEMANTIC_GLOSS_MAP;
			case TEXTURE_SLOT_MIX_MAP:
				return zonetool::t7::IMG_SEMANTIC_REVEAL_MAP;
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

		std::optional<std::string> dump_foam(const Material* asset) // BO3 cannot turn the layers, in quarters the picture can
		{
			const auto* foam = find_texture(asset, TEXTURE_SLOT_FOAM_BASE);
			const auto turn = foam ? find_constant_value<std::array<float, 4>>(asset, read_material_instance(asset), "foamMaskRotate0", shader_stage::vertex) : std::nullopt;
			const auto quarters = turn ? std::lround(std::atan2((*turn)[1], (*turn)[0]) / (std::numbers::pi_v<float> / 2.0f)) & 3 : 0;
			return quarters ? image::dump_turned(foam->image, static_cast<unsigned int>(quarters), get_semantic(TEXTURE_SLOT_FOAM_BASE)) : std::nullopt;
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

		std::uint32_t hash_constant(const std::string_view name)
		{
			auto hash = 0u;
			for (const auto c : name.substr(name.rfind('.') + 1))
			{
				hash = hash * 33 ^ static_cast<std::uint8_t>(std::tolower(static_cast<std::uint8_t>(c)));
			}

			return hash;
		}

		bool write_constant(const std::span<std::uint8_t> data, const dxil::cbuffer& layout, const GfxWorldMaterialOverride& entry)
		{
			for (const auto& field : layout.fields)
			{
				if (hash_constant(field.name) == entry.constant && field.offset + field.size <= data.size())
				{
					std::memcpy(data.data() + field.offset, entry.value, std::min<std::size_t>(field.size, sizeof(entry.value)));
					return true;
				}
			}

			return false;
		}

		bool is_dusty_laser(const Material* asset, const effect_sprite& sprite)
		{
			return sprite.shape == effect_shape::line && find_texture(asset, TEXTURE_SLOT_ALPHA_MAP);
		}

		bool is_neutral(const Material* asset, const MaterialTextureDef& texture)
		{
			switch (static_cast<std::uint32_t>(texture.slot))
			{
			case TEXTURE_SLOT_BASE_COLOR_MAP:
			case TEXTURE_SLOT_BASE_ALPHA_MAP:
			case TEXTURE_SLOT_ALPHA_MAP:
			case TEXTURE_SLOT_ALPHA_MAP_DETAIL2:
			case TEXTURE_SLOT_ALPHA_MAP_DETAIL3:
				return texture.image && is_white_image(texture.image);
			case TEXTURE_SLOT_THIN_FILM_MAP:
				return !read_thin_film(asset);
			case TEXTURE_SLOT_VELVETEEN_MASK:
				return !read_velveteen(asset);
			case TEXTURE_SLOT_SATURATION_MAP: // puddles of the weather layers, build_wind logs maps with one (PS of techset 5ea8afe41f7ad859)
				return true;
			default:
				return false;
			}
		}

		std::string convert(const Material* asset, const std::string& name, const std::string& techset, const effect_sprite* effect = nullptr, const std::string& color_image = {},
			const std::optional<std::array<float, 2>>& turn = {})
		{
			if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
			{
				const auto merged = merged_materials.find(name);
				return merged != merged_materials.end() ? merged->second : name;
			}

			load_donors();
			auto donor = donors.find(techset);
			if (donor == donors.end() && techset.starts_with("mc/"))
			{
				ZONETOOL_WARNING("Material \"%s\": no stock BO3 material uses techset \"%s\", it uses mc/lit", name.data(), techset.data());
				donor = donors.find("mc/lit#e6142445");
			}

			if (donor == donors.end())
			{
				ZONETOOL_ERROR("Material \"%s\": no stock BO3 material uses techset \"%s\"", name.data(), techset.data());
				return name;
			}

			material_mismatches.clear();
			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *donor->second;
			converted->info.name = allocator.duplicate_string(name);
			converted->info.layerSortDecal = get_decal_sort(asset);
			if (effect || techset.contains("/lit_weapon_impact"))
			{
				converted->info.textureAtlasRowCount = effect && effect->shape == effect_shape::tracer ? 1 : std::max<std::uint8_t>(asset->textureAtlasRowCount, 1);
				converted->info.textureAtlasColumnCount = std::max<std::uint8_t>(asset->textureAtlasColumnCount, 1);
			}

			converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(donor->first), allocator);
			converted->enemyMaterial = nullptr;
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(converted->textureCount);
			convert_constants(asset, donor->second, donor->first, converted, effect, turn, allocator);

			const auto layered = donor->first.find("micro_tile") != std::string::npos;
			const auto masks_tint = std::any_of(donor->second->textureTable, donor->second->textureTable + donor->second->textureCount,
				[](const target::MaterialTextureDef& texture) { return texture.nameHash == target_slot_tint_mask2; });
			const auto roughening = effect ? std::nullopt : get_normal_roughening(asset);
			std::set<std::uint32_t> baked_slots{TEXTURE_SLOT_PLACE_TINT_MASK}; // read_color_tint
			const auto set_baked = [&](const MaterialTextureDef* alpha, const GfxImage* detail)
			{
				if (alpha)
				{
					baked_slots.insert(alpha->slot);
				}

				for (const auto slot : {TEXTURE_SLOT_UNDER_COLOR_MAP, TEXTURE_SLOT_DETAIL_COLOR_MAP, TEXTURE_SLOT_DETAIL_SOFTLIGHT_MAP, TEXTURE_SLOT_DETAIL_SOFTLIGHT_BASE_MAP})
				{
					if (const auto* texture = find_texture(asset, slot); texture && texture->image == detail)
					{
						baked_slots.insert(slot);
					}
				}
			};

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

				if (donor->first == aimed_lens_techset || donor->first == thermal_techset || (donor->first == weapon_camo_techset && !is_camo_map(texture.nameHash))) // the maps of the base material
				{
					texture.image = make_reference<target::GfxImage>(get_donor_image(texture), allocator);
					continue;
				}

				if (donor->first == layered_glass_techset && (texture.nameHash == TEXTURE_SLOT_COLOR_MAP || texture.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL2))
				{
					texture.image = make_reference<target::GfxImage>(convert_glass_layer(asset, texture.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL2), allocator);
					continue;
				}

				if (masks_tint && (texture.nameHash == TEXTURE_SLOT_TINT_MASK || texture.nameHash == TEXTURE_SLOT_TINT_MASK1 || texture.nameHash == target_slot_tint_mask2))
				{
					texture.image = make_reference<target::GfxImage>(convert_tint_mask(asset, texture.nameHash == target_slot_tint_mask2), allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_TINT_MASK || texture.nameHash == 0x389DD40F) // BO3 reveal mask and stock one-channel default, not the T9 meaning
				{
					texture.image = make_reference<target::GfxImage>(get_donor_image(texture), allocator);
					continue;
				}

				if (donor->first == weapon_techset && texture.nameHash == TEXTURE_SLOT_SPEC_COLOR_MAP && !find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP))
				{
					texture.image = make_reference<target::GfxImage>(image::dump_flat_color({0.04f, 0.04f, 0.04f}, 1.0f), allocator);
					continue;
				}

				if (donor->first == weapon_techset && !find_texture(asset, texture.nameHash) && (is_detail_normal(texture.nameHash) || texture.nameHash == TEXTURE_SLOT_DETAIL_NORMAL_MASK))
				{
					texture.image = make_reference<target::GfxImage>(is_detail_normal(texture.nameHash) ? ",$identitynormalmap" : ",$black", allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_CUSTOMIZE_MASK) // the colours of the BO3 specialists
				{
					texture.image = make_reference<target::GfxImage>(",$black", allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_BREAK_UP_MAP && !(find_texture(asset, TEXTURE_SLOT_BREAK_UP_MAP) && terrain::find_grime_layer())) // black keeps the grime off
				{
					texture.image = make_reference<target::GfxImage>(",$black", allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && donor->first.contains("/lit_decal_normal"))
				{
					texture.image = make_reference<target::GfxImage>(",$white_diffuse", allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_ALPHA_MASK_MAP && !find_texture(asset, TEXTURE_SLOT_ALPHA_MASK_MAP))
				{
					texture.image = make_reference<target::GfxImage>(",$white", allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_EMISSIVE_MAP && effect && !color_image.empty())
				{
					texture.image = make_reference<target::GfxImage>(",$white", allocator);
					continue;
				}

				if (donor->first.contains("_basecut") && texture.nameHash == TEXTURE_SLOT_BASE_COLOR_MAP)
				{
					const auto scale = find_constant_value<float>(asset, read_material_instance(asset), "baseAlphaScalar").value_or(1.0f);
					if (const auto cut = image::dump_tinted(find_texture(asset, TEXTURE_SLOT_BASE_COLOR_MAP)->image, {1.0f, 1.0f, 1.0f}, nullptr,
						find_texture(asset, TEXTURE_SLOT_BASE_ALPHA_MAP)->image, get_semantic(TEXTURE_SLOT_COLOR_MAP), scale))
					{
						baked_slots.insert(TEXTURE_SLOT_BASE_ALPHA_MAP);
						texture.image = make_reference<target::GfxImage>(*cut, allocator);
						continue;
					}
				}

				if (donor->first.contains("micro_tile_mix_alphatest") && (texture.nameHash == TEXTURE_SLOT_COLOR_MAP || texture.nameHash == TEXTURE_SLOT_COLOR_MAP_DETAIL2)) // T9 cuts by the alpha maps, at the uv of their layer (PS of techset 79d8b75de29b0431)
				{
					const auto* color = find_texture(asset, texture.nameHash);
					const auto* alpha = find_texture(asset, texture.nameHash == TEXTURE_SLOT_COLOR_MAP ? TEXTURE_SLOT_ALPHA_MAP : TEXTURE_SLOT_ALPHA_MAP_DETAIL2);
					const auto scale = find_constant_value<float>(asset, read_material_instance(asset), texture.nameHash == TEXTURE_SLOT_COLOR_MAP ? "alphaScalar" : "alphaScalar2").value_or(1.0f);
					if (const auto cut = color && alpha ? image::dump_tinted(color->image, {1.0f, 1.0f, 1.0f}, nullptr, alpha->image, get_semantic(texture.nameHash), scale) : std::nullopt)
					{
						baked_slots.insert(alpha->slot);
						texture.image = make_reference<target::GfxImage>(*cut, allocator);
						continue;
					}
				}

				if (const auto mask = effect ? std::nullopt : convert_mask(asset, texture.nameHash))
				{
					texture.image = make_reference<target::GfxImage>(*mask, allocator);
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && !color_image.empty())
				{
					texture.image = make_reference<target::GfxImage>(color_image, allocator);
					continue;
				}

				if (const auto* reticle = texture.nameHash == TEXTURE_SLOT_COLOR_MAP && donor->first == glow_card_techset ? find_emissive_texture(asset) : nullptr;
					reticle && image::dump(reticle->image, get_semantic(TEXTURE_SLOT_EMISSIVE_MAP)))
				{
					texture.image = make_reference<target::GfxImage>(xhash_name(reticle->image->name), allocator); // one picture in both slots, as stock scopes
					continue;
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && donor->first.contains("/glass"))
				{
					if (const auto glass = read_frosted_glass(asset))
					{
						if (const auto frosted = image::dump_frosted(*glass, get_semantic(texture.nameHash)))
						{
							baked_slots.insert({TEXTURE_SLOT_THICKNESS_MAP, TEXTURE_SLOT_ALPHA_MAP});
							texture.image = make_reference<target::GfxImage>(*frosted, allocator);
							continue;
						}
					}
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && !find_texture(asset, TEXTURE_SLOT_COLOR_MAP))
				{
					if (const auto amount = find_constant_value<float>(asset, {}, "tintAmount")) // glass without a colour map
					{
						const auto tint = read_color_tint(asset);
						const auto alpha = *amount * 0.92f + 0.08f; // PS of techset 2d8f08dd2439025f
						texture.image = make_reference<target::GfxImage>(image::dump_flat_color(tint ? tint->value : std::array{1.0f, 1.0f, 1.0f}, alpha), allocator);
						continue;
					}
				}

				const auto* reveal = donor->first.contains("/glass") ? find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) : nullptr;
				if (const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP); texture.nameHash == TEXTURE_SLOT_COLOR_MAP && reveal && color)
				{
					const auto scale = find_constant_value<std::array<float, 2>>(asset, {}, "revealScale").value_or(std::array{1.0f, 1.0f});
					const auto tint = read_color_tint(asset).value_or(color_tint{{1.0f, 1.0f, 1.0f}, nullptr, false});
					if (const auto combined = image::dump_tinted(color->image, tint.value, tint.mask, reveal->image, get_semantic(texture.nameHash), 1.0f, false, nullptr, scale)) // PS of techset 55f0967d646bed06
					{
						texture.image = make_reference<target::GfxImage>(*combined, allocator);
						continue;
					}
				}

				if (texture.nameHash == TEXTURE_SLOT_COLOR_MAP && !layered && !has_swapped_color_and_normal(asset))
				{
					const auto* color = find_color_texture(asset);
					auto tint = color && !effect ? read_color_tint(asset) : std::nullopt;
					const auto scatter = color && !effect && !donor->first.contains("vegetation") ? find_constant_value<std::array<float, 3>>(asset, read_material_instance(asset), "treeCanopyScatterColor") : std::nullopt;
					if (scatter) // TODO: a match, BO3 has no canopy scatter
					{
						tint = tint.value_or(color_tint{{1.0f, 1.0f, 1.0f}, nullptr, false});
						std::ranges::transform(tint->value, *scatter, tint->value.begin(), [](const float value, const float light) { return value * (1.0f + light); });
					}

					const auto* alpha = find_opacity_texture(asset);
					const auto is_added = effect && is_dusty_laser(asset, *effect); // the BO3 picture is premultiplied, alpha 0 adds it
					const auto alpha_scale = is_added ? 0.0f : find_constant_value<float>(asset, read_material_instance(asset), "alphaScalar").value_or(1.0f);
					if (const auto detail = color && !effect ? find_detail_color(asset) : std::nullopt)
					{
						if (const auto detailed = image::dump_detailed(color->image, tint ? tint->value : std::array{1.0f, 1.0f, 1.0f}, tint ? tint->mask : nullptr,
							alpha ? alpha->image : nullptr, *detail, get_semantic(texture.nameHash), alpha_scale, tint && tint->alpha_mask))
						{
							texture.image = make_reference<target::GfxImage>(*detailed, allocator);
							set_baked(alpha, detail->map);
							continue;
						}
					}

					const auto ground = ground_blends.find(asset);
					const auto* blend = ground != ground_blends.end() ? &ground->second : nullptr;
					const auto tinted = color && (tint || alpha || blend) ? image::dump_tinted(color->image, tint ? tint->value : std::array{1.0f, 1.0f, 1.0f}, tint ? tint->mask : nullptr,
						alpha ? alpha->image : nullptr, get_semantic(texture.nameHash), alpha_scale, tint && tint->alpha_mask, blend) : std::nullopt;
					if (tinted)
					{
						texture.image = make_reference<target::GfxImage>(*tinted, allocator);
						set_baked(alpha, nullptr);
						continue;
					}
				}

				const auto is_second = texture.nameHash == TEXTURE_SLOT_SPEC_COLOR_MAP_DETAIL2;
				if ((texture.nameHash == TEXTURE_SLOT_SPEC_COLOR_MAP || is_second) && (donor->first.contains("_spec1") || donor->first.contains("_spec2")))
				{
					const auto* mask = find_texture(asset, texture.nameHash);
					const auto instance = read_material_instance(asset);
					const auto is_color = !is_second && find_constant_value<std::uint32_t>(asset, instance, "useColorSpec").value_or(0) != 0;
					const auto tint = is_color ? std::nullopt : std::optional(find_constant_value<std::array<float, 3>>(asset, instance, is_second ? "specColorTint1" : "specColorTint").value_or(std::array{1.0f, 1.0f, 1.0f}));
					const auto reflection = mask && !image::is_empty(mask->image) ? image::dump_reflection(mask->image, tint) : std::nullopt;
					texture.image = make_reference<target::GfxImage>(reflection ? *reflection : image::dump_flat_color({0.04f, 0.04f, 0.04f}, 1.0f), allocator);
					continue;
				}

				const auto* detail_mask = texture.nameHash == TEXTURE_SLOT_DETAIL_MAP && !effect ? find_texture(asset, TEXTURE_SLOT_DETAIL_MASK_MAP) : nullptr;
				if (const auto* normal_map = (roughening || detail_mask) && (texture.nameHash == TEXTURE_SLOT_NORMAL_MAP || texture.nameHash == TEXTURE_SLOT_DETAIL_MAP || texture.nameHash == TEXTURE_SLOT_DETAIL_MAP1)
					? find_tile_texture(asset, texture.nameHash) : nullptr)
				{
					if (const auto normal = image::dump_normal(normal_map->image, roughening.value_or(1.0f), get_semantic(texture.nameHash), detail_mask ? detail_mask->image : nullptr))
					{
						if (detail_mask)
						{
							baked_slots.insert(TEXTURE_SLOT_DETAIL_MASK_MAP);
						}

						texture.image = make_reference<target::GfxImage>(*normal, allocator);
						continue;
					}
				}

				if (texture.nameHash == TEXTURE_SLOT_THICKNESS_MAP && donor->first.contains("lit_") && is_cut_in_picture(asset))
				{
					const auto* alpha = find_opacity_texture(asset);
					const auto* color = alpha ? alpha : find_color_texture(asset);
					if (const auto cut = color ? image::dump_cut_thickness(find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP)->image, color->image, alpha ? 0 : 3, get_semantic(texture.nameHash)) : std::nullopt)
					{
						texture.image = make_reference<target::GfxImage>(*cut, allocator);
						continue;
					}
				}

				if (texture.nameHash == TEXTURE_SLOT_THICKNESS_MAP && has_canopy_scatter(asset))
				{
					if (const auto maps = convert_scatter_maps(asset); maps && maps->thickness)
					{
						texture.image = make_reference<target::GfxImage>(*maps->thickness, allocator);
						continue;
					}
				}

				if (const auto* reveal_map = texture.nameHash == TEXTURE_SLOT_REVEAL_MAP ? find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) : nullptr;
					reveal_map && find_constant_value<float>(asset, read_material_instance(asset), "invertRevealMap").value_or(0.0f) > 0.0f)
				{
					if (const auto inverted = image::dump_inverted(reveal_map->image, get_semantic(texture.nameHash)))
					{
						texture.image = make_reference<target::GfxImage>(*inverted, allocator);
						continue;
					}
				}

				if (!effect && get_semantic(texture.nameHash) == zonetool::t7::IMG_SEMANTIC_SPECULAR_MASK && read_thin_film(asset))
				{
					baked_slots.insert(TEXTURE_SLOT_THIN_FILM_MAP);
					if (!find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP))
					{
						texture.image = make_reference<target::GfxImage>(image::dump_flat_color({film_mask, film_mask, film_mask}, 1.0f), allocator);
						continue;
					}
				}

				if (const auto foam = texture.nameHash == TEXTURE_SLOT_FOAM_BASE ? dump_foam(asset) : std::nullopt)
				{
					texture.image = make_reference<target::GfxImage>(*foam, allocator);
					continue;
				}

				if (texture.nameHash == target_slot_tint_blend_mask) // no second tint
				{
					texture.image = make_reference<target::GfxImage>(",$black", allocator);
					continue;
				}

				const auto* water_decal = texture.nameHash == TEXTURE_SLOT_COLOR_MAP && get_world_list(asset) == world_list::water ? find_texture(asset, TEXTURE_SLOT_DECAL_MAP) : nullptr;
				if (const auto tint = water_decal ? find_constant_value<std::array<float, 4>>(asset, read_material_instance(asset), "decalTint") : std::nullopt) // this BO3 slot is read by view angle
				{
					const auto average = std::pow(image::get_average_value(water_decal->image).value_or(1.0f), 2.2f);
					texture.image = make_reference<target::GfxImage>(image::dump_flat_color({(*tint)[0] * average, (*tint)[1] * average, (*tint)[2] * average}, (*tint)[3]), allocator);
					continue;
				}

				const auto* source_texture = texture.nameHash == TEXTURE_SLOT_COLOR_MAP ? layered ? find_texture(asset, TEXTURE_SLOT_COLOR_MAP) : find_color_texture(asset)
					: texture.nameHash == TEXTURE_SLOT_NORMAL_MAP && has_swapped_color_and_normal(asset) ? find_texture(asset, TEXTURE_SLOT_COLOR_MAP)
					: texture.nameHash == TEXTURE_SLOT_SPEC_COLOR_MAP && has_swapped_color_and_normal(asset) ? nullptr
					: texture.nameHash == TEXTURE_SLOT_EMISSIVE_MAP ? find_emissive_texture(asset)
					: find_tile_texture(asset, texture.nameHash);
				if (source_texture && texture.nameHash != TEXTURE_SLOT_NORMAL_MAP && image::is_empty(source_texture->image))
				{
					texture.image = make_reference<target::GfxImage>(",$black_reveal", allocator);
				}
				else if (source_texture && image::dump(source_texture->image, get_semantic(texture.nameHash)))
				{
					texture.image = make_reference<target::GfxImage>(xhash_name(source_texture->image->name), allocator);
				}
				else if (source_texture || get_semantic(texture.nameHash) != zonetool::t7::IMG_SEMANTIC_UNKNOWN)
				{
					add_mismatch(std::format("{}: BO3 slot {:08X} gets {} ({})", donor->first, texture.nameHash, get_default_image(texture), source_texture ? "T9 image not converted" : "no T9 image"));
					texture.image = make_reference<target::GfxImage>(get_default_image(texture), allocator);
				}
				else
				{
					texture.image = make_reference<target::GfxImage>(texture.image && texture.image->name ? get_common_image(texture) : get_default_image(texture), allocator);
				}
			}

			for (auto i = 0; i < asset->textureCount; i++)
			{
				const auto slot = static_cast<std::uint32_t>(asset->textureTable[i].slot);
				const auto gloss = std::ranges::find(gloss_layers, slot, &gloss_layer::slot);
				const std::uint32_t converted_slot = gloss != gloss_layers.end() ? gloss->target_slot : slot == TEXTURE_SLOT_MIX_MAP1 ? static_cast<std::uint32_t>(TEXTURE_SLOT_MIX_MAP)
					: slot == TEXTURE_SLOT_EMISSIVE_MAP1 && !donor->first.contains("layer") ? static_cast<std::uint32_t>(TEXTURE_SLOT_EMISSIVE_MAP) : slot;
				const auto is_grime = slot == TEXTURE_SLOT_BREAK_UP_MAP || (slot == TEXTURE_SLOT_MIX_MAP && is_tiled(asset));
				const auto is_tile_map = donor->first.contains("grime_mix") && (slot == TEXTURE_SLOT_DETAIL_MAP || slot == TEXTURE_SLOT_UNDER_COLOR_MAP);
				const auto is_flat_detail = (is_detail_normal(slot) || slot == TEXTURE_SLOT_DETAIL_NORMAL_MASK) && !has_detail_normals(asset);
				if (is_grime || is_tile_map || is_flat_detail || is_body_placeholder(asset->textureTable[i]) || is_neutral(asset, asset->textureTable[i]) || (slot == TEXTURE_SLOT_AO_MAP && !has_occlusion(asset)) || is_baked_tint_mask(asset, slot, donor->first, masks_tint))
				{
					continue;
				}

				const auto is_baked = baked_slots.contains(slot) || (layered && slot == TEXTURE_SLOT_REVEAL_MAP && has_reveal_weight(asset)) || (effect && !color_image.empty() && (slot == TEXTURE_SLOT_ALBEDO_RAMP || slot == TEXTURE_SLOT_EMISSIVE_RAMP));
				if (!is_baked && std::none_of(donor->second->textureTable, donor->second->textureTable + donor->second->textureCount,
					[converted_slot](const target::MaterialTextureDef& texture) { return texture.nameHash == converted_slot; }))
				{
					add_mismatch(std::format("{}: T9 slot {:08X} has no BO3 slot", donor->first, slot));
				}
			}

			const auto prefix = name.substr(0, name.find('/') + 1);
			converted->info.name = allocator.duplicate_string(prefix);
			const auto [written, is_new] = written_materials.try_emplace(utils::cryptography::sha256::compute(target::write_converted_asset_file({target::ASSET_TYPE_MATERIAL, converted})), name);
			if (!is_new)
			{
				merged_materials.emplace(name, written->second);
				return written->second;
			}

			converted->info.name = allocator.duplicate_string(name);
			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
			return name;
		}
	}

	std::size_t count_merged()
	{
		return merged_materials.size();
	}

	void set_reflection(const std::uint8_t* bytecode, shader_reflection reflection)
	{
		reflections[bytecode] = std::move(reflection);
	}

	std::string dump_lut(const std::string& map_name, const std::string& source_name, const image::display_settings& settings) // TODO: stock BO3 LUT material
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
		if (const auto* lut = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, xhash_name(xhash(source_name)))))
		{
			for (auto i = 0; lut->textureTable && i < lut->textureCount && !grade; i++)
			{
				grade = lut->textureTable[i].image;
			}
		}

		if (!grade)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": no T9 LUT material \"%s\", the grade is the identity", map_name.data(), source_name.data());
		}

		converted->textureTable->image = make_reference<target::GfxImage>(image::dump_grade_lut(std::format("img_luts_{}", map_name), grade, settings), allocator);
		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		return name;
	}

	float get_sky_scale(const XModel* model)
	{
		const auto* source = find_first_material(model);
		return source ? find_constant_value<float>(source, {}, "skyScale").value_or(1.0f) : 1.0f;
	}

	std::string dump_sky(const std::string& map_name, const std::string& image_name, const XModel* model) // TODO: stock BO3 sky techset, convert natively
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

		const auto* source = find_first_material(model);
		const auto sky_scale = source ? find_constant_value<float>(source, {}, "skyScale") : std::nullopt;
		if (sky_scale)
		{
			convert_constants(source, donor->second, techset, converted, nullptr, std::nullopt, allocator);
			ZONETOOL_INFO("map \"%s\": sky scale %g, stock %g", map_name.data(), *sky_scale, find_target_constant(donor->second, techset, "skyScale").value_or(0.0f));
		}
		else
		{
			ZONETOOL_WARNING("map \"%s\": the T9 sky material has no skyScale, the sky keeps the stock brightness", map_name.data());
		}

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

	void log_mismatches()
	{
		std::vector<std::pair<std::string, unsigned int>> sorted(mismatches.begin(), mismatches.end());
		std::ranges::stable_sort(sorted, std::ranges::greater(), &std::pair<std::string, unsigned int>::second);
		for (const auto& [text, count] : sorted)
		{
			ZONETOOL_WARNING("material mismatch %u x %s", count, text.data());
		}

		mismatches.clear();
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

	std::vector<const void*> find_stock_assets(const target::XAssetType type)
	{
		load_donors();
		std::vector<const void*> assets;
		for (const auto* zones : {&donor_zones, &techset_zones})
		{
			for (const auto& zone : *zones)
			{
				for (const auto& asset : zone->assets)
				{
					if (asset.type == type && asset.header)
					{
						assets.emplace_back(asset.header);
					}
				}
			}
		}

		return assets;
	}

	std::string find_stock_sound_name(const XHash hash)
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
					if (bank->alias[i].name && xhash(bank->alias[i].name).value == hash.value)
					{
						return bank->alias[i].name;
					}
				}
			}
		}

		return xhash_name(hash);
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

	const std::filesystem::path& get_bo3_folder()
	{
		return bo3_folder;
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
		case DRAW_LIST_WATER:
			return is_sea(asset) ? world_list::forward : world_list::water;
		default:
			return has_emissive_map(asset) ? world_list::forward : world_list::opaque;
		}
	}

	bool is_lens_distortion(const Material* source) // TODO: BO3 has no techset that bends the picture behind a lens
	{
		const auto* asset = resolve(source);
		return asset->textureCount == 1 && get_world_list(asset) == world_list::trans && find_constant_value<std::array<float, 4>>(asset, {}, "distortionScale");
	}

	bool is_thermal_screen(const Material* source) // the eyepiece glows
	{
		return get_world_list(source) == world_list::forward;
	}

	bool is_sticker_place(const Material* source)
	{
		const auto* asset = resolve(source);
		return asset->techniqueSet && (asset->techniqueSet->name.value & 0x7FFFFFFFFFFFFFFFull) == 0x57343CF3D53A6C06ull;
	}

	std::vector<std::uint64_t> get_draw_rank(const Material* source)
	{
		const auto* asset = resolve(source);
		const auto* techset = resolve_techset(asset);
		const auto get_hash = [](const XHash& name) { return name.value & 0x7FFFFFFFFFFFFFFFull; };
		std::vector<std::uint64_t> rank;
		for (const auto index : {13, 3, 15, 6, 5})
		{
			const auto* technique = techset ? techset->techniques[index] : nullptr;
			const auto* shaders = technique ? technique->passes[0].shaderSet : nullptr;
			if (!shaders || !shaders->layout)
			{
				continue;
			}

			const auto& layout = *shaders->layout;
			const auto blends = layout.rasterFlags & RASTER_FLAG_INDEPENDENT_BLEND;
			rank.push_back(blends);
			rank.insert(rank.end(), layout.blendStates, layout.blendStates + (blends ? 8 : 1));
			rank.insert(rank.end(), std::begin(layout.unknown20), std::end(layout.unknown20));
			rank.insert(rank.end(), std::begin(layout.unknown31), std::end(layout.unknown31));
			for (const auto* program : {shaders->programs[0], shaders->programs[1]})
			{
				rank.push_back(program ? get_hash(program->name) : 0);
			}

			break;
		}

		rank.push_back(techset ? get_hash(techset->name) : 0);
		rank.push_back(get_hash(asset->name));
		return rank;
	}

	std::uint8_t get_decal_sort(const Material* source)
	{
		const auto* asset = resolve(source);
		return asset->drawOrder ? static_cast<std::uint8_t>(~asset->drawOrder & target::MAX_DECAL_SORT) : asset->decalSort;
	}

	std::optional<image::opacity_mask> read_opacity(const Material* source)
	{
		const auto* asset = resolve(source);
		const auto flags = get_techset_flags(asset);
		if (!(flags & TECHSET_FLAG_ALPHA_TEST) || (flags & TECHSET_FLAG_OPAQUE_DEPTH) || is_reveal_mix(asset))
		{
			return {};
		}

		if (is_backlit_cutout(asset))
		{
			return image::read_opacity(find_texture(asset, TEXTURE_SLOT_THICKNESS_MAP)->image, 0, 1.0f);
		}

		const auto* alpha = find_opacity_texture(asset);
		const auto* texture = alpha ? alpha : find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
		const auto scale = find_constant_value<float>(asset, read_material_instance(asset), "alphaScalar").value_or(1.0f);
		return texture ? image::read_opacity(texture->image, alpha ? 0 : 3, scale) : std::nullopt;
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

	bool has_unused_colors(const Material* source, const std::string_view kind) // BO3 multiplies the colour by the vertex rgb (PS_gbuffer_lit 002bc6fb)
	{
		const auto* asset = resolve(source);
		if (is_sea(asset))
		{
			return false; // red is the height of the waves in both games
		}

		const auto instance = read_material_instance(asset);
		if (has_wind(kind, asset) && get_donor_techset(kind, asset, get_world_list(asset)).contains("/fxanim_"))
		{
			return false; // the shader bends the vertices by it
		}

		return !reads_vertex_color(resolve_techset(asset)) || is_impostor(asset)
			|| find_constant_value<std::array<float, 3>>(asset, instance, "vertexColorScale").has_value()
			|| find_constant_value<std::array<float, 4>>(asset, instance, "flagParams").has_value();
	}

	glass_kind get_glass_kind(const Material* source)
	{
		const auto* asset = resolve(source);
		if (get_world_list(asset) != world_list::trans)
		{
			return glass_kind::none;
		}

		return find_texture(asset, TEXTURE_SLOT_REVEAL_MAP) ? glass_kind::reveal : glass_kind::plain;
	}

	override_list get_overrides(const GfxWorld* world, const std::uint32_t first)
	{
		const auto& draw = world->draw;
		auto last = first;
		while (draw.materialOverrides && last < draw.materialOverrideCount && draw.materialOverrides[last].material)
		{
			last++;
		}

		return last > first ? override_list(draw.materialOverrides + first, last - first) : override_list{};
	}

	const Material* apply_overrides(const Material* source, const override_list overrides)
	{
		const auto* asset = source && !overrides.empty() ? resolve(source) : source;
		if (!asset || std::ranges::none_of(overrides, [asset](const auto& entry) { return entry.material == asset->overrideKey; }))
		{
			return source;
		}

		auto name = xhash_name(asset->name);
		for (const auto& entry : overrides)
		{
			if (entry.material == asset->overrideKey)
			{
				name += std::format("_{:x}_{}_{}_{}_{}", entry.constant, entry.value[0], entry.value[1], entry.value[2], entry.value[3]);
			}
		}

		auto& variant = variants[name];
		if (variant)
		{
			return &variant->material;
		}

		variant = std::make_unique<material_variant>();
		auto& material = variant->material;
		material = *asset;
		material.name = xhash(name);
		if (const auto* images = asset->imageSets[0]; images && images->instanceData)
		{
			variant->images = *images;
			variant->instance_data.assign(images->instanceData, images->instanceData + images->instanceDataCount);
			variant->images.instanceData = variant->instance_data.data();
			material.imageSets[0] = &variant->images;
		}

		if (asset->physicalData.data)
		{
			variant->physical_data.assign(asset->physicalData.data, asset->physicalData.data + asset->physicalData.dataSize);
			material.physicalData.data = variant->physical_data.data();
		}

		const auto instance = read_material_instance(&material);
		const auto* techset = resolve_techset(asset);
		for (const auto& entry : overrides)
		{
			if (entry.material != asset->overrideKey)
			{
				continue;
			}

			auto written = instance && write_constant({reinterpret_cast<std::uint8_t*>(variant->instance_data.data()), instance->data.size()}, instance->layout, entry);
			for (const auto technique_index : {5u, 6u, 7u, 3u, 4u})
			{
				const auto* program = get_pixel_program(techset, technique_index);
				const auto cbuffers = program && program->bytecode ? get_constant_buffers(program->bytecode, program->bytecodeSize) : std::vector<dxil::cbuffer>{};
				const auto* globals = dxil::find_cbuffer(cbuffers, "$Globals");
				const auto data = get_pixel_constant_data(&material, technique_index);
				written |= globals && !data.empty() && write_constant({const_cast<std::uint8_t*>(data.data()), data.size()}, *globals, entry);
			}

			if (!written)
			{
				ZONETOOL_WARNING("Material \"%s\": constant %08X of a placement has no field", xhash_name(asset->name).data(), entry.constant);
			}
		}

		return &material;
	}

	const Material* apply_place_tint(const Material* source, const float* origin) // read at the origin of the model (VS of techset 35b13a846d70e447)
	{
		const auto* asset = source ? resolve(source) : nullptr;
		const auto instance = asset ? read_material_instance(asset) : std::nullopt;
		const auto start = instance ? read_constant<std::array<float, 3>>(instance->data, &instance->layout, "terrainConsts.wldSpaceTintColorStart") : std::nullopt;
		const auto end = instance ? read_constant<std::array<float, 3>>(instance->data, &instance->layout, "terrainConsts.wldSpaceTintColorEnd") : std::nullopt;
		const auto scale = instance ? read_constant<std::array<float, 2>>(instance->data, &instance->layout, "terrainConsts.wldSpaceTintUVScale") : std::nullopt;
		const auto* mask = start && end && scale && *start != *end ? find_instance_image(*instance, "terrainConsts.wldSpaceTintTransitionMask") : nullptr;
		const auto weight = mask ? image::read_color(mask, origin[0] * (*scale)[0], origin[1] * (*scale)[1]) : std::nullopt;
		if (!weight)
		{
			return source;
		}

		constexpr auto steps = 4.0f; // five colours, each is a material
		const auto level = std::round((*weight)[0] * steps) / steps;
		std::array<GfxWorldMaterialOverride, 2> tints{};
		const std::array<const char*, 2> names{"wldSpaceTintColorStart", "wldSpaceTintColorEnd"};
		for (auto i = 0u; i < tints.size(); i++)
		{
			tints[i].material = asset->overrideKey;
			tints[i].constant = hash_constant(names[i]);
			for (auto c = 0u; c < 3; c++)
			{
				tints[i].value[c] = std::lerp((*start)[c], (*end)[c], level);
			}
		}

		return apply_overrides(source, tints);
	}

	bool is_sea(const Material* source)
	{
		static std::unordered_map<const Material*, bool> known;
		const auto* asset = resolve(source);
		const auto [entry, added] = known.try_emplace(asset, false);
		if (added)
		{
			entry->second = asset->drawList == DRAW_LIST_WATER && find_constant_value<std::array<float, 4>>(asset, {}, "waterWavesCascadeFFT_NormalScale").has_value();
		}

		return entry->second;
	}

	std::optional<sea_material> read_sea(const Material* source)
	{
		const auto* asset = resolve(source);
		sea_material sea{};
		const auto read = [asset](const std::string_view name, auto& value)
		{
			const auto found = find_constant_value<std::remove_reference_t<decltype(value)>>(asset, {}, name);
			value = found.value_or(value);
			return found.has_value();
		};
		if (!read("waterWavesCascadeFFT_NormalScale", sea.normal_scale) || !read("waterWavesCascadeFFT_SpecularConstants_1", sea.reflection)
			|| !read("waterWavesCascadeFFT_SpecularConstants_2", sea.highlights))
		{
			return {};
		}

		sea.has_foam = read("boatFoamCtrlVarA", sea.foam_layers[0]) && read("boatFoamCtrlVarB", sea.foam_layers[1]) && read("boatFoamCtrlVarC", sea.foam_layers[2]);
		read("boatFoamDetailCtrlVar", sea.foam_layers[3]);
		read("boatFoamTint", sea.foam_color);
		const auto get_image = [asset](const std::uint32_t slot) -> const GfxImage*
		{
			const auto* texture = find_texture(asset, slot);
			return texture ? resolve_image(texture->image) : nullptr;
		};
		for (auto i = 0u; i < sea.foam_maps.size(); i++)
		{
			sea.foam_maps[i] = get_image(sea_foam_slots[i]);
		}

		sea.foam_ramp = get_image(sea_slot_foam_ramp);
		sea.foam_color_ramp = get_image(sea_slot_foam_color_ramp);
		return sea;
	}

	namespace
	{
		std::string dump_stock(const Material* asset, const std::string& name, const std::string& techset, const std::map<std::string, std::vector<float>, std::less<>>& constants,
			const std::map<std::uint32_t, std::string>& images)
		{
			const auto donor = donors.find(techset);
			if (donor == donors.end())
			{
				ZONETOOL_ERROR("Material \"%s\": no stock BO3 material uses techset \"%s\"", xhash_name(asset->name).data(), techset.data());
				return name;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *donor->second;
			converted->info.name = allocator.duplicate_string(name);
			converted->techniqueSet = make_reference<target::MaterialTechniqueSet>(get_techset_reference(techset), allocator);
			converted->enemyMaterial = nullptr;
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(converted->textureCount);
			for (auto i = 0; i < converted->textureCount; i++)
			{
				auto& texture = converted->textureTable[i];
				texture = donor->second->textureTable[i];
				const auto image = images.find(texture.nameHash);
				texture.image = make_reference<target::GfxImage>(image != images.end() ? image->second : get_default_image(texture), allocator);
			}

			write_constants(techset, converted, [&](const dxil::cbuffer_field& field, shader_stage)
			{
				const auto value = constants.find(field.name);
				return value != constants.end() ? value->second : std::vector<float>{};
			}, allocator);
			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
			return name;
		}
	}

	std::string dump_sea(const Material* source, const std::map<std::string, std::vector<float>, std::less<>>& constants, const std::map<std::uint32_t, std::string>& images,
		const std::string_view pixel_shader)
	{
		const auto* asset = resolve(source);
		const auto name = "mc/" + xhash_name(asset->name);
		if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
		{
			return name;
		}

		load_donors();
		const std::string stock_techset = "mc/water_shore_flow_nonflat#e6142445"; // the sea of stock nuketown_x and biodome
		return dump_stock(asset, name, pixel_shader.empty() ? stock_techset : add_shaded_techset("mc/sea_cascades#e6142445", stock_techset, pixel_shader), constants, images);
	}

	std::string dump_coast(const Material* source, const std::map<std::string, std::vector<float>, std::less<>>& constants, const std::map<std::uint32_t, std::string>& images)
	{
		const auto* asset = resolve(source);
		const auto name = "wc/" + xhash_name(asset->name);
		if (mark_written(target::ASSET_TYPE_MATERIAL, name))
		{
			load_donors();
			dump_stock(asset, name, get_water_techset("wc/", asset), constants, images);
		}

		return name;
	}

	std::optional<wave_layers> read_wave_layers(const Material* source) // VS and PS of techset 7a47e6fab539e574
	{
		const auto* asset = source ? resolve(source) : nullptr;
		const auto* map = asset && asset->drawList == DRAW_LIST_WATER ? find_texture(asset, TEXTURE_SLOT_NORMAL_MAP_HI) : nullptr;
		const auto range = map ? find_constant_value<std::array<float, 4>>(asset, {}, "normalScaleLoHi") : std::nullopt;
		wave_layers layers{};
		std::array<float, 3> speeds{};
		const auto read = [&](const std::string_view name, const std::span<float> target)
		{
			const auto data = find_constant(asset, {}, name, shader_stage::vertex);
			std::memcpy(target.data(), data.data(), std::min(data.size(), target.size_bytes()));
			return data.size() >= target.size_bytes();
		};
		if (!range || !read("normalUVHi0", layers.coarse) || !read("normalUVHi1", layers.fine) || !read("normalUVScrollSpeed", speeds) || !layers.coarse[0] || !layers.coarse[1])
		{
			return {};
		}

		layers.map = map->image;
		layers.speed = speeds[2];
		layers.range = {(*range)[2], (*range)[3]};
		return layers;
	}

	std::string dump(const Material* source)
	{
		const auto* asset = resolve(source);
		if (is_sea(asset))
		{
			return sea::dump_material(asset);
		}

		return convert(asset, "mc/" + xhash_name(asset->name), get_donor_techset("mc/", asset, get_world_list(asset)));
	}

	std::string dump_thermal_screen(const Material* source)
	{
		const auto* asset = resolve(source);
		load_donors();
		return convert(asset, "mc/" + xhash_name(asset->name) + "_thermal", std::string(thermal_techset));
	}

	std::string dump_siege(const Material* source)
	{
		const auto* asset = resolve(source);
		load_donors();
		const auto list = get_world_list(asset);
		auto techset = list == world_list::trans ? find_donor_techset("mcs/", "lit_transparent", asset) : get_donor_techset("mcs/", asset, list);
		if (!donors.contains(techset))
		{
			techset = get_opaque_donor_techset("mcs/", asset);
		}

		return convert(asset, "mcs/" + xhash_name(asset->name), techset);
	}

	std::string dump_world(const Material* source)
	{
		const auto* asset = resolve(source);
		if (const auto layers = read_wave_layers(asset))
		{
			return sea::dump_coast(asset, *layers);
		}

		return convert(asset, "wc/" + xhash_name(asset->name), get_donor_techset("wc/", asset, get_world_list(asset)));
	}

	namespace
	{
		std::array<float, 3> get_layer_tint(const TerrainLayer& layer, const auto& average) // PS of techset 1af0f7edca66c347, soft light taken at the mean of the picture
		{
			std::array<float, 3> tint{layer.colorTint[0], layer.colorTint[1], layer.colorTint[2]};
			for (auto c = 0u; average && c < tint.size() && layer.flags & (TERRAIN_LAYER_FLAG_SOFT_LIGHT_TINT | TERRAIN_LAYER_FLAG_SOFT_LIGHT_COLOR); c++)
			{
				const auto picture = std::max((*average)[c], 0.001f);
				const auto is_swapped = (layer.flags & TERRAIN_LAYER_FLAG_SOFT_LIGHT_COLOR) != 0;
				const auto below = is_swapped ? tint[c] : picture;
				const auto above = is_swapped ? picture : tint[c];
				tint[c] = std::lerp(2.0f * above, 1.0f, below) * below / picture;
			}

			return tint;
		}
	}

	std::optional<std::array<float, 3>> get_layer_color(const TerrainLayer& layer)
	{
		const auto average = get_average_color(resolve(layer.material));
		const auto tint = get_layer_tint(layer, average);
		return average ? std::optional(std::array{(*average)[0] * tint[0], (*average)[1] * tint[1], (*average)[2] * tint[2]}) : std::nullopt;
	}

	std::string dump_terrain(const TerrainLayer& layer, const std::optional<std::array<float, 3>>& ground_color, const bool overlay)
	{
		const auto* asset = resolve(layer.material);
		load_donors();
		terrain_layers[asset] = &layer;
		const auto average = get_average_color(asset);
		const auto own = get_layer_tint(layer, average);
		auto& tint = terrain_tints[asset];
		tint = own;
		if (ground_color && average)
		{
			std::ranges::transform(*ground_color, *average, tint.begin(), [](const float ground, const float texture) { return std::min(ground / std::max(texture, 0.001f), 4.0f); });
		}

		ZONETOOL_INFO("terrain layer \"%s\": tint %g %g %g, %g %g %g of its own", xhash_name(asset->name).data(), tint[0], tint[1], tint[2], own[0], own[1], own[2]);
		const auto name = "wc/" + xhash_name(asset->name) + (overlay ? "_overlay" : "_terrain");
		const auto converted = convert(asset, name, overlay ? get_decal_techset("wc/", "lit_decal", asset) : get_opaque_donor_techset("wc/", asset)); // vertex alpha blend
		terrain_layers.erase(asset);
		terrain_tints.erase(asset);
		return converted;
	}

	bool is_terrain_grass(const Material* source) // the T9 vertex shader drops it off the grass layers
	{
		static std::unordered_map<const MaterialTechniqueSet*, bool> known;
		const auto* techset = resolve_techset(resolve(source));
		const auto [entry, added] = known.try_emplace(techset, false);
		const auto* program = added ? get_program(techset, 3, shader_stage::vertex) : nullptr;
		if (program && program->bytecode)
		{
			entry->second = std::ranges::contains(dxil::read_srv_names(program->bytecode, program->bytecodeSize), "terrainGrassMap");
		}

		return entry->second;
	}

	std::optional<std::array<float, 2>> read_ground_tint_height(const Material* source)
	{
		const auto* asset = resolve(source);
		return is_terrain_grass(asset) ? find_constant_value<std::array<float, 2>>(asset, read_material_instance(asset), "grassTerrainTintHeightOffsetAndRange") : std::nullopt;
	}

	void set_ground_blend(const Material* source, const image::ground_blend& blend)
	{
		ground_blends.try_emplace(resolve(source), blend);
	}

	std::string dump_cable()
	{
		static const Material asset{};
		load_donors();
		return convert(&asset, "wc/mtl_t9_cable", find_donor_techset("wc/", "lit", &asset), nullptr, image::dump_flat_color({0.02f, 0.02f, 0.02f}, 1.0f));
	}

	std::string dump_camo(const Material* source)
	{
		const auto* asset = resolve(source);
		const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
		if (!color)
		{
			return {};
		}

		if (!image::dump(color->image, get_semantic(TEXTURE_SLOT_COLOR_MAP)))
		{
			return {};
		}

		load_donors();
		find_plain_camo();
		return convert(asset, "mc/" + xhash_name(source->name) + "_camo", std::string(weapon_camo_techset), nullptr, xhash_name(color->image->name));
	}

	std::string dump_volume_decal(const Material* source, const float degrees)
	{
		const auto* asset = resolve(source);
		const auto techset = get_donor_techset("vd/", asset, world_list::decal);
		if (techset.empty())
		{
			return {};
		}

		const auto name = "vd/" + xhash_name(asset->name);
		if (degrees == 0.0f)
		{
			return convert(asset, name, techset);
		}

		const auto radians = degrees * std::numbers::pi_v<float> / 180.0f;
		const auto turned = add_patched_techset(techset, "_turned", [](const auto program, const auto&) { return shader_patch::turn_decal(program); });
		return convert(asset, std::format("{}_turn{}", name, std::lround(degrees * 10.0f)), turned, nullptr, {}, std::array{std::cos(radians), std::sin(radians)});
	}

	effect_settings get_effect_settings(const Material* source)
	{
		const auto* asset = resolve(source);
		effect_settings settings{};
		const auto* color = find_texture(asset, TEXTURE_SLOT_COLOR_MAP);
		const auto* ramp = find_texture(asset, TEXTURE_SLOT_EMISSIVE_RAMP);
		settings.has_ramp = color && ramp && find_texture(asset, TEXTURE_SLOT_ALBEDO_RAMP);
		settings.has_packed_glow = color && !settings.has_ramp && find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP) && image::is_hdr(color->image);
		if (settings.has_ramp || settings.has_packed_glow)
		{
			settings.peak = image::get_peak((settings.has_ramp ? ramp : color)->image);
		}

		settings.is_distortion = find_constant_value<float>(asset, {}, "distortionScale").has_value();
		return settings;
	}

	std::string dump_effect(const Material* source, const effect_sprite& sprite)
	{
		const auto* asset = resolve(source);
		const auto settings = get_effect_settings(asset);
		for (auto i = 0; sprite.whole_pictures && i < asset->textureCount; i++)
		{
			if (asset->textureTable[i].image)
			{
				image::keep_whole(xhash_name(asset->textureTable[i].image->name));
			}
		}

		const auto rows = sprite.shape == effect_shape::tracer ? std::max<std::uint32_t>(asset->textureAtlasRowCount, 1) : 1u; // BO3 draws all rows at once
		if (rows > 1 && !settings.has_ramp)
		{
			ZONETOOL_WARNING("material \"%s\": a tracer shows %u rows of its picture at once", xhash_name(asset->name).data(), rows);
		}

		std::string glow;
		if (settings.has_ramp)
		{
			glow = image::dump_ramp(find_texture(asset, TEXTURE_SLOT_COLOR_MAP)->image, find_texture(asset, TEXTURE_SLOT_ALBEDO_RAMP)->image,
				find_texture(asset, TEXTURE_SLOT_EMISSIVE_RAMP)->image, sprite.color, find_constant_value<float>(asset, {}, "gradientAlphaScale").value_or(1.0f),
				sprite.peak, get_semantic(TEXTURE_SLOT_COLOR_MAP), sprite.whole_pictures, rows).value_or("");
		}
		else if (settings.has_packed_glow)
		{
			glow = image::dump_packed_glow(find_texture(asset, TEXTURE_SLOT_COLOR_MAP)->image, find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP)->image, sprite.peak,
				get_semantic(TEXTURE_SLOT_COLOR_MAP), sprite.whole_pictures).value_or("");
		}

		load_donors();
		const auto is_cloud = sprite.shape == effect_shape::cloud;
		const auto is_line = sprite.shape == effect_shape::line || sprite.shape == effect_shape::tracer;
		const std::string kind = is_line ? "el/" : is_cloud && !settings.is_distortion ? "ec/" : "ei/";
		if (settings.is_distortion)
		{
			return convert(asset, kind + xhash_name(asset->name), is_line ? "el/effect_distortion#3236dcd6" : "ei/effect_distortion#2843f95a", &sprite);
		}

		const auto glows = !glow.empty() || find_texture(asset, TEXTURE_SLOT_EMISSIVE_MAP);
		auto name = kind + xhash_name(asset->name) + (glow.empty() ? std::string() : glow.substr(glow.rfind('_')));
		if (glows && sprite.hdr_scale)
		{
			name += std::format("_h{:x}", std::bit_cast<std::uint32_t>(*sprite.hdr_scale));
		}

		if (is_cloud && sprite.alpha_dissolve != 1.0f)
		{
			name += std::format("_d{:x}", std::bit_cast<std::uint32_t>(sprite.alpha_dissolve));
		}

		const auto has_tint = glows && !is_cloud && std::ranges::max(sprite.glow_tint) - std::ranges::min(sprite.glow_tint) > 0.002f; // clouds take only the alpha of a tint in T9
		if (has_tint)
		{
			name += std::format("_t{:02x}{:02x}{:02x}", std::lround(sprite.glow_tint[0] * 255.0f), std::lround(sprite.glow_tint[1] * 255.0f), std::lround(sprite.glow_tint[2] * 255.0f));
		}

		const std::string lit = is_line ? "el/effect_lit_blend#3236dcd6" : is_cloud ? "ec/effect_cloud_lit_blend#7503baf8" : "ei/effect_lit_blend#2843f95a";
		const std::string emissive = is_dusty_laser(asset, sprite) ? "el/effect_lit_scroll_emissive_blend_nocull#3236dcd6" : sprite.shape == effect_shape::tracer ? "el/effect_lit_emissive_blend_nocull#3236dcd6" : is_line ? "el/effect_lit_emissive_blend#3236dcd6"
			: is_cloud ? "ec/effect_cloud_lit_emissive_blend#7503baf8" : "ei/effect_lit_emissive_blend#2843f95a";
		return convert(asset, name, has_tint ? add_glow_tint_techset(emissive) : glows || !donors.contains(lit) ? emissive : lit, &sprite, glow);
	}

	std::string dump_effect_decal(const Material* source, const bool deferred) // stock: vd/ in the first slot, vdd/ in the second
	{
		const auto* asset = resolve(source);
		const std::string kind = deferred ? "vdd/" : "vd/";
		return convert(asset, kind + xhash_name(asset->name) + "_impact", std::format("{}lit_weapon_impact{}{}", kind,
			find_texture(asset, TEXTURE_SLOT_SPEC_COLOR_MAP) ? "_advanced" : "", deferred ? "#ec9dbdd0" : "#36ede2cf"));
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
