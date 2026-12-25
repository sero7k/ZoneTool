#include <std_include.hpp>
#include "effect_techset.hpp"
#include "techset.hpp"

#include <iw7_h1/assets/material/state_bits.hpp>

namespace zonetool::t7::converter::h1::effect_techset
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stage = zonetool::iw7::converter::h1;
		using stage::material::load_bits;

		struct converted
		{
			target::MaterialTechniqueSet* techset;
			const target::Material* stock;
		};

		std::unordered_map<std::string, std::optional<converted>> techsets;
		std::unordered_set<std::string> dumped_shaders;
		utils::memory::allocator memory;

		bool is_drawn(const std::int32_t index)
		{
			return index >= target::TECHNIQUE_UNLIT && index <= target::TECHNIQUE_EMISSIVE_SHADOW_DFOG;
		}

		bool is_shadow(const std::int32_t index)
		{
			return index == target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH || index == target::TECHNIQUE_BUILD_SHADOWMAP_COLOR;
		}

		std::span<target::MaterialShaderArgument> get_args(const target::MaterialPass& pass)
		{
			return {pass.args, static_cast<std::size_t>(pass.perPrimArgCount) + pass.perObjArgCount + pass.stableArgCount};
		}

		std::optional<std::uint32_t> find_code_row(const target::MaterialPass& pass, const std::uint16_t index)
		{
			for (const auto& arg : get_args(pass))
			{
				if (arg.type == target::MTL_ARG_CODE_CONST && (arg.shader & target::MTL_SHADER_STAGE_PIXEL) && arg.u.codeConst.index == index)
				{
					return arg.dest;
				}
			}

			return {};
		}

		std::uint32_t need_code_row(const target::MaterialPass& pass, const std::uint16_t index)
		{
			const auto row = find_code_row(pass, index);
			if (!row)
			{
				throw std::runtime_error(std::format("the stock effect technique has no code constant {}", index));
			}

			return *row;
		}

		std::uint32_t need_material_row(const target::MaterialPass& pass, const std::uint32_t name_hash)
		{
			for (const auto& arg : get_args(pass))
			{
				if (arg.type == target::MTL_ARG_MATERIAL_CONST && (arg.shader & target::MTL_SHADER_STAGE_PIXEL) && arg.u.nameHash == name_hash)
				{
					return arg.dest;
				}
			}

			throw std::runtime_error(std::format("the stock effect technique has no material constant {:x}", name_hash));
		}

		std::uint32_t need_slot(const target::MaterialPass& pass, const std::uint8_t type, const std::uint32_t value)
		{
			for (const auto& arg : get_args(pass))
			{
				if (arg.type == type && (arg.shader & target::MTL_SHADER_STAGE_PIXEL)
					&& (type == target::MTL_ARG_MATERIAL_TEXTURE ? arg.u.nameHash : arg.u.codeSampler) == value)
				{
					return arg.dest;
				}
			}

			throw std::runtime_error(std::format("the stock effect technique has no texture {:x}", value));
		}

		target::MaterialPass get_reflecting_pass(const look& look, const std::int32_t index)
		{
			auto name = look.stock;
			name.erase(name.find("_tab"), 4);
			const auto* stock = techset::get_zones().find_techset(name + "_fl");
			if (!stock || !stock->techniques[index])
			{
				throw std::runtime_error(std::format("H1 techset \"{}_fl\" has no technique {}", name, index));
			}

			return stock->techniques[index]->passArray[0];
		}

		bool adds_reflection(const look& look)
		{
			return look.reflection && look.stock.contains("_tab");
		}

		std::uint32_t find_free_texture(const target::MaterialPass& pass)
		{
			std::uint32_t slot = 0;
			for (const auto& arg : get_args(pass))
			{
				const auto is_texture = arg.type == target::MTL_ARG_CODE_TEXTURE || arg.type == target::MTL_ARG_MATERIAL_TEXTURE;
				slot = is_texture ? std::max<std::uint32_t>(slot, arg.dest + 1) : slot;
			}

			return slot;
		}

		target::MaterialShaderArgument make_arg(const std::uint8_t type, const std::uint32_t dest, const std::uint32_t name_hash)
		{
			target::MaterialShaderArgument arg{};
			arg.type = type;
			arg.shader = target::MTL_SHADER_STAGE_PIXEL;
			arg.dest = static_cast<std::uint16_t>(dest);
			arg.u.nameHash = name_hash;
			return arg;
		}

		void add_args(target::MaterialPass& pass, const std::vector<target::MaterialShaderArgument>& added)
		{
			const auto stock = get_args(pass);
			const auto first_count = static_cast<std::size_t>(pass.perPrimArgCount) + pass.perObjArgCount;
			std::vector<target::MaterialShaderArgument> stable(stock.begin() + first_count, stock.end());
			std::erase_if(stable, [](const target::MaterialShaderArgument& arg)
			{
				return (arg.type == target::MTL_ARG_MATERIAL_TEXTURE || arg.type == target::MTL_ARG_MATERIAL_SAMPLER) && arg.u.nameHash == specular_map;
			});
			stable.insert(stable.end(), added.begin(), added.end());
			std::ranges::stable_sort(stable, {}, [](const target::MaterialShaderArgument& arg)
			{
				const auto is_named = arg.type == target::MTL_ARG_MATERIAL_CONST || arg.type == target::MTL_ARG_MATERIAL_TEXTURE
					|| arg.type == target::MTL_ARG_MATERIAL_SAMPLER;
				return std::pair(arg.type, is_named ? arg.u.nameHash : 0u);
			});

			auto* args = memory.allocate_array<target::MaterialShaderArgument>(first_count + stable.size());
			std::copy_n(pass.args, first_count, args);
			std::ranges::copy(stable, args + first_count);
			pass.args = args;
			pass.stableArgCount = static_cast<std::uint8_t>(stable.size());
		}

		std::string read_shader(const std::int32_t type, const char* name)
		{
			const auto shader = techset::get_zones().find_shader(type, name);
			if (shader.empty())
			{
				throw std::runtime_error(std::format("shader \"{}\" is in no techsets zone", name));
			}

			return shader;
		}

		template <typename T>
		T* dump_shader(const std::string& name, std::string bytecode, void (*dump)(T*))
		{
			auto* reference = memory.allocate<T>();
			reference->name = memory.duplicate_string(name);
			if (dumped_shaders.insert(name).second)
			{
				T shader{};
				shader.name = reference->name;
				shader.prog.loadDef.program = reinterpret_cast<unsigned char*>(bytecode.data());
				shader.prog.loadDef.programSize = static_cast<std::uint32_t>(bytecode.size());
				dump(&shader);
			}

			return reference;
		}

		std::string make_name(const std::string_view stock, const std::string& suffix)
		{
			const auto extension = std::min(stock.size(), stock.find('.'));
			return std::format("{}{}{}", stock.substr(0, extension), suffix, stock.substr(extension));
		}

		std::string get_suffix(const look& look)
		{
			const std::pair<bool, char> flags[]
			{
				{look.srgb_color, 's'}, {look.mask, 'e'}, {look.mask && look.srgb_mask, 'm'}, {look.levels, 'l'}, {look.dissolve, 'd'}, {look.additive, 'a'},
				{look.reflection, 'r'}, {look.trail_fade, 't'},
			};

			std::string result = look.type == kind::flare ? "_t7f" : "_t7";
			for (const auto& [set, letter] : flags)
			{
				if (set)
				{
					result += letter;
				}
			}

			return look.particles ? std::format("{}{}of{}", result, look.particles, look.drawn_particles) : result;
		}

		void convert_sprite_pass(const look& look, const std::string& suffix, target::MaterialPass& pass, const std::int32_t index)
		{
			effect_shader::sprite_options options{};
			options.color_slot = need_slot(pass, target::MTL_ARG_MATERIAL_TEXTURE, color_map);
			options.hdr_row = need_code_row(pass, target::CONST_SRC_CODE_HDR_STAGE_PARMS);
			options.color_row = find_code_row(pass, target::CONST_SRC_CODE_PARTICLE_CLOUD_COLOR);
			options.srgb_color = look.srgb_color;
			options.srgb_mask = look.srgb_mask;
			options.levels = look.levels;
			options.dissolve = look.dissolve;
			options.additive = look.additive;
			options.trail_fade = look.trail_fade;

			std::vector<target::MaterialShaderArgument> added;
			auto free_texture = find_free_texture(pass);
			if (adds_reflection(look))
			{
				const auto example = get_reflecting_pass(look, index);
				options.reflection = effect_shader::reflection_options{free_texture, free_texture + 1, effect_shader::row_count,
					effect_shader::reflection_example{read_shader(target::ASSET_TYPE_PIXELSHADER, example.pixelShader->name),
						need_slot(example, target::MTL_ARG_MATERIAL_TEXTURE, reflection_probe)}};
				free_texture += 2;
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, options.reflection->normal_slot, normal_map));
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, options.reflection->cube_slot, reflection_probe));
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_CONST, options.reflection->row, reflection_parms));
				const auto vertex = effect_shader::make_reflecting_vertex(read_shader(target::ASSET_TYPE_VERTEXSHADER, pass.vertexShader->name));
				pass.vertexShader = dump_shader<target::MaterialVertexShader>(make_name(pass.vertexShader->name, "_t7r"), vertex, target::vertex_shader::dump);
			}
			else if (look.reflection)
			{
				options.reflection = effect_shader::reflection_options{need_slot(pass, target::MTL_ARG_MATERIAL_TEXTURE, normal_map),
					need_slot(pass, target::MTL_ARG_MATERIAL_TEXTURE, reflection_probe), need_material_row(pass, reflection_parms)};
			}

			if (look.mask)
			{
				options.mask_slot = free_texture;
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, *options.mask_slot, emissive_map));
			}

			const auto stock = read_shader(target::ASSET_TYPE_PIXELSHADER, pass.pixelShader->name);
			const auto is_flare = look.type == kind::flare;
			if (!is_flare)
			{
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_CONST, effect_shader::row_look, effect_look));
				added.push_back(make_arg(target::MTL_ARG_MATERIAL_CONST, effect_shader::row_levels, effect_levels));
				pass.customBufferFlags |= target::CUSTOM_BUFFER_MATERIAL;
			}

			pass.pixelShader = dump_shader<target::MaterialPixelShader>(make_name(pass.pixelShader->name, suffix),
				is_flare ? effect_shader::make_flare(stock, options) : effect_shader::make_sprite(stock, options), target::pixel_shader::dump);
			if (look.particles)
			{
				const auto vertex = effect_shader::make_cloud_vertex(read_shader(target::ASSET_TYPE_VERTEXSHADER, pass.vertexShader->name),
					static_cast<float>(look.particles) / static_cast<float>(look.drawn_particles));
				pass.vertexShader = dump_shader<target::MaterialVertexShader>(make_name(pass.vertexShader->name, suffix), vertex, target::vertex_shader::dump);
			}
			add_args(pass, added);
		}

		void convert_distortion_pass(const look& look, const std::string& suffix, target::MaterialPass& pass, std::int32_t)
		{
			effect_shader::distortion_options options{};
			options.offset_slot = need_slot(pass, target::MTL_ARG_MATERIAL_TEXTURE, color_map);
			options.scene_slot = need_slot(pass, target::MTL_ARG_CODE_TEXTURE, target::TEXTURE_SRC_CODE_RESOLVED_POST_SUN);
			options.limits_row = need_code_row(pass, target::CONST_SRC_CODE_DISTORTION_SAMPLE_LIMITS_PS);
			options.target_size_row = (pass.stableArgSize + sizeof(vec4_t) - 1) / sizeof(vec4_t);
			options.srgb_offset = look.srgb_color;

			auto size = make_arg(target::MTL_ARG_CODE_CONST, options.target_size_row, 0);
			size.u.codeConst.index = target::CONST_SRC_CODE_RENDER_TARGET_SIZE;
			size.u.codeConst.rowCount = 1;
			pass.stableArgSize = static_cast<std::uint16_t>((options.target_size_row + 1) * sizeof(vec4_t));

			const auto pixel = effect_shader::make_distortion(read_shader(target::ASSET_TYPE_PIXELSHADER, pass.pixelShader->name), options);
			pass.pixelShader = dump_shader<target::MaterialPixelShader>(make_name(pass.pixelShader->name, suffix), pixel, target::pixel_shader::dump);
			const auto vertex = effect_shader::make_distortion_vertex(read_shader(target::ASSET_TYPE_VERTEXSHADER, pass.vertexShader->name));
			pass.vertexShader = dump_shader<target::MaterialVertexShader>(make_name(pass.vertexShader->name, "_t7"), vertex, target::vertex_shader::dump);
			add_args(pass, {size, make_arg(target::MTL_ARG_MATERIAL_CONST, effect_shader::row_look, effect_look)});
		}

		target::MaterialTechnique* convert_technique(const look& look, const std::string& suffix, const target::MaterialTechnique* stock, const std::int32_t index)
		{
			const auto size = sizeof(target::MaterialTechniqueHeader) + sizeof(target::MaterialPass) * stock->hdr.passCount;
			auto* technique = reinterpret_cast<target::MaterialTechnique*>(memory.allocate_array<std::uint8_t>(size));
			std::memcpy(technique, stock, size);
			technique->hdr.name = memory.duplicate_string(stock->hdr.name + suffix);
			for (auto i = 0; i < technique->hdr.passCount; i++)
			{
				(look.type == kind::distortion ? convert_distortion_pass : convert_sprite_pass)(look, suffix, technique->passArray[i], index);
			}

			return technique;
		}

		converted convert_techset(const look& look, const std::string& name)
		{
			auto& zones = techset::get_zones();
			const auto* stock = zones.find_techset(look.stock);
			const auto* material = zones.find_material(look.stock);
			if (!stock || !material)
			{
				throw std::runtime_error(std::format("H1 techset \"{}\" is missing", look.stock));
			}

			auto* result = memory.allocate<target::MaterialTechniqueSet>();
			*result = *stock;
			result->name = memory.duplicate_string(name);
			std::unordered_map<const target::MaterialTechnique*, target::MaterialTechnique*> techniques;
			for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
			{
				const auto* technique = stock->techniques[i];
				const auto keeps_stock = look.type == kind::distortion && i == target::TECHNIQUE_UNLIT;
				if (!technique || is_shadow(i))
				{
					result->techniques[i] = nullptr;
				}
				else if (is_drawn(i) && !keeps_stock)
				{
					auto& entry = techniques[technique];
					entry = entry ? entry : convert_technique(look, get_suffix(look), technique, i);
					result->techniques[i] = entry;
				}
			}

			zones.dump_shaders(stock);
			target::techset::dump(result);
			return {result, material};
		}

		const converted* find(const look& look)
		{
			const auto name = look.stock + get_suffix(look);
			const auto [entry, inserted] = techsets.try_emplace(name);
			if (inserted)
			{
				try
				{
					entry->second = convert_techset(look, name);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("Effect techset \"%s\": %s", name.data(), e.what());
				}
			}

			return entry->second ? &*entry->second : nullptr;
		}

		constexpr std::uint32_t premultiplied_blend = (target::GFXS_BLEND_ONE << target::GFXS3_SRCBLEND_RGB_SHIFT)
			| (target::GFXS_BLEND_INVSRCALPHA << target::GFXS3_DSTBLEND_RGB_SHIFT) | (target::GFXS_BLENDOP_ADD << target::GFXS3_BLENDOP_RGB_SHIFT);

		std::vector<load_bits> convert_states(const look& look, const values& values, const converted& techset, target::Material* material)
		{
			std::vector<load_bits> result;
			std::ranges::fill(material->stateBitsEntry, static_cast<unsigned char>(0xFF));
			for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
			{
				const auto* technique = techset.techset->techniques[i];
				if (!technique)
				{
					continue;
				}

				const auto entry = techset.stock->stateBitsEntry[i];
				if (entry == 0xFF || entry + technique->hdr.passCount > techset.stock->stateBitsCount)
				{
					throw std::runtime_error(std::format("the stock material has no state for technique {}", i));
				}

				std::vector<load_bits> run;
				for (auto pass = 0; pass < technique->hdr.passCount; pass++)
				{
					auto state = std::to_array(techset.stock->stateBitsTable[entry + pass].loadBits);
					if (is_drawn(i))
					{
						if (look.type != kind::distortion)
						{
							auto& blend = state[target::GFXS_RAWBITS_BLEND_INDEX];
							blend = (blend & ~target::GFXS3_BLEND_RGB_MASK) | premultiplied_blend;
						}

						if (values.two_sided)
						{
							auto& cull = state[target::GFXS_RAWBITS_CULL_INDEX];
							cull = (cull & ~target::GFXS0_CULL_MASK) | target::GFXS0_CULL_NONE;
						}

						if (values.no_depth_test)
						{
							auto& depth = state[target::GFXS_RAWBITS_DEPTH_STENCIL_INDEX];
							depth = (depth & ~target::GFXS1_DEPTHTEST_MASK) | target::GFXS1_DEPTHTEST_DISABLE;
						}
					}
					run.push_back(state);
				}

				const auto found = std::ranges::search(result, run);
				material->stateBitsEntry[i] = static_cast<unsigned char>(found.begin() - result.begin());
				if (found.empty())
				{
					material->stateBitsEntry[i] = static_cast<unsigned char>(result.size());
					result.insert(result.end(), run.begin(), run.end());
				}
			}

			return result;
		}

		struct stage_rows
		{
			std::vector<std::uint16_t> registers; // one for each constant
			std::uint32_t size;

			bool operator==(const stage_rows&) const = default;
		};

		using buffer_layout = std::array<stage_rows, 2>; // vertex, pixel

		buffer_layout make_layout(const target::MaterialTechnique* technique, const std::vector<std::uint32_t>& constants)
		{
			buffer_layout layout;
			constexpr std::uint8_t stages[]{target::MTL_SHADER_STAGE_VERTEX, target::MTL_SHADER_STAGE_PIXEL};
			for (auto s = 0u; s < layout.size(); s++)
			{
				layout[s] = {std::vector<std::uint16_t>(constants.size(), 0xFFFF), 0};
				for (const auto& arg : get_args(technique->passArray[0]))
				{
					if (arg.type == target::MTL_ARG_MATERIAL_CONST && (arg.shader & stages[s]))
					{
						const auto index = std::ranges::find(constants, arg.u.nameHash) - constants.begin();
						layout[s].registers[index] = arg.dest;
						layout[s].size = std::max<std::uint32_t>(layout[s].size, (arg.dest + 1) * sizeof(vec4_t));
					}
				}
			}

			return layout;
		}

		void fill_rows(const stage_rows& layout, const target::MaterialConstantDef* constants, unsigned int& size, unsigned char*& data,
			unsigned int& offset_count, unsigned short*& offsets, utils::memory::allocator& allocator)
		{
			if (!layout.size)
			{
				return;
			}

			size = layout.size;
			data = allocator.allocate_array<unsigned char>(size);
			offset_count = static_cast<unsigned int>(layout.registers.size());
			offsets = allocator.allocate_array<unsigned short>(offset_count);
			for (auto i = 0u; i < offset_count; i++)
			{
				offsets[i] = 0xFFFF;
				if (layout.registers[i] != 0xFFFF)
				{
					offsets[i] = static_cast<unsigned short>(layout.registers[i] * sizeof(vec4_t));
					std::memcpy(data + offsets[i], constants[i].literal, sizeof(constants[i].literal));
				}
			}
		}

		std::vector<std::uint32_t> collect_names(const target::MaterialTechniqueSet* techset, const std::uint8_t type)
		{
			std::set<std::uint32_t> result;
			for (const auto* technique : techset->techniques)
			{
				for (const auto& arg : technique ? get_args(technique->passArray[0]) : std::span<target::MaterialShaderArgument>())
				{
					if (arg.type == type)
					{
						result.insert(arg.u.nameHash);
					}
				}
			}

			return {result.begin(), result.end()};
		}

		void write_constants(const values& values, const converted& techset, target::Material* material, utils::memory::allocator& allocator)
		{
			const auto names = collect_names(techset.techset, target::MTL_ARG_MATERIAL_CONST);
			material->constantCount = static_cast<unsigned char>(names.size());
			material->constantTable = allocator.allocate_array<target::MaterialConstantDef>(names.size());
			for (auto i = 0u; i < names.size(); i++)
			{
				const auto value = values.constants.find(names[i]);
				if (value == values.constants.end())
				{
					throw std::runtime_error(std::format("no value for the constant {:x}", names[i]));
				}

				auto& constant = material->constantTable[i];
				const auto stock_end = techset.stock->constantTable + techset.stock->constantCount;
				const auto stock = std::find_if(techset.stock->constantTable, stock_end, [&](const auto& entry) { return entry.nameHash == names[i]; });
				if (stock != stock_end)
				{
					constant = *stock;
				}
				else
				{
					std::ranges::copy(std::string_view(names[i] == effect_look ? "effectLook" : names[i] == effect_levels ? "effectLevels" : "reflParms").substr(0, sizeof(constant.name) - 1), constant.name);
				}

				constant.nameHash = names[i];
				std::ranges::copy(value->second, constant.literal);
			}

			std::vector<buffer_layout> layouts;
			std::ranges::fill(material->constantBufferIndex, static_cast<unsigned char>(0xFF));
			for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
			{
				const auto* technique = techset.techset->techniques[i];
				const auto layout = technique ? make_layout(technique, names) : buffer_layout{};
				if (!layout[0].size && !layout[1].size)
				{
					continue;
				}

				const auto found = std::ranges::find(layouts, layout);
				material->constantBufferIndex[i] = static_cast<unsigned char>(found - layouts.begin());
				if (found == layouts.end())
				{
					layouts.push_back(layout);
				}
			}

			material->constantBufferCount = static_cast<unsigned char>(layouts.size());
			material->constantBufferTable = allocator.allocate_array<target::MaterialConstantBufferDef>(layouts.size());
			for (auto i = 0u; i < layouts.size(); i++)
			{
				auto& buffer = material->constantBufferTable[i];
				fill_rows(layouts[i][0], material->constantTable, buffer.vsDataSize, buffer.vsData, buffer.vsOffsetDataSize, buffer.vsOffsetData, allocator);
				fill_rows(layouts[i][1], material->constantTable, buffer.psDataSize, buffer.psData, buffer.psOffsetDataSize, buffer.psOffsetData, allocator);
			}
		}

		void write_textures(const values& values, const converted& techset, target::Material* material, utils::memory::allocator& allocator)
		{
			const auto names = collect_names(techset.techset, target::MTL_ARG_MATERIAL_TEXTURE);
			material->textureCount = static_cast<unsigned char>(names.size());
			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(names.size());
			for (auto i = 0u; i < names.size(); i++)
			{
				const auto source = std::ranges::find(values.textures, names[i], &texture::name_hash);
				if (source == values.textures.end())
				{
					throw std::runtime_error(std::format("no image for the texture {:x}", names[i]));
				}

				auto& result = material->textureTable[i];
				result.nameHash = names[i];
				result.nameStart = names[i] == color_map ? 'c' : names[i] == normal_map ? 'n' : names[i] == reflection_probe ? 'r' : 'e';
				result.nameEnd = names[i] == reflection_probe ? 'e' : 'p';
				result.semantic = names[i] == reflection_probe ? target::TS_FUNCTION : target::TS_2D;
				const auto stock_end = techset.stock->textureTable + techset.stock->textureCount;
				const auto stock = std::find_if(techset.stock->textureTable, stock_end, [&](const auto& entry) { return entry.nameHash == names[i]; });
				if (stock != stock_end && (names[i] == normal_map || names[i] == reflection_probe))
				{
					result.nameStart = stock->nameStart;
					result.nameEnd = stock->nameEnd;
					result.semantic = stock->semantic;
				}

				result.samplerState = source->sampler_state;
				result.u.image = allocator.allocate<target::GfxImage>();
				result.u.image->name = allocator.duplicate_string(source->image);
				stage::add_csv_row("image", source->image, source->image.starts_with('$'));
			}
		}
	}

	bool dump(const look& look, const values& values)
	{
		const auto* techset = find(look);
		if (!techset)
		{
			return false;
		}

		utils::memory::allocator allocator;
		auto* material = allocator.allocate<target::Material>();
		material->info.name = allocator.duplicate_string(values.material);
		material->info.gameFlags = techset->stock->info.gameFlags & ~target::MTL_GAMEFLAG_CASTS_SHADOW_MASK;
		material->info.sortKey = techset->stock->info.sortKey;
		material->info.renderFlags = techset->stock->info.renderFlags;
		material->info.textureAtlasColumnCount = values.atlas_columns;
		material->info.textureAtlasRowCount = values.atlas_rows;
		material->info.textureAtlasFrameBlend = values.frame_blend;
		material->stateFlags = techset->stock->stateFlags & (values.two_sided ? ~target::STATE_FLAG_CULL_MASK : 0xFF);
		material->cameraRegion = techset->stock->cameraRegion;
		material->materialType = techset->stock->materialType;
		material->assetFlags = techset->stock->assetFlags;
		material->techniqueSet = techset->techset;
		const auto states = convert_states(look, values, *techset, material);
		write_textures(values, *techset, material, allocator);
		write_constants(values, *techset, material, allocator);

		target::material::dump(material);
		stage::material::dump_statebits_map(techset->techset->name, values.material, states);
		stage::add_csv_row("techset", techset->techset->name);
		stage::add_csv_row("material", values.material);
		return true;
	}

	void clear()
	{
		techsets.clear();
		dumped_shaders.clear();
		memory.clear();
	}
}
