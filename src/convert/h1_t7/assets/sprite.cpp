#include <std_include.hpp>
#include "image.hpp"
#include "sprite.hpp"
#include "stock.hpp"
#include "shader/sprite_program.hpp"

namespace zonetool::h1::converter::t7::sprite
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto color_slot = 0xA0AB1041u;
		constexpr auto color_sampler = 0xB55F9AA9u;
		constexpr auto sampler_clamp_u = 0x20u;
		constexpr auto sampler_clamp_v = 0x80u;
		constexpr std::array techniques{6u, 7u}; // lit, and lit in sorted pixels

		struct stored_techset
		{
			target::MaterialTechniqueSet techset;
			utils::memory::allocator allocator;
		};

		std::map<std::string, stored_techset> techsets;

		const MaterialTechnique* get_technique(const Material* asset)
		{
			const auto* techset = asset->techniqueSet;
			const auto* technique = techset ? techset->techniques[TECHNIQUE_EMISSIVE] ? techset->techniques[TECHNIQUE_EMISSIVE] : techset->techniques[TECHNIQUE_UNLIT] : nullptr;
			if (!technique || technique->hdr.passCount != 1 || !technique->passArray[0].pixelShader || !technique->passArray[0].pixelShader->name)
			{
				throw std::runtime_error("no technique of one pass");
			}

			return technique;
		}

		bool is_additive(const Material* asset)
		{
			const auto entry = asset->stateBitsEntry[asset->techniqueSet->techniques[TECHNIQUE_EMISSIVE] ? TECHNIQUE_EMISSIVE : TECHNIQUE_UNLIT];
			if (entry == 0xFF)
			{
				throw std::runtime_error("no state for its technique");
			}

			const auto bits = asset->stateBitsTable[entry].loadBits[GFXS_RAWBITS_BLEND_INDEX];
			const auto operation = (bits & GFXS3_BLENDOP_RGB_MASK) >> GFXS3_BLENDOP_RGB_SHIFT;
			const auto from = (bits & GFXS3_SRCBLEND_RGB_MASK) >> GFXS3_SRCBLEND_RGB_SHIFT;
			const auto to = (bits & GFXS3_DSTBLEND_RGB_MASK) >> GFXS3_DSTBLEND_RGB_SHIFT;
			if (operation == GFXS_BLENDOP_ADD && from == GFXS_BLEND_ONE && to == GFXS_BLEND_ONE)
			{
				return true;
			}

			if (operation == GFXS_BLENDOP_ADD && from == GFXS_BLEND_SRCALPHA && to == GFXS_BLEND_INVSRCALPHA)
			{
				return false;
			}

			throw std::runtime_error(std::format("no sprite blend for the state {:X}", bits)); // TODO
		}

		shader::sprite_look get_look(const Material* asset)
		{
			const std::string_view program = get_technique(asset)->passArray[0].pixelShader->name;
			shader::sprite_look look{};
			look.is_additive = is_additive(asset);
			look.has_fog = program.contains("fog") && !program.contains("nofog");
			look.squares_alpha = program.contains("_ga_");
			look.is_linear = program.contains("_lcm_");
			look.dissolves = program.starts_with("disintegrate_");
			for (const auto* part : {"_fl_", "_uvd_", "_flow_", "_mask", "_tfa_", "_ct_", "_cso_", "_outdoor_"}) // TODO
			{
				if (program.contains(part))
				{
					ZONETOOL_WARNING("sprite \"%s\": its shader part \"%s\" is left out", asset->name, part);
				}
			}

			return look;
		}

		std::array<float, 4> get_constant(const Material* asset, const std::string_view name, const std::array<float, 4>& other)
		{
			for (const auto& constant : std::span(asset->constantTable, asset->constantCount))
			{
				if (std::string_view(constant.name, strnlen(constant.name, sizeof(constant.name))) == name.substr(0, sizeof(constant.name)))
				{
					return {constant.literal[0], constant.literal[1], constant.literal[2], constant.literal[3]};
				}
			}

			return other;
		}

		shader::sprite_constants get_constants(const Material* asset, const material::effect_light& light)
		{
			const std::string_view techset = asset->techniqueSet->name;
			shader::sprite_constants result{0.0f, light.glow_scale, 0.0f, 1.0f, 0.0f, 1.0f};
			if (techset.contains("_zf_"))
			{
				result.depth_scale = get_constant(asset, "featherParms", {})[0];
				result.depth_offset = techset.contains("_eo_") ? get_constant(asset, "eyeOffsetParms", {})[0] * result.depth_scale : 0.0f; // TODO: MWR moves the whole sprite
			}

			auto edge = std::array{1.0f, 1.0f, 1.0f, 1.0f}, facing = edge;
			if (techset.contains("_falloff_"))
			{
				const auto range = get_constant(asset, "falloffParms", {0.0f, 0.0f, 0.0f, 1.0f});
				result.falloff_scale = range[2];
				result.falloff_offset = range[3];
				facing = get_constant(asset, "falloffBeginColor", facing);
				edge = get_constant(asset, "falloffEndColor", edge);
			}

			const auto dissolve = get_constant(asset, "disintegrate", {1.0f, 0.0f, 0.0f, 0.0f});
			result.dissolve_opacity = dissolve[0];
			result.dissolve_fade = dissolve[1];
			for (auto i = 0; i < 4; i++)
			{
				result.color_range[i] = facing[i] - edge[i];
				result.edge_color[i] = edge[i];
			}

			std::ranges::copy(light.ambient, result.ambient_light);

			return result;
		}

		void set_args(target::MaterialDrawMethod& method, utils::memory::allocator& allocator)
		{
			auto args = std::vector(method.args, method.args + method.stableArgCount);
			std::erase_if(args, [](const target::MaterialShaderArgument& arg) { return arg.type == target::MTL_ARG_MATERIAL_PIXEL_TEXTURE && arg.u.nameHash != color_slot; });
			method.stableArgCount = static_cast<target::byte>(args.size());
			method.args = allocator.allocate_array<target::MaterialShaderArgument>(args.size());
			std::ranges::copy(args, method.args);
		}

		const char* dump_techset(const stock::shell& shell, const shader::sprite_look& look, const std::string& name)
		{
			const auto [entry, is_new] = techsets.try_emplace(name);
			auto& [techset, allocator] = entry->second;
			if (!is_new)
			{
				return techset.name;
			}

			auto converted = *shell.techset;
			std::ranges::fill(converted.techniques, nullptr); // TODO: shadow of the smoke
			for (const auto i : techniques)
			{
				if (!shell.techset->techniques[i])
				{
					continue;
				}

				auto* technique = allocator.allocate<target::MaterialTechnique>();
				*technique = *shell.techset->techniques[i];
				technique->name = allocator.duplicate_string(std::format("{}.{}", name, i));
				converted.techniques[i] = technique;
				for (auto k = 0u; k < std::size(technique->drawMethods); k++)
				{
					auto& method = technique->drawMethods[k];
					if (method.vertexShader && method.pixelShader)
					{
						method.pixelShader = stock::make_shader(method.pixelShader, std::format("{}_{}_{}_ps", name, i, k), shader::make_sprite_program(stock::get_program(method.pixelShader), look), allocator);
						set_args(method, allocator);
					}
				}
			}

			converted.name = allocator.duplicate_string(name);
			write_asset(target::ASSET_TYPE_TECHNIQUE_SET, &converted, name);
			techset = converted;
			return techset.name;
		}

		void set_picture(const Material* asset, const target::Material* shell, target::Material* converted, utils::memory::allocator& allocator)
		{
			const auto textures = std::span(asset->textureTable, asset->textureCount);
			const auto source = std::ranges::find(textures, color_slot, &MaterialTextureDef::nameHash);
			const auto picture = source != textures.end() ? image::dump(source->u.image) : std::string();
			const auto stock_textures = std::span(shell->textureTable, shell->textureCount);
			const auto slot = std::ranges::find(stock_textures, color_slot, &target::MaterialTextureDef::nameHash);
			if (picture.empty() || slot == stock_textures.end())
			{
				throw std::runtime_error("no picture");
			}

			converted->textureCount = 1;
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(1);
			*converted->textureTable = *slot;
			converted->textureTable->image = allocator.allocate<target::GfxImage>();
			converted->textureTable->image->name = allocator.duplicate_string(picture);

			const auto clamp = (source->samplerState & SAMPLER_CLAMP_U ? sampler_clamp_u : 0u) | (source->samplerState & SAMPLER_CLAMP_V ? sampler_clamp_v : 0u);
			converted->samplerTable = allocator.allocate_array<target::MaterialSamplerDef>(shell->samplerCount);
			std::copy_n(shell->samplerTable, shell->samplerCount, converted->samplerTable);
			for (auto& sampler : std::span(converted->samplerTable, shell->samplerCount))
			{
				if (sampler.nameHash == color_sampler)
				{
					sampler.samplerState = static_cast<target::GfxSamplerState>((source->samplerState & (SAMPLER_FILTER_MASK | SAMPLER_MIPMAP_MASK)) | clamp);
				}
			}
		}

		void set_constants(const shader::sprite_constants& constants, target::Material* converted, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(converted->constantBufferInfo.constantBuffers); i++)
			{
				if (std::ranges::find(techniques, i) == techniques.end())
				{
					converted->constantBufferInfo.constantBuffers[i] = {};
					continue;
				}

				for (auto& slot : converted->constantBufferInfo.constantBuffers[i].psStatic)
				{
					if (!slot)
					{
						continue;
					}

					const auto& stock = slot->data.loadDef;
					if (stock.initDataSize < sizeof(constants))
					{
						throw std::runtime_error("the stock sprite has too few constants");
					}

					auto* buffer = allocator.allocate<target::MaterialStaticConstantBuffer>();
					*buffer = *slot;
					buffer->name = converted->info.name;
					buffer->data.loadDef.initData = allocator.allocate_array<target::byte>(stock.initDataSize);
					std::memcpy(buffer->data.loadDef.initData, stock.initData, stock.initDataSize);
					std::memcpy(buffer->data.loadDef.initData, &constants, sizeof(constants));
					slot = buffer;
				}
			}
		}
	}

	std::string dump(const Material* asset, const material::effect_shape shape, const material::effect_light& light)
	{
		const auto is_trail = shape == material::effect_shape::tail;
		if (!is_trail && shape != material::effect_shape::sprite)
		{
			throw std::runtime_error("no sprite"); // TODO: clouds, marks
		}

		if (!asset->techniqueSet || !asset->techniqueSet->name)
		{
			throw std::runtime_error("no techset");
		}

		if (std::string_view(asset->techniqueSet->name).starts_with("distortion_"))
		{
			throw std::runtime_error("its picture holds directions, not colors"); // TODO: ei/effect_distortion of BO3
		}

		const std::string prefix = is_trail ? "el/" : "ei/";
		const std::string hash = is_trail ? "#3236dcd6" : "#2843f95a";
		const auto name = std::format("{}{}_l{:x}_g{:x}", prefix, asset->name, image::hash_name(std::format("{} {} {}", light.ambient[0], light.ambient[1], light.ambient[2])), std::bit_cast<std::uint32_t>(light.glow_scale));
		const auto look = get_look(asset);
		const auto shell = stock::find_shell(std::format("{}effect_lit_emissive_blend{}", prefix, hash));
		if (!shell)
		{
			throw std::runtime_error("no BO3 sprite techset");
		}

		if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
		{
			return name;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::Material>();
		*converted = *shell->material;
		converted->info.name = allocator.duplicate_string(name);
		converted->info.textureAtlasRowCount = std::max<std::uint8_t>(asset->info.textureAtlasRowCount, 1);
		converted->info.textureAtlasColumnCount = std::max<std::uint8_t>(asset->info.textureAtlasColumnCount, 1);
		converted->enemyMaterial = nullptr;
		set_picture(asset, shell->material, converted, allocator);
		set_constants(get_constants(asset, light), converted, allocator);
		converted->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
		converted->techniqueSet->name = dump_techset(*shell, look, std::format("{}h1_{}{}", prefix, asset->techniqueSet->name, hash));
		write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		return name;
	}
}
