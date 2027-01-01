#include <std_include.hpp>
#include "techset.hpp"
#include "shader/gbuffer_program.hpp"

namespace zonetool::h1::converter::t7::techset
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto motion_technique = 4u;
		constexpr auto material_buffer = 3u;
		constexpr auto fresnel_table_hash = 0xCD7DF742u;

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

		shader::surface_program read_surface(const Material* material, const MaterialPass& pass)
		{
			const auto& definition = pass.pixelShader->prog.loadDef;
			shader::surface_program surface{{reinterpret_cast<const char*>(definition.program), definition.programSize}};
			surface.material_buffer = material_buffer;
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
				else if (arg.type == MTL_ARG_MATERIAL_TEXTURE && arg.u.nameHash == fresnel_table_hash)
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
				else if (arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == CONST_SRC_CODE_LIGHTING_LOOKUP_SCALE)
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

		template <typename T>
		T* make_shader(const T* stock, const std::string& name, const std::string& program, utils::memory::allocator& allocator)
		{
			auto* shader = allocator.allocate<T>();
			*shader = *stock;
			shader->name = allocator.duplicate_string(name);
			shader->extraDef = nullptr;
			auto& definition = shader->prog.loadDef;
			definition.program = allocator.allocate_array<target::byte>(program.size());
			std::memcpy(definition.program, program.data(), program.size());
			definition.programSize = static_cast<target::uint>(program.size());
			definition.microCodeCrc = 0;
			return shader;
		}

		template <typename T>
		std::string get_program(const T* shader)
		{
			return {reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize};
		}

		void set_args(target::MaterialDrawMethod& method, const MaterialPass& pass, const dxbc::resource_usage& usage, converted_techset& result, utils::memory::allocator& allocator)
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

			for (const auto slot : usage.textures)
			{
				const auto name_hash = find_name_hash(pass, MTL_ARG_MATERIAL_TEXTURE, slot);
				add(target::MTL_ARG_MATERIAL_PIXEL_TEXTURE, slot, name_hash);
				result.textures.insert(name_hash);
			}

			for (const auto slot : usage.samplers)
			{
				add(target::MTL_ARG_MATERIAL_PIXEL_SAMPLER, slot, find_name_hash(pass, MTL_ARG_MATERIAL_SAMPLER, slot));
			}

			for (const auto& arg : std::span(method.args, method.stableArgCount))
			{
				if (arg.type >= target::MTL_ARG_CODE_VERTEX_CONST)
				{
					args.push_back(arg);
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

		void convert(stored_techset& stored, const Material* material, const stock::shell& shell, const std::string& name)
		{
			const auto* technique = material->techniqueSet->techniques[TECHNIQUE_LIT];
			if (!technique || technique->hdr.passCount != 1 || !technique->passArray[0].pixelShader || !technique->passArray[0].pixelShader->prog.loadDef.program)
			{
				throw std::runtime_error("no lit technique of one pass");
			}

			const auto& pass = technique->passArray[0];
			const auto surface = read_surface(material, pass);
			auto& allocator = stored.allocator;
			converted_techset result{name, shell};
			stored.techset = *shell.techset;
			stored.techset.name = allocator.duplicate_string(name);
			for (auto i = 0u; i < std::size(stored.techset.techniques); i++)
			{
				const auto* source = shell.techset->techniques[i];
				if (!source || i > motion_technique) // TODO: unlit, thermal and debug techniques
				{
					stored.techset.techniques[i] = nullptr;
					continue;
				}

				auto* converted = allocator.allocate<target::MaterialTechnique>();
				*converted = *source;
				converted->name = allocator.duplicate_string(std::format("{}.{}", name, i));
				stored.techset.techniques[i] = converted;
				for (auto k = 0u; k < std::size(converted->drawMethods); k++)
				{
					auto& method = converted->drawMethods[k];
					if (i != target::TECHNIQUE_GBUFFER && i != motion_technique)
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

					const auto vertex = shader::add_vertex_color(get_program(method.vertexShader));
					const auto pixel = shader::make_gbuffer_program(surface, get_program(method.pixelShader), vertex);
					method.vertexShader = make_shader(method.vertexShader, std::format("{}_{}_{}_vs", name, i, k), vertex.program, allocator);
					method.pixelShader = make_shader(method.pixelShader, std::format("{}_{}_{}_ps", name, i, k), pixel.program, allocator);
					set_args(method, pass, pixel.usage, result, allocator);
					if (const auto rows = pixel.usage.rows.find(0); rows != pixel.usage.rows.end())
					{
						result.constant_rows = std::max(result.constant_rows, *rows->second.rbegin() + 1);
					}
				}
			}

			stored.result = std::move(result);
		}

		bool has_alpha_test(const Material* material)
		{
			const auto entry = material->stateBitsEntry[TECHNIQUE_LIT];
			return entry != 0xFF && !(material->stateBitsTable[entry].loadBits[GFXS_RAWBITS_CULL_INDEX] & GFXS0_ATEST_DISABLE);
		}
	}

	std::string_view get_prefix(const mesh_kind kind)
	{
		return kind == mesh_kind::world ? "wc/" : kind == mesh_kind::skinned ? "mcs/" : "mc/";
	}

	const converted_techset* find(const Material* material, const mesh_kind kind)
	{
		const auto tested = has_alpha_test(material);
		const std::string source = material->techniqueSet && material->techniqueSet->name ? material->techniqueSet->name : "";
		const auto hash = kind == mesh_kind::world ? "#882572b8" : kind == mesh_kind::skinned ? "#3713e906" : "#e6142445";
		const auto name = std::format("{}h1_{}{}{}", get_prefix(kind), source, tested ? "_atest" : "", hash);
		const auto [entry, is_new] = techsets.try_emplace(name);
		if (is_new)
		{
			const auto shell_name = std::format("{}{}{}", get_prefix(kind), tested ? "lit_alphatest_plus" : "lit_plus", hash);
			try
			{
				const auto shell = stock::find_shell(shell_name);
				if (!shell || source.empty())
				{
					throw std::runtime_error(std::format("no BO3 techset {}", shell_name));
				}

				convert(entry->second, material, *shell, name);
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
