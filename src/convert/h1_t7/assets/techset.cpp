#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "image.hpp"
#include "layer_data.hpp"
#include "techset.hpp"
#include "shader/gbuffer_program.hpp"

namespace zonetool::h1::converter::t7::techset
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto motion_technique = 4u;
		constexpr auto material_buffer = 3u;

		struct stored_techset
		{
			std::optional<converted_techset> result;
			target::MaterialTechniqueSet techset;
			utils::memory::allocator allocator;
			bool is_written;
		};

		std::map<std::string, stored_techset> techsets;

		std::span<const MaterialShaderArgument> get_args(const MaterialPass& pass)
		{
			return {pass.args, static_cast<std::size_t>(pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount)};
		}

		std::uint32_t get_buffer(const MaterialPass& pass, const std::size_t index)
		{
			return index < pass.perPrimArgCount ? 0u : index < static_cast<std::size_t>(pass.perPrimArgCount + pass.perObjArgCount) ? 1u : 2u;
		}

		bool is_normal_map(const Material* material, const std::uint32_t name_hash)
		{
			return std::ranges::any_of(std::span(material->textureTable, material->textureCount), [name_hash](const MaterialTextureDef& texture)
			{
				return texture.nameHash == name_hash && texture.semantic == TS_NORMAL_MAP;
			});
		}

		MaterialTechniqueType get_technique(const Material* material)
		{
			return material->techniqueSet->techniques[TECHNIQUE_LIT] ? TECHNIQUE_LIT : TECHNIQUE_UNLIT;
		}

		shader::surface_blend get_blend(const Material* material)
		{
			const auto technique = get_technique(material);
			const auto entry = material->stateBitsEntry[technique];
			if (entry == 0xFF)
			{
				throw std::runtime_error("no state for its technique");
			}

			const auto bits = material->stateBitsTable[entry].loadBits[GFXS_RAWBITS_BLEND_INDEX];
			const auto operation = (bits & GFXS3_BLENDOP_RGB_MASK) >> GFXS3_BLENDOP_RGB_SHIFT;
			const auto from = (bits & GFXS3_SRCBLEND_RGB_MASK) >> GFXS3_SRCBLEND_RGB_SHIFT;
			const auto to = (bits & GFXS3_DSTBLEND_RGB_MASK) >> GFXS3_DSTBLEND_RGB_SHIFT;
			if (technique == TECHNIQUE_LIT && operation == GFXS_BLENDOP_DISABLED)
			{
				return shader::surface_blend::solid;
			}

			if (technique == TECHNIQUE_LIT && operation == GFXS_BLENDOP_ADD && to == GFXS_BLEND_INVSRCALPHA && (from == GFXS_BLEND_ONE || from == GFXS_BLEND_SRCALPHA))
			{
				return from == GFXS_BLEND_ONE ? shader::surface_blend::premultiplied : shader::surface_blend::alpha;
			}

			if (technique == TECHNIQUE_LIT && operation == GFXS_BLENDOP_ADD && from == GFXS_BLEND_ONE && to == GFXS_BLEND_ONE)
			{
				return shader::surface_blend::additive; // TODO: specular
			}

			const auto is_product = (from == GFXS_BLEND_ZERO && to == GFXS_BLEND_SRCCOLOR) || (from == GFXS_BLEND_DESTCOLOR && to == GFXS_BLEND_ZERO);
			if (operation == GFXS_BLENDOP_ADD && is_product)
			{
				return shader::surface_blend::multiply;
			}

			if (operation == GFXS_BLENDOP_ADD && from == GFXS_BLEND_DESTCOLOR && to == GFXS_BLEND_SRCCOLOR)
			{
				return shader::surface_blend::lighten;
			}

			throw std::runtime_error(std::format("no G-buffer blend for technique {} with the state {:X}", static_cast<std::uint32_t>(technique), bits));
		}

		const char* get_blend_suffix(const shader::surface_blend blend)
		{
			switch (blend)
			{
			case shader::surface_blend::solid: return "_decalo";
			case shader::surface_blend::premultiplied: return "_decal";
			case shader::surface_blend::alpha: return "_decala";
			case shader::surface_blend::multiply: return "_decalm";
			case shader::surface_blend::lighten: return "_decall";
			case shader::surface_blend::additive: return "_decalp";
			default: return "";
			}
		}

		void scale_ground_color(target::MaterialTechnique* technique, const shader::surface_blend blend, utils::memory::allocator& allocator)
		{
			auto* state = allocator.allocate<target::GfxStateMap>();
			*state = *technique->stateMap;
			state->blend[0].rgbSrc = blend == shader::surface_blend::lighten ? GFXS_BLEND_DESTCOLOR : GFXS_BLEND_ZERO;
			state->blend[0].rgbDst = GFXS_BLEND_SRCCOLOR;
			state->blend[1].writeMask = 0;
			state->blend[2].writeMask = 0;
			technique->stateMap = state;
		}

		bool is_reflection_constant(const std::uint32_t index)
		{
			return index == CONST_SRC_CODE_RENDER_TARGET_SIZE || index == CONST_SRC_CODE_PREV_EYEPOSITION_TRANSFORM || index == CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_PARAMETERS
				|| (index >= CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0 && index <= CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R3);
		}

		shader::surface_kind get_kind(const MaterialTechnique* technique)
		{
			const std::string_view name = technique->hdr.name;
			const std::string_view program = technique->passArray[0].pixelShader->name;
			return program.contains("_amb_") ? shader::surface_kind::ambient : program.starts_with("ocean_") ? shader::surface_kind::water
				: name.starts_with("vertcol_") || name.starts_with("effect_") ? shader::surface_kind::unlit : shader::surface_kind::lit;
		}

		bool has_finished_color(const shader::surface_kind kind)
		{
			return kind == shader::surface_kind::unlit || kind == shader::surface_kind::water;
		}

		shader::surface_program read_surface(const Material* material, const MaterialPass& pass, const shader::surface_blend blend, const shader::surface_kind kind)
		{
			const auto& definition = pass.pixelShader->prog.loadDef;
			shader::surface_program surface{{reinterpret_cast<const char*>(definition.program), definition.programSize}};
			surface.material_buffer = material_buffer;
			surface.blend = blend;
			surface.kind = kind;
			if (pass.customSamplerFlags & CUSTOM_SAMPLER_FLAG_USE_REFLECTION_PROBE)
			{
				surface.light_textures.emplace(1, shader::light_texture::probe);
			}

			if (pass.customSamplerFlags & CUSTOM_SAMPLER_FLAG_USE_LIGHTMAP_PRIMARY)
			{
				surface.light_textures.emplace(2, shader::light_texture::lightmap);
			}

			if (pass.customSamplerFlags & CUSTOM_SAMPLER_FLAG_USE_LIGHTMAP_SECONDARY)
			{
				surface.light_textures.emplace(3, shader::light_texture::lightmap);
			}

			const auto args = get_args(pass);
			for (auto i = std::size_t{0}; i < args.size(); i++)
			{
				const auto& arg = args[i];
				if (!(arg.shader & MTL_SHADER_STAGE_PIXEL))
				{
					continue;
				}

				if (arg.type == MTL_ARG_CODE_TEXTURE && arg.u.codeSampler == TEXTURE_SRC_CODE_MODEL_LIGHTING)
				{
					surface.light_textures.emplace(arg.dest, shader::light_texture::light_grid);
				}
				else if (arg.type == MTL_ARG_CODE_TEXTURE && arg.u.codeSampler == TEXTURE_SRC_CODE_SSR_BUFFER)
				{
					surface.light_textures.emplace(arg.dest, shader::light_texture::screen_reflection);
				}
				else if (arg.type == MTL_ARG_CODE_TEXTURE && arg.u.codeSampler == TEXTURE_SRC_CODE_FLOATZ) // TODO: shallow water
				{
					surface.light_textures.emplace(arg.dest, shader::light_texture::scene_depth);
				}
				else if (arg.type == MTL_ARG_MATERIAL_TEXTURE && arg.u.nameHash == fresnel_table_hash && kind != shader::surface_kind::water)
				{
					surface.light_textures.emplace(arg.dest, shader::light_texture::fresnel_table);
				}
				else if (arg.type == MTL_ARG_MATERIAL_TEXTURE && is_normal_map(material, arg.u.nameHash))
				{
					surface.normal_textures.insert(arg.dest);
				}
				else if (arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == CONST_SRC_CODE_SCRIPT_PARMS) // gray picture, off
				{
					surface.code_constants.emplace(std::pair(get_buffer(pass, i), arg.dest), dxbc::float_row(0.0f, 0.0f, 0.0f, 0.0f));
				}
				else if (arg.type == MTL_ARG_CODE_CONST && (arg.u.codeConst.index == CONST_SRC_CODE_LIGHTING_LOOKUP_SCALE || arg.u.codeConst.index == CONST_SRC_CODE_HDR_STAGE_PARMS || (arg.u.codeConst.index == CONST_SRC_CODE_ZNEAR && kind == shader::surface_kind::water))) // TODO: r_unlitSurfaceHDRScalar
				{
					surface.code_constants.emplace(std::pair(get_buffer(pass, i), arg.dest), dxbc::float_row(1.0f, 1.0f, 1.0f, 1.0f));
				}
				else if (arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == CONST_SRC_CODE_GAMETIME && has_finished_color(kind))
				{
					surface.time_constants.emplace(get_buffer(pass, i), arg.dest);
				}
				else if (arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == CONST_SRC_CODE_TESSELLATION_PARMS) // TODO: height maps, w scales the parallax step
				{
					surface.code_constants.emplace(std::pair(get_buffer(pass, i), arg.dest), dxbc::float_row(0.0f, 0.0f, 0.0f, 0.0f));
				}
				else if (arg.type == MTL_ARG_CODE_CONST && is_reflection_constant(arg.u.codeConst.index)) // the reflection picture is black, any value will do
				{
					surface.code_constants.emplace(std::pair(get_buffer(pass, i), arg.dest), dxbc::float_row(1.0f, 1.0f, 1.0f, 1.0f));
				}
			}

			return surface;
		}

		std::uint32_t find_name_hash(const MaterialPass& pass, const MaterialShaderArgumentType type, const std::uint32_t slot)
		{
			for (const auto& arg : get_args(pass))
			{
				if (arg.type == type && (arg.shader & MTL_SHADER_STAGE_PIXEL) && arg.dest == slot)
				{
					return arg.u.nameHash;
				}
			}

			throw std::runtime_error(std::format("the surface reads the slot {} without a material argument", slot));
		}

		std::uint32_t find_sampler_hash(const MaterialPass& pass, const std::uint32_t slot)
		{
			const auto is_engine_sampler = std::ranges::any_of(get_args(pass), [slot](const MaterialShaderArgument& arg)
			{
				return arg.type == MTL_ARG_CODE_SAMPLER && (arg.shader & MTL_SHADER_STAGE_PIXEL) && arg.dest == slot;
			});
			return find_name_hash(pass, is_engine_sampler ? MTL_ARG_MATERIAL_TEXTURE : MTL_ARG_MATERIAL_SAMPLER, slot);
		}

		void set_args(target::MaterialDrawMethod& method, const MaterialPass& pass, const shader::gbuffer_program& program, converted_techset& result, utils::memory::allocator& allocator)
		{
			std::vector<target::MaterialShaderArgument> args;
			const auto add = [&args](const std::uint16_t type, const std::uint32_t slot, const std::uint32_t name_hash)
			{
				target::MaterialShaderArgument arg{};
				arg.type = type;
				arg.location = static_cast<std::uint16_t>(slot);
				arg.size = 1;
				arg.u.nameHash = name_hash;
				args.push_back(arg);
			};

			for (const auto slot : program.usage.textures)
			{
				if (slot == program.ground_slot || (program.texture_slots && !program.texture_slots->contains(slot)))
				{
					continue;
				}

				const auto name_hash = find_name_hash(pass, MTL_ARG_MATERIAL_TEXTURE, program.texture_slots ? program.texture_slots->at(slot) : slot);
				add(target::MTL_ARG_MATERIAL_PIXEL_TEXTURE, slot, name_hash);
				result.textures.insert(name_hash);
			}

			for (const auto slot : program.usage.samplers)
			{
				if (!program.sampler_slots || program.sampler_slots->contains(slot))
				{
					add(target::MTL_ARG_MATERIAL_PIXEL_SAMPLER, slot, find_sampler_hash(pass, program.sampler_slots ? program.sampler_slots->at(slot) : slot));
				}
			}

			if (result.layers)
			{
				add(target::MTL_ARG_MATERIAL_VERTEX_TEXTURE, shader::layer_picture_slot, image::hash_name(layer_data::picture_slot));
			}

			for (const auto& arg : std::span(method.args, method.stableArgCount))
			{
				if (arg.type < target::MTL_ARG_CODE_VERTEX_CONST)
				{
					continue;
				}

				args.push_back(arg);
				if (arg.type == target::MTL_ARG_CODE_PIXEL_TEXTURE && arg.location == 0 && program.ground_slot)
				{
					args.back().location = static_cast<std::uint16_t>(*program.ground_slot);
				}
			}

			std::ranges::stable_sort(args, [](const target::MaterialShaderArgument& a, const target::MaterialShaderArgument& b)
			{
				return a.type != b.type ? a.type < b.type : a.type < target::MTL_ARG_CODE_VERTEX_CONST && a.u.nameHash < b.u.nameHash;
			});
			method.stableArgCount = static_cast<target::byte>(args.size());
			method.args = allocator.allocate_array<target::MaterialShaderArgument>(args.size());
			std::ranges::copy(args, method.args);
		}

		std::map<std::string_view, std::uint32_t> get_stock_slots(const target::MaterialDrawMethod& method)
		{
			std::map<std::string_view, std::uint32_t> slots;
			for (const auto& [name, name_hash] : {std::pair("color", 0xA0AB1041u), std::pair("reveal", 0x199A03D3u), std::pair("normal", 0x59D30D0Fu), std::pair("gloss", 0x6D0A6C98u), std::pair("occlusion", 0x7176BF2u)})
			{
				const auto args = std::span(method.args, method.stableArgCount);
				const auto arg = std::ranges::find_if(args, [name_hash](const target::MaterialShaderArgument& value)
				{
					return value.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && value.u.nameHash == name_hash;
				});
				if (arg == args.end())
				{
					throw std::runtime_error(std::format("the stock glass has no {} picture", name));
				}

				slots.emplace(name, arg->location);
			}

			return slots;
		}

		void convert(stored_techset& stored, const Material* material, const stock::shell& shell, const shader::surface_blend blend, const std::optional<layer_data::layout>& layers, const std::string& name)
		{
			const auto* technique = material->techniqueSet->techniques[get_technique(material)];
			const auto is_followed_by_fog = technique && technique->hdr.passCount == 2 && technique->passArray[1].pixelShader && std::string_view(technique->passArray[1].pixelShader->name).contains("_fog_"); // BO3 adds its own
			if (!technique || (technique->hdr.passCount != 1 && !is_followed_by_fog) || !technique->passArray[0].pixelShader || !technique->passArray[0].pixelShader->prog.loadDef.program)
			{
				throw std::runtime_error("no surface technique of one pass");
			}

			const auto& pass = technique->passArray[0];
			const auto kind = get_kind(technique);
			auto surface = read_surface(material, pass, blend, kind);
			surface.layer_count = layers ? layers->uv_count : 0;
			const auto vertex_layers = layers ? std::optional(shader::vertex_layers{layers->uv_count, layers->turn_count, layers->has_weights, layers->get_texel_count(), layer_data::picture_width}) : std::nullopt;
			auto& allocator = stored.allocator;
			converted_techset result{name, shell};
			result.technique = get_technique(material);
			result.layers = layers.has_value();
			stored.techset = *shell.techset;
			result.is_glass = is_glass(material);
			if (result.is_glass && blend != shader::surface_blend::premultiplied && blend != shader::surface_blend::alpha && !(blend == shader::surface_blend::additive && has_finished_color(kind)))
			{
				throw std::runtime_error(std::format("no BO3 state for the glass blend {}", static_cast<std::uint32_t>(blend))); // TODO: additive glass
			}

			surface.lets_light_through = blend == shader::surface_blend::none && std::string_view(pass.pixelShader->name).contains("_sst_");
			result.lets_light_through = surface.lets_light_through;
			surface.glow_scale = result.is_glass && has_finished_color(kind) ? 1.0f / comworld::light_shape::bo3_light_scale : 0.0f;

			stored.techset.name = allocator.duplicate_string(name);
			for (auto i = 0u; i < std::size(stored.techset.techniques); i++)
			{
				const auto* source = shell.techset->techniques[i];
				const auto is_forward = result.is_glass && (i == target::TECHNIQUE_LIT || i == target::TECHNIQUE_LIT + 1); // and the one for sorted pixels
				if (!source || (i > motion_technique && !is_forward)) // TODO: unlit, thermal and debug techniques
				{
					stored.techset.techniques[i] = nullptr;
					continue;
				}

				auto* converted = allocator.allocate<target::MaterialTechnique>();
				*converted = *source;
				converted->name = allocator.duplicate_string(std::format("{}.{}", name, i));
				stored.techset.techniques[i] = converted;
				if (shader::scales_ground(blend) && i == target::TECHNIQUE_GBUFFER)
				{
					scale_ground_color(converted, blend, allocator);
				}

				for (auto k = 0u; k < std::size(converted->drawMethods); k++)
				{
					auto& method = converted->drawMethods[k];
					if (i != target::TECHNIQUE_GBUFFER && i != motion_technique && !is_forward)
					{
						for (const auto& arg : std::span(method.args, method.stableArgCount))
						{
							if (arg.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE)
							{
								result.textures.insert(arg.u.nameHash);
							}
						}

						continue;
					}

					if (!method.vertexShader || !method.pixelShader)
					{
						continue;
					}

					const auto vertex = shader::add_vertex_color(stock::get_program(method.vertexShader), vertex_layers);
					const auto pixel = is_forward ? shader::make_forward_program(surface, stock::get_program(method.pixelShader), vertex, get_stock_slots(method)) : shader::make_gbuffer_program(surface, stock::get_program(method.pixelShader), vertex);
					method.vertexShader = stock::make_shader(method.vertexShader, std::format("{}_{}_{}_vs", name, i, k), vertex.program, allocator);
					method.pixelShader = stock::make_shader(method.pixelShader, std::format("{}_{}_{}_ps", name, i, k), pixel.program, allocator);
					set_args(method, pass, pixel, result, allocator);
					if (const auto rows = pixel.usage.rows.find(0); rows != pixel.usage.rows.end())
					{
						for (const auto row : rows->second)
						{
							result.constant_rows = std::max(result.constant_rows, row == shader::leaf_row ? 0u : row + 1);
						}
					}
				}
			}

			stored.result = std::move(result);
		}

		bool is_two_sided(const Material* material)
		{
			const auto entry = material->stateBitsEntry[get_technique(material)];
			return entry != 0xFF && (material->stateBitsTable[entry].loadBits[GFXS_RAWBITS_CULL_INDEX] & GFXS0_CULL_MASK) == GFXS0_CULL_NONE;
		}

		void show_both_sides(target::MaterialTechniqueSet& techset, utils::memory::allocator& allocator)
		{
			for (auto* technique : techset.techniques)
			{
				if (technique && technique->stateMap)
				{
					auto* state = allocator.allocate<target::GfxStateMap>();
					*state = *technique->stateMap;
					state->primitive.cullMode = 0;
					technique->stateMap = state;
				}
			}
		}

		bool has_alpha_test(const Material* material)
		{
			const auto entry = material->stateBitsEntry[get_technique(material)];
			return entry != 0xFF && !(material->stateBitsTable[entry].loadBits[GFXS_RAWBITS_CULL_INDEX] & GFXS0_ATEST_DISABLE);
		}
	}

	std::string_view get_prefix(const mesh_kind kind)
	{
		return kind == mesh_kind::world ? "wc/" : kind == mesh_kind::skinned ? "mcs/" : "mc/";
	}

	bool has_constant_vertex_alpha(const Material* material)
	{
		const auto* technique = material->techniqueSet ? material->techniqueSet->techniques[get_technique(material)] : nullptr;
		const auto* vertex = technique && technique->hdr.passCount ? technique->passArray[0].vertexShader : nullptr;
		return vertex && vertex->prog.loadDef.program && shader::has_constant_alpha({reinterpret_cast<const char*>(vertex->prog.loadDef.program), vertex->prog.loadDef.programSize});
	}

	bool lies_on_ground(const Material* material)
	{
		if (material->cameraRegion != CAMERA_REGION_LIT_TRANS || !material->techniqueSet || !material->techniqueSet->techniques[get_technique(material)])
		{
			return false;
		}

		try
		{
			const auto blend = get_blend(material);
			return shader::scales_ground(blend) || blend == shader::surface_blend::solid;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	bool is_glass(const Material* material)
	{
		if (material->cameraRegion == CAMERA_REGION_LIT_TRANS)
		{
			return !lies_on_ground(material);
		}

		const auto* technique = material->cameraRegion == CAMERA_REGION_LIT_DECAL && material->techniqueSet ? material->techniqueSet->techniques[get_technique(material)] : nullptr;
		if (!technique || !technique->hdr.passCount || !technique->passArray[0].pixelShader || !has_finished_color(get_kind(technique)))
		{
			return false;
		}

		try
		{
			return get_blend(material) == shader::surface_blend::additive; // light of its own, the ground has no place for it
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	const converted_techset* find(const Material* material, const mesh_kind kind)
	{
		if (!material->techniqueSet || !material->techniqueSet->name)
		{
			return nullptr;
		}

		const std::string source = material->techniqueSet->name;
		const auto is_transparent = is_glass(material);
		const auto is_decal = !is_transparent && (material->cameraRegion == CAMERA_REGION_LIT_DECAL || lies_on_ground(material));
		auto blend = shader::surface_blend::none;
		if (is_decal || is_transparent)
		{
			try
			{
				blend = get_blend(material);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("blended \"%s\" is not converted: %s", material->name, e.what());
				return nullptr;
			}
		}

		const auto tested = !is_decal && !is_transparent && has_alpha_test(material);
		const auto hash = kind == mesh_kind::world ? "#882572b8" : kind == mesh_kind::skinned ? "#3713e906" : "#e6142445";
		const auto two_sided = is_two_sided(material);
		const auto name = std::format("{}h1_{}{}{}{}", get_prefix(kind), source, tested ? "_atest" : is_transparent ? blend == shader::surface_blend::alpha ? "_glassa" : blend == shader::surface_blend::additive ? "_glassp" : "_glass" : get_blend_suffix(blend), two_sided ? "_2s" : "", hash);
		const auto [entry, is_new] = techsets.try_emplace(name);
		if (is_new)
		{
			const auto shell_name = std::format("{}{}{}", get_prefix(kind), is_decal ? "lit_decal_plus" : is_transparent ? "lit_transparent_plus" : tested ? "lit_alphatest_plus" : "lit_plus", hash);
			try
			{
				const auto shell = stock::find_shell(shell_name);
				if (!shell)
				{
					throw std::runtime_error(std::format("no BO3 techset {}", shell_name));
				}

				const auto layers = kind == mesh_kind::world ? layer_data::get_layout(material) : std::nullopt;
				if (layers && tested)
				{
					throw std::runtime_error("layers with an alpha test, the depth pass has no uv");
				}

				convert(entry->second, material, *shell, blend, layers, name);
				if (two_sided)
				{
					show_both_sides(entry->second.techset, entry->second.allocator);
				}
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("techset \"%s\" is not converted: %s", name.data(), e.what());
			}
		}

		return entry->second.result ? &*entry->second.result : nullptr;
	}

	void dump(const converted_techset& techset)
	{
		auto& stored = techsets.at(techset.name);
		if (!std::exchange(stored.is_written, true))
		{
			write_asset(target::ASSET_TYPE_TECHNIQUE_SET, &stored.techset, techset.name);
		}
	}
}
