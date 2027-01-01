#include <std_include.hpp>
#include "material.hpp"
#include "decal_order.hpp"
#include "mapents/entities.hpp"
#include "techset.hpp"
#include "wind.hpp"
#include "shader_join/unlit_surface.hpp"
#include "shader_join/uv_motion.hpp"
#include "shader_join/water_flow.hpp"
#include "shader_join/water_surface.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <iw7_h1/assets/material/state_bits.hpp>
#include <t7_iw7/include.hpp>
#include <t7_iw7/forward_surface.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/shader_eval.hpp>
#include <t7_iw7/assets/gfximage.hpp>
#include <t7_iw7/assets/world_material_bake.hpp>

#include <DirectXTex.h>
#include <d3d11.h>
#include <utils/cryptography.hpp>

namespace zonetool::t7::converter::h1::material
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stage = zonetool::iw7::converter::h1;
		namespace shader_eval = zonetool::t7::converter::iw7::shader_eval;
		namespace forward_surface = zonetool::t7::converter::iw7::forward_surface;
		namespace bake = zonetool::t7::converter::iw7::world_material::bake;
		namespace map = zonetool::t7::converter::iw7::map;

		enum binding_type : std::uint32_t
		{
			binding_buffer = 0,
			binding_texture = 2,
			binding_sampler = 3,
			binding_structured = 5,
		};

		constexpr auto resolved_normal = "resolvedNormal";
		constexpr auto script_constants = "shaderConstantSetBuffer"; // mapshaderconstant of a BO3 script
		constexpr auto exposed_glow = 0.25f; // a shader without relHDRExposure, as in t7_iw7

		struct source_shader
		{
			std::shared_ptr<shader_eval::program> program;
			std::string bytecode;
			bool alpha_test;
			bool emission;
			bool only_emission;
			bool full_alpha;
			bool alpha_holds_glow;
			bool specular_boost;
			bool unlit; // no light and no debug overrides
			bool reads_depth; // water, blended over the scene
			std::optional<std::pair<std::uint32_t, std::uint32_t>> time; // buffer slot, row that the added code reads
		};

		struct draw
		{
			std::uint32_t technique;
			std::uint32_t targets;
			bool decal;
			bool blend;
			bool forward;
			bool layered;
			bool multiplies;
			bool bends_normal;
			int digit;
			const shader_join::vertex_wind* sway;
		};

		struct scene_weather
		{
			std::array<std::array<float, 4>, 5> rows; // CoreWeatherConsts
			std::array<MaterialTextureDef, 6> textures;
		};

		struct texture_input
		{
			std::string name;
			const MaterialTextureDef* def;
		};

		std::map<std::pair<const MaterialPixelShader*, shader_join::unlit_blend>, source_shader> shaders;
		std::unordered_map<const GfxImage*, std::optional<std::string>> images;
		std::map<std::tuple<const GfxImage*, std::uint32_t, std::uint32_t>, std::optional<std::string>> reversed_images;
		std::map<std::string, std::uint32_t> failures;
		auto scene_glow = false;
		std::map<std::string, std::uint32_t> other_shaders;
		auto has_map_probes = false;
		auto has_cloud_shadows = false;
		std::optional<shader_join::sun_cloud> model_cloud;
		std::string cloud_image;
		std::optional<scene_weather> weather;
		std::uint32_t converted_materials;
		std::uint32_t darkening_decals;
		std::uint32_t bending_decals;
		std::unordered_map<std::string, bool> dumped_materials;
		std::optional<weapon_values> shader_values;
		auto takes_camo_pattern = false;
		auto over_gun = false;
		const probe_fade* fade = nullptr;
		std::string fade_source; // the material without the fade

		enum texture_hash : std::uint32_t
		{
			t7_color_map = 0xA0AB1041,
			t7_normal_map = 0x59D30D0F,
			t7_camo_base_normal = 0xC0F0BF5F,
			t7_camo_base_gloss = 0x1B768248,
			t7_camo_mask = 0x77151208,
			h1_normal_map = 0x59D30D0F,
			h1_specular_map = 0x34ECCCB3,
			h1_occlusion_map = 0x6001F931,
			h1_camo_mask = 0xBAE31156,
			h1_camo_color = 0x27568B1F,
			h1_camo_normal = 0x5A7D8971,
		};

		std::uint32_t hash_name(const std::string_view name)
		{
			std::uint32_t hash = 0;
			for (const auto c : name)
			{
				hash = (static_cast<std::uint8_t>(c) | 0x20) ^ (hash * 33);
			}

			return hash;
		}

		bool is_camo_pattern(const texture_input& texture)
		{
			return takes_camo_pattern && texture.def && texture.def->nameHash == hash_name("colorMap");
		}

		std::uint32_t get_texture_hash(const texture_input& texture)
		{
			if (is_camo_pattern(texture))
			{
				return hash_name("decalColorMap1"); // the camo row of H1 replaces it
			}

			const auto hash = texture.def ? texture.def->nameHash : hash_name(texture.name);
			if (!over_gun)
			{
				return hash;
			}

			const auto flags = static_cast<std::uint32_t>(shader_values->at(15));
			switch (hash)
			{
			case t7_color_map:
				return h1_camo_color;
			case t7_normal_map:
				return h1_camo_normal;
			case t7_camo_mask:
				return h1_camo_mask;
			case t7_camo_base_normal:
				return flags & WEAPON_CAMO_BASE_NORMAL ? h1_normal_map : hash;
			case t7_camo_base_gloss:
				return flags & WEAPON_CAMO_BASE_GLOSS ? h1_specular_map : hash;
			default:
				return hash;
			}
		}

		bool is_gun_texture(const std::uint32_t hash)
		{
			return over_gun && (hash == h1_normal_map || hash == h1_specular_map || hash == h1_camo_mask);
		}

		const source_shader& get_shader(const MaterialPixelShader* shader)
		{
			const auto [entry, inserted] = shaders.try_emplace({shader, shader_join::unlit_blend::opaque});
			if (inserted)
			{
				const auto& data = shader->prog.loadDef;
				entry->second.program = shader_eval::program::parse(data.program, data.programSize);
				entry->second.bytecode.assign(reinterpret_cast<const char*>(data.program), data.programSize);
				entry->second.alpha_test = shader_join::discards(entry->second.bytecode);
			}

			return entry->second;
		}

		void remove_incomplete_shaders()
		{
			std::erase_if(shaders, [](const auto& entry) { return !entry.second.program || entry.second.bytecode.empty(); });
		}

		shader_join::unlit_blend get_unlit_blend(const MaterialTechnique* technique)
		{
			const auto& blend = technique->stateMap->blend[0];
			const auto scales_color = blend.rgbSrc == D3D11_BLEND_SRC_ALPHA;
			if (!blend.rgbOp || blend.rgbDst == D3D11_BLEND_ZERO)
			{
				return shader_join::unlit_blend::opaque;
			}

			if (blend.rgbDst == D3D11_BLEND_ONE)
			{
				return scales_color ? shader_join::unlit_blend::additive_alpha : shader_join::unlit_blend::additive;
			}

			return scales_color ? shader_join::unlit_blend::alpha : shader_join::unlit_blend::premultiplied;
		}

		bool is_unlit(const Material* asset, const shader_eval::program& program)
		{
			return !bake::bo3_template(asset).starts_with("sky") && std::ranges::all_of(program.bindings(), [&](const shader_eval::binding_desc& binding)
			{
				return binding.input_type != binding_structured && (binding.input_type != binding_texture || material::find_texture(asset, binding.name));
			});
		}

		std::string make_water(const std::string& source, const std::string& vertex, const shader_eval::program& program)
		{
			const auto find_slot = [&](const char* name, const std::uint32_t type)
			{
				const auto* binding = program.find_binding(name, type);
				if (!binding)
				{
					throw std::runtime_error(std::format("the water shader has no \"{}\"", name));
				}

				return binding->bind_point;
			};
			const auto find_row = [&](const char* buffer, const char* name)
			{
				const auto* desc = program.find_cbuffer(buffer);
				for (auto i = 0u; desc && i < desc->variables.size(); i++)
				{
					if (desc->variables[i].name == name)
					{
						return desc->variables[i].offset / static_cast<std::uint32_t>(sizeof(vec4_t));
					}
				}

				throw std::runtime_error(std::format("the water shader has no constant \"{}\"", name));
			};

			return shader_join::make_water_surface(source, {find_slot("colorMap", binding_texture), find_slot("controlMap", binding_texture), find_slot("PerSceneConsts", binding_buffer),
				find_row("PerSceneConsts", "gameTime"), find_row("PerSceneConsts", "eyeOffset"), find_row("$Globals", "shoreUVControl"), find_row("$Globals", "foamMaskScroll01"), find_row("$Globals", "foamMaskScale01"),
				find_row("$Globals", "controlVar0"), find_row("$Globals", "probeReflectionLevel"), shader_join::reads_world_position(vertex)});
		}

		const source_shader& get_forward_shader(const Material* asset, const MaterialPixelShader* shader, const MaterialTechnique* technique)
		{
			const auto [entry, inserted] = shaders.try_emplace({shader, get_unlit_blend(technique)});
			if (inserted)
			{
				const auto& cut = forward_surface::get(shader->prog.loadDef.program, shader->prog.loadDef.programSize, true);
				if (cut.bytecode.empty())
				{
					const std::string source(reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize);
					const auto* vertex_shader = technique->drawMethods[1].vertexShader;
					const auto vertex = vertex_shader && vertex_shader->prog.loadDef.program
						? std::string(reinterpret_cast<const char*>(vertex_shader->prog.loadDef.program), vertex_shader->prog.loadDef.programSize) : std::string();
					auto program = shader_eval::program::parse(shader->prog.loadDef.program, shader->prog.loadDef.programSize);
					if (bake::bo3_template(asset).starts_with("water_shore_flow"))
					{
						entry->second.bytecode = make_water(source, vertex, *program);
						entry->second.program = std::move(program);
						return entry->second;
					}

					if (program->find_cbuffer("$Globals") && program->find_binding("rColorRamp", binding_texture))
					{
						entry->second.bytecode = shader_join::make_water_volume(source, vertex);
						entry->second.program = std::move(program);
						entry->second.reads_depth = true;
						return entry->second;
					}

					if (!is_unlit(asset, *program))
					{
						shaders.erase(entry);
						throw std::runtime_error("forward shader: " + cut.reason);
					}

					entry->second.program = std::move(program);
					entry->second.bytecode = shader_join::make_unlit_surface(source, get_unlit_blend(technique));
					entry->second.emission = true;
					entry->second.only_emission = true;
					entry->second.unlit = true;
					return entry->second;
				}

				entry->second.program = shader_eval::program::parse(cut.bytecode.data(), cut.bytecode.size());
				entry->second.bytecode.assign(cut.bytecode.begin(), cut.bytecode.end());
				entry->second.emission = cut.emission;
				entry->second.only_emission = cut.only_emission;
				entry->second.full_alpha = cut.full_alpha;
				entry->second.alpha_holds_glow = cut.final_alpha;
				entry->second.specular_boost = cut.specular_boost;
				entry->second.alpha_test = shader_join::discards(entry->second.bytecode);
			}

			return entry->second;
		}

		bool is_srgb(const DXGI_FORMAT format)
		{
			return DirectX::IsSRGB(format);
		}

		DXGI_FORMAT get_h1_format(const DXGI_FORMAT format)
		{
			switch (format) // Image_GetCardMemoryAmountForMipLevel (0x1405DCDA0) has no size for the other formats
			{
			case DXGI_FORMAT_BC1_UNORM_SRGB:
				return DXGI_FORMAT_BC1_UNORM;
			case DXGI_FORMAT_BC2_UNORM_SRGB:
				return DXGI_FORMAT_BC2_UNORM;
			case DXGI_FORMAT_BC3_UNORM_SRGB:
				return DXGI_FORMAT_BC3_UNORM;
			case DXGI_FORMAT_BC7_UNORM_SRGB:
				return DXGI_FORMAT_BC7_UNORM;
			case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
				return DXGI_FORMAT_R8G8B8A8_UNORM;
			case DXGI_FORMAT_BC1_UNORM:
			case DXGI_FORMAT_BC2_UNORM:
			case DXGI_FORMAT_BC3_UNORM:
			case DXGI_FORMAT_BC4_UNORM:
			case DXGI_FORMAT_BC5_UNORM:
			case DXGI_FORMAT_BC5_SNORM:
			case DXGI_FORMAT_BC6H_UF16:
			case DXGI_FORMAT_BC6H_SF16:
			case DXGI_FORMAT_BC7_UNORM:
			case DXGI_FORMAT_R8G8B8A8_UNORM:
			case DXGI_FORMAT_R8_UNORM:
			case DXGI_FORMAT_R8G8_UNORM:
			case DXGI_FORMAT_R16G16B16A16_FLOAT:
				return format;
			default:
				return DXGI_FORMAT_UNKNOWN;
			}
		}

		std::string get_image_name(const GfxImage* image)
		{
			std::string name = image->name;
			std::ranges::replace_if(name, [](const char c) { return c == '$' || c == '*' || c == '/' || c == '\\' || c == ':' || c == '|'; }, '_');
			return "t7_" + name;
		}

		struct atlas_size
		{
			std::uint32_t columns;
			std::uint32_t rows;
		};

		std::size_t count_whole_levels(const DirectX::ScratchImage& levels, const atlas_size& atlas) // levels with whole blocks in each frame
		{
			const auto block = DirectX::IsCompressed(levels.GetMetadata().format) ? 4u : 1u;
			std::size_t count = 0;
			while (count < levels.GetImageCount())
			{
				const auto& image = levels.GetImages()[count];
				if (image.width % (atlas.columns * block) || image.height % (atlas.rows * block))
				{
					break;
				}
				count++;
			}

			return count;
		}

		DirectX::ScratchImage reverse_frames(const DirectX::ScratchImage& levels, const atlas_size& atlas) // BO3 plays frame count - 1 - i (0x1414B4D30)
		{
			const auto& format = levels.GetMetadata();
			const auto count = count_whole_levels(levels, atlas);
			DirectX::ScratchImage result;
			if (!count || FAILED(result.Initialize2D(format.format, format.width, format.height, 1, count, DirectX::CP_FLAGS_NONE)))
			{
				return {};
			}

			for (auto level = 0u; level < count; level++)
			{
				const auto& from = levels.GetImages()[level];
				const auto& to = result.GetImages()[level];
				const auto lines = DirectX::ComputeScanlines(format.format, from.height);
				const auto frame_lines = lines / atlas.rows;
				const auto frame_bytes = from.rowPitch / atlas.columns;
				for (auto line = 0u; line < lines; line++)
				{
					const auto row = atlas.rows - 1 - line / frame_lines;
					const auto* source = from.pixels + (row * frame_lines + line % frame_lines) * from.rowPitch;
					for (auto column = 0u; column < atlas.columns; column++)
					{
						std::memcpy(to.pixels + line * to.rowPitch + column * frame_bytes, source + (atlas.columns - 1 - column) * frame_bytes, frame_bytes);
					}
				}
			}

			return result;
		}

		bool has_one_color(const DirectX::ScratchImage& levels)
		{
			DirectX::ScratchImage color;
			const auto& first = levels.GetImages()[0];
			const auto done = DirectX::IsCompressed(first.format) ? DirectX::Decompress(first, DXGI_FORMAT_R32G32B32A32_FLOAT, color)
				: DirectX::Convert(first, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, color);
			if (FAILED(done))
			{
				return false;
			}

			const std::span pixels(reinterpret_cast<const DirectX::XMFLOAT4*>(color.GetPixels()), color.GetPixelsSize() / sizeof(DirectX::XMFLOAT4));
			return std::ranges::all_of(pixels, [&](const DirectX::XMFLOAT4& pixel) { return !std::memcmp(&pixel, &pixels.front(), sizeof(pixel)); });
		}

		std::optional<std::string> convert_image(const GfxImage* image, const std::optional<atlas_size>& reversed = {})
		{
			namespace source_image = zonetool::t7::converter::iw7::gfximage;

			source_image::image_pixels pixels;
			if (!source_image::get_pixels(image, pixels) || pixels.depth != 1 || pixels.faces != 1)
			{
				return {};
			}

			const auto format = get_h1_format(pixels.format);
			if (format == DXGI_FORMAT_UNKNOWN)
			{
				ZONETOOL_WARNING("Image \"%s\" has format %d, H1 cannot create it", image->name, pixels.format);
				return {};
			}

			DirectX::ScratchImage levels;
			if (FAILED(levels.Initialize2D(format, pixels.width, pixels.height, 1, pixels.levels, DirectX::CP_FLAGS_NONE))
				|| levels.GetPixelsSize() != pixels.data.size())
			{
				ZONETOOL_WARNING("Image \"%s\" (%ux%u, %u levels, format %d) has %zu bytes", image->name, pixels.width, pixels.height, pixels.levels,
					pixels.format, pixels.data.size());
				return {};
			}

			std::memcpy(levels.GetPixels(), pixels.data.data(), pixels.data.size());
			auto name = get_image_name(image);
			if (reversed)
			{
				if (has_one_color(levels))
				{
					return {};
				}

				levels = reverse_frames(levels, *reversed);
				if (!levels.GetImageCount())
				{
					ZONETOOL_WARNING("Image \"%s\" (%ux%u) has no whole frames of a %ux%u atlas, its effect plays forwards", image->name, pixels.width, pixels.height,
						reversed->columns, reversed->rows);
					return {};
				}
				name += std::format("_rev{}x{}", reversed->columns, reversed->rows);
			}

			return stage::gfximage::write(name, levels, target::TS_2D) ? std::optional(name) : std::nullopt;
		}

		std::string get_image(const MaterialTextureDef* def)
		{
			if (!def || !def->image || !def->image->name || def->image->name[0] == ',')
			{
				return def ? "$white" : "$black"; // BO3 draws a missing image white (0x1410C1BF0)
			}

			const auto [entry, inserted] = images.try_emplace(def->image);
			if (inserted)
			{
				entry->second = convert_image(def->image);
			}

			return entry->second.value_or("$white");
		}

		std::uint8_t get_sampler_state(const GfxSamplerState state)
		{
			std::uint8_t result = target::SAMPLER_FILTER_ANISO16X | target::SAMPLER_MIPMAP_LINEAR;
			const auto clamps = [](const std::uint32_t mode) { return mode == 1 || mode == 2; }; // sub_141C5D4C0
			if (clamps((state >> 5) & 3))
			{
				result |= target::SAMPLER_CLAMP_U;
			}
			if (clamps((state >> 7) & 3))
			{
				result |= target::SAMPLER_CLAMP_V;
			}

			return result;
		}

		std::map<std::uint32_t, texture_input> get_textures(const Material* asset, const source_shader& shader, const bool forward)
		{
			std::map<std::uint32_t, texture_input> result;
			for (const auto& binding : shader.program->bindings())
			{
				if (binding.input_type != binding_texture || binding.name == resolved_normal)
				{
					continue;
				}

				const auto* def = find_texture(asset, binding.name);
				if (!def && forward)
				{
					continue; // engine lighting, the joined shader does not read it
				}
				if (!def && !binding.name.starts_with("gWeather"))
				{
					throw std::runtime_error(std::format("texture \"{}\" is not in the texture table", binding.name));
				}

				result[binding.bind_point] = {binding.name, def};
			}

			return result;
		}

		std::string_view get_static_constants(const std::span<MaterialStaticConstantBuffer* const> buffers)
		{
			for (const auto* buffer : buffers)
			{
				if (buffer && buffer->deviceSlot == 0 && buffer->data.loadDef.initData)
				{
					return {reinterpret_cast<const char*>(buffer->data.loadDef.initData), buffer->data.loadDef.initDataSize};
				}
			}

			return {};
		}

		std::string_view get_own_constants(const Material* asset, const std::uint32_t technique)
		{
			return get_static_constants(asset->constantBufferInfo.constantBuffers[technique].psStatic);
		}

		bool reads_constant(const shader_eval::program& program, const std::uint32_t slot, const std::uint32_t row)
		{
			return std::ranges::any_of(program.instructions(), [&](const shader_eval::instruction& instruction)
			{
				return std::ranges::any_of(instruction.operands, [&](const shader_eval::operand& operand)
				{
					return operand.kind == shader_eval::operand_kind::cbuffer && operand.index[0] == slot && operand.index[1] == row;
				});
			});
		}

		const shader_eval::cbuffer_variable* find_variable(const shader_eval::cbuffer_desc* desc, const std::string_view name)
		{
			if (!desc)
			{
				return nullptr;
			}

			const auto found = std::ranges::find(desc->variables, name, &shader_eval::cbuffer_variable::name);
			return found != desc->variables.end() ? &*found : nullptr;
		}

		bool copy_constant(const shader_eval::cbuffer_variable* source, const std::string_view from, const shader_eval::cbuffer_variable* target, std::string& constants)
		{
			if (!source || !target)
			{
				return false;
			}

			const auto size = std::min(source->size, target->size);
			if (source->offset + size > from.size() || target->offset + size > constants.size())
			{
				return false;
			}

			std::memcpy(constants.data() + target->offset, from.data() + source->offset, size);
			return true;
		}

		void add_water_constants(const Material* asset, const std::uint32_t technique, const MaterialVertexShader* vertex, const source_shader& shader, std::string& constants) // BO3 makes the foam coordinates in the vertex shader
		{
			const auto from = get_static_constants(asset->constantBufferInfo.constantBuffers[technique].vsStatic);
			if (from.empty() || !vertex || !vertex->prog.loadDef.program || !vertex->prog.loadDef.programSize)
			{
				return;
			}

			const auto program = shader_eval::program::parse(vertex->prog.loadDef.program, vertex->prog.loadDef.programSize);
			for (const auto* name : {"foamMaskScroll01", "foamMaskScroll23", "foamMaskScale01", "foamMaskScale23", "shoreUVControl"})
			{
				copy_constant(find_variable(program->find_cbuffer("$Globals"), name), from, find_variable(shader.program->find_cbuffer("$Globals"), name), constants);
			}
		}

		// decal_emissive_scroll and lit_backlit_scroll move the texture coordinate in the vertex shader, H1 draws them with its own.
		void add_uv_motion(const Material* asset, const std::uint32_t technique, const MaterialVertexShader* vertex, source_shader& shader, std::string& constants)
		{
			const auto from = get_static_constants(asset->constantBufferInfo.constantBuffers[technique].vsStatic);
			if (from.empty() || !vertex || !vertex->prog.loadDef.program || !vertex->prog.loadDef.programSize)
			{
				return;
			}

			const auto program = shader_eval::program::parse(vertex->prog.loadDef.program, vertex->prog.loadDef.programSize);
			const auto* globals = program->find_cbuffer("$Globals");
			const auto* own = shader.program->find_cbuffer("$Globals");
			const auto* bound = program->find_binding("$Globals", binding_buffer);
			const auto* scene = program->find_binding("PerSceneConsts", binding_buffer);
			const auto* time = find_variable(program->find_cbuffer("PerSceneConsts"), "gameTime");
			const auto* scroll = find_variable(globals, "scrollUVs");
			if (!own || !bound || !scene || !time || !scroll || !reads_constant(*program, bound->bind_point, scroll->offset / static_cast<std::uint32_t>(sizeof(vec4_t))))
			{
				return;
			}

			shader_join::uv_motion motion{};
			motion.time_slot = scene->bind_point;
			motion.time_row = time->offset / static_cast<std::uint32_t>(sizeof(vec4_t));
			for (const auto* name : {"rotateUVs", "scrollUVs", "scaleUVs", "offsetUVs", "zoomUVs", "zoomRate", "clampU", "clampV", "rowCount", "columnCount", "imageTime", "uvMotionToggle"})
			{
				const auto* target = find_variable(own, name);
				if (copy_constant(find_variable(globals, name), from, target, constants))
				{
					motion.constants[name] = target->offset;
				}
			}

			shader.bytecode = shader_join::add_uv_motion(shader.bytecode, motion);
			shader.time = {motion.time_slot, motion.time_row};
		}

		std::string get_constants(const Material* asset, const surface_shader::surface& surface)
		{
			const auto own = get_own_constants(asset, surface.technique);
			if (surface.shader == surface.constants_shader || own.empty())
			{
				return std::string(own);
			}

			const auto* from = get_shader(surface.constants_shader).program->find_cbuffer("$Globals");
			const auto* to = get_shader(surface.shader).program->find_cbuffer("$Globals");
			std::string result(to ? to->size : 0, '\0');
			for (auto i = 0u; from && to && i < to->variables.size(); i++)
			{
				const auto& variable = to->variables[i];
				const auto source = std::ranges::find(from->variables, variable.name, &shader_eval::cbuffer_variable::name);
				if (source == from->variables.end())
				{
					throw std::runtime_error(std::format("the volume decal has no constant \"{}\"", variable.name));
				}

				const auto size = std::min(variable.size, source->size);
				if (source->offset + size <= own.size() && variable.offset + size <= result.size())
				{
					std::memcpy(result.data() + variable.offset, own.data() + source->offset, size);
				}
			}

			return result;
		}

		struct fixed_constant
		{
			const char* buffer;
			const char* name;
			float value;
		};

		std::map<std::pair<std::uint32_t, std::uint32_t>, std::array<float, 4>> get_fixed_constants(const Material* asset, const source_shader& shader)
		{
			constexpr auto unlit_constants = std::to_array<fixed_constant>(
			{
				{"LightingGlobals", "fogConstants", 0.0f},
				{"PerSceneConsts", "relHDRExposure", 1.0f},
			});
			constexpr auto constants = std::to_array<fixed_constant>(
			{
				{"LightingGlobals", "weather", 0.0f},
				{"LightingGlobals", "numLights", 0.0f},
				{"LightingGlobals", "numDecals", 0.0f},
				{"PerSceneConsts", "debugColorOverride", 0.0f},
				{"PerSceneConsts", "debugAlphaOverride", 0.0f},
				{"PerSceneConsts", "debugNormalOverride", 0.0f},
				{"PerSceneConsts", "debugSpecularOverride", 0.0f},
				{"PerSceneConsts", "debugGlossOverride", 0.0f},
				{"PerSceneConsts", "debugOcclusionOverride", 0.0f},
				{"PerSceneConsts", "debugStreamerControl", 0.0f},
				{"PerSceneConsts", "clothPrimaryTint", 1.0f},
				{"PerSceneConsts", "clothSecondaryTint", 1.0f},
			});

			std::map<std::pair<std::uint32_t, std::uint32_t>, std::array<float, 4>> result;
			for (const auto& constant : shader.unlit ? std::span<const fixed_constant>(unlit_constants) : std::span<const fixed_constant>(constants))
			{
				const auto* binding = shader.program->find_binding(constant.buffer, binding_buffer);
				const auto* desc = binding ? shader.program->find_cbuffer(constant.buffer) : nullptr;
				for (auto i = 0u; desc && i < desc->variables.size(); i++)
				{
					const auto& variable = desc->variables[i];
					for (auto offset = variable.offset; variable.name == constant.name && offset < variable.offset + variable.size; offset += sizeof(vec4_t))
					{
						auto& row = result[{binding->bind_point, offset / static_cast<std::uint32_t>(sizeof(vec4_t))}];
						row.fill(constant.value);
						if (const auto index = (offset - variable.offset) / sizeof(vec4_t); weather && variable.name == "weather" && index < weather->rows.size())
						{
							row = weather->rows[index];
						}
						else if (variable.name == "relHDRExposure" && !scene_glow)
						{
							row[0] = std::exp2(std::round(std::log2(bake::get_rel_hdr_exposure(asset)) * 4.0f) / 4.0f); // few shaders
						}
					}
				}
			}

			return result;
		}

		std::vector<techset::code_constant> get_code_constants(const source_shader& shader)
		{
			static const std::unordered_map<std::string, std::uint32_t> indices
			{
				{"gameTime", target::CONST_SRC_CODE_GAMETIME},
				{"renderTargetSize", target::CONST_SRC_CODE_RENDER_TARGET_SIZE},
				{"eyeOffset", target::CONST_SRC_CODE_EYEOFFSET},
				{"zNear", target::CONST_SRC_CODE_ZNEAR},
			};

			std::vector<techset::code_constant> result;
			const auto* binding = shader.program->find_binding("PerSceneConsts", binding_buffer);
			const auto* desc = binding ? shader.program->find_cbuffer("PerSceneConsts") : nullptr;
			for (auto i = 0u; desc && i < desc->variables.size(); i++)
			{
				const auto& variable = desc->variables[i];
				const auto row = variable.offset / static_cast<std::uint32_t>(sizeof(vec4_t));
				if (const auto index = indices.find(variable.name); index != indices.end())
				{
					result.emplace_back(binding->bind_point, row, static_cast<std::uint16_t>(index->second));
				}
			}

			if (shader.time && std::ranges::none_of(result, [&](const techset::code_constant& constant) { return std::pair(constant.slot, constant.row) == *shader.time; }))
			{
				result.emplace_back(shader.time->first, shader.time->second, static_cast<std::uint16_t>(target::CONST_SRC_CODE_GAMETIME));
			}

			return result;
		}

		void add_screen_constants(const source_shader& shader, std::vector<techset::code_constant>& constants) // of the water
		{
			const auto slot = shader.program->find_binding("PerSceneConsts", binding_buffer)->bind_point;
			const auto& variables = shader.program->find_cbuffer("PerSceneConsts")->variables;
			const auto add = [&](const char* name, const std::uint32_t row, const std::uint32_t index)
			{
				const auto variable = std::ranges::find(variables, name, &shader_eval::cbuffer_variable::name);
				if (variable == variables.end())
				{
					throw std::runtime_error(std::format("the water shader has no \"{}\"", name));
				}

				constants.emplace_back(slot, variable->offset / static_cast<std::uint32_t>(sizeof(vec4_t)) + row, static_cast<std::uint16_t>(index));
			};
			for (auto row = 0u; row < 4; row++)
			{
				add(shader_join::screen_matrix_constant, row, target::CONST_SRC_CODE_SSR_PREV_FRAME_VIEWPROJECTION_MATRIX_R0 + row);
			}

			add(shader_join::screen_eye_constant, 0, target::CONST_SRC_CODE_PREV_EYEPOSITION_TRANSFORM);
			add(shader_join::screen_strength_constant, 0, target::CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_PARAMETERS);
		}

		std::optional<std::uint32_t> get_falloff(const source_shader& shader)
		{
			const auto* globals = shader.program->find_cbuffer("$Globals");
			if (!globals || !shader.program->find_input("TEXCOORD", 9))
			{
				return {};
			}

			const auto begin = std::ranges::find(globals->variables, "falloffBegin", &shader_eval::cbuffer_variable::name);
			return begin == globals->variables.end() ? std::nullopt : std::optional(begin->offset);
		}

		bool reads_script_pair(const source_shader& shader)
		{
			const auto* globals = shader.program->find_cbuffer("$Globals");
			return globals && shader.program->find_input("TEXCOORD", 9) && std::ranges::contains(globals->variables, "scriptVectorOffset", &shader_eval::cbuffer_variable::name);
		}

		std::optional<std::uint32_t> find_scatter_color(const source_shader& shader) // of light through a scrolling layer
		{
			const auto* globals = shader.program->find_cbuffer("$Globals");
			if (!globals || !shader.program->find_input("TEXCOORD", 9) || !std::ranges::contains(globals->variables, "scrollUVs", &shader_eval::cbuffer_variable::name))
			{
				return {};
			}

			const auto color = std::ranges::find(globals->variables, "backlightScatterColor", &shader_eval::cbuffer_variable::name);
			return color == globals->variables.end() ? std::nullopt : std::optional(color->offset);
		}

		void report_still_layer(const Material* asset, const source_shader& shader, const std::string_view constants)
		{
			std::array<float, 3> color{};
			const auto offset = find_scatter_color(shader);
			if (offset && *offset + sizeof(color) <= constants.size())
			{
				std::memcpy(color.data(), constants.data() + *offset, sizeof(color));
			}

			if (std::ranges::any_of(color, [](const float value) { return value != 0.0f; }))
			{
				ZONETOOL_WARNING("Material \"%s\": the layer that scrolls below its surface stands still", asset->name);
			}
		}

		std::optional<std::pair<std::uint32_t, char>> get_glow_scale(const source_shader& shader)
		{
			const auto* globals = shader.program->find_cbuffer("$Globals");
			if (!globals)
			{
				return {};
			}

			const auto scale = std::ranges::find(globals->variables, "hdrScale", &shader_eval::cbuffer_variable::name);
			return scale == globals->variables.end() ? std::nullopt : std::optional(std::pair(scale->offset / 16, "xyzw"[scale->offset % 16 / 4]));
		}

		std::array<float, 2> read_falloff(const std::string_view constants, const std::uint32_t offset) // vertex shader a0685b62c7
		{
			std::array<float, 2> angles{};
			if (offset + sizeof(angles) <= constants.size())
			{
				std::memcpy(angles.data(), constants.data() + offset, sizeof(angles));
			}

			if (angles[0] == 0.0f && angles[1] == 0.0f)
			{
				return {0.0f, 1.0f};
			}

			const auto begin = std::cos(DirectX::XMConvertToRadians(angles[0]));
			const auto end = std::cos(DirectX::XMConvertToRadians(angles[1]));
			const auto range = begin * begin - end * end;
			if (std::abs(range) < 1e-6f)
			{
				return {0.0f, 1.0f};
			}

			const auto scale = 1.0f / range;
			return {scale, 1.0f - begin * begin * scale};
		}

		void set_glow_blend(const source_shader& shader, const MaterialTechnique* technique, techset::surface& result)
		{
			if (shader.unlit || !shader.emission || !result.blend)
			{
				return;
			}

			const auto& blend = technique->stateMap->blend[0];
			result.glow_scale = get_glow_scale(shader);
			result.alpha_scales_glow = blend.rgbSrc == D3D11_BLEND_SRC_ALPHA && !shader.full_alpha;
			result.alpha_holds_glow = shader.alpha_holds_glow;
			result.adds_glow = blend.rgbDst == D3D11_BLEND_ONE;
		}

		bool writes(const GfxStateMap* state, const std::uint32_t render_target, const std::uint32_t components)
		{
			return !state || (state->blend[state->primitive.mrtBlending ? render_target : 0].writeMask & components);
		}

		bool writes_exposed_glow(const source_shader& shader)
		{
			return shader.unlit && !shader.program->find_binding("PerSceneConsts", binding_buffer);
		}

		techset::surface make_surface(const Material* asset, const source_shader& shader, const std::map<std::uint32_t, texture_input>& textures, const draw& draw, const bool model)
		{
			techset::surface result{};
			result.program = shader.bytecode;
			result.targets = draw.targets;
			result.decal = draw.decal;
			result.multiplies = draw.multiplies;
			const auto* state = asset->techniqueSet->techniques[draw.technique]->stateMap;
			result.writes_normal = !draw.decal || writes(state, 1, D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN);
			result.writes_gloss = !draw.decal || writes(state, 1, D3D11_COLOR_WRITE_ENABLE_BLUE);
			result.writes_specular = !draw.decal || writes(state, 2, D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN);
			result.writes_occlusion = writes(state, 2, D3D11_COLOR_WRITE_ENABLE_BLUE);
			result.bends_normal = draw.bends_normal;
			result.map_probes = has_map_probes;
			result.cloud_shadows = has_cloud_shadows;
			result.model_cloud = model ? model_cloud : std::nullopt;
			result.probe_fade = fade != nullptr;
			result.blend = draw.blend;
			result.forward = draw.forward;
			result.emission = shader.emission;
			result.only_emission = shader.only_emission;
			result.no_fog = shader.only_emission && std::string_view(asset->techniqueSet->name).contains("_nofog");
			result.specular_boost = shader.specular_boost;
			result.alpha_test = shader.alpha_test;
			result.model = model;
			result.wind = draw.sway ? *draw.sway : wind::find(asset, model);
			if (const auto* binding = shader.program->find_binding(resolved_normal, binding_texture))
			{
				result.resolved_normal = binding->bind_point;
			}

			result.fixed_constants = get_fixed_constants(asset, shader);
			result.falloff = get_falloff(shader).has_value();
			result.layer_uv = find_scatter_color(shader).has_value();
			result.script_pair = reads_script_pair(shader);
			result.transmission = !draw.forward && (draw.targets == 4 || shader_join::has_transmission(shader.bytecode));
			set_glow_blend(shader, asset->techniqueSet->techniques[draw.technique], result);
			if (const auto* binding = shader.program->find_binding("floatZSampler", binding_texture))
			{
				result.scene_depth = binding->bind_point;
			}
			if (const auto* binding = shader.reads_depth ? shader.program->find_binding("ifloatZScene", binding_texture) : nullptr)
			{
				result.water_depth = binding->bind_point;
			}
			result.code_constants = get_code_constants(shader);
			if (const auto* binding = result.water_depth ? shader.program->find_binding("iResolveScene", binding_texture) : nullptr)
			{
				result.screen_color = binding->bind_point;
				add_screen_constants(shader, result.code_constants);
			}
			result.exposed_glow = writes_exposed_glow(shader);
			result.scene_glow = scene_glow && shader.emission;
			if (result.scene_glow)
			{
				result.code_constants.emplace_back(0, 0, static_cast<std::uint16_t>(target::CONST_SRC_CODE_HDR_STAGE_PARMS));
			}
			if (result.map_probes && std::ranges::none_of(result.code_constants, [](const techset::code_constant& constant) { return constant.index == target::CONST_SRC_CODE_EYEOFFSET; }))
			{
				constexpr auto no_slot = std::numeric_limits<std::uint32_t>::max();
				result.code_constants.emplace_back(no_slot, 0, static_cast<std::uint16_t>(target::CONST_SRC_CODE_EYEOFFSET));
			}

			for (const auto* buffer : {"modelInstanceBuffer", script_constants}) // no colour customization
			{
				if (const auto* binding = shader.program->find_binding(buffer, binding_structured))
				{
					result.zero_buffers.insert(binding->bind_point);
				}
			}

			if (const auto* binding = draw.digit ? shader.program->find_binding(script_constants, binding_structured) : nullptr)
			{
				result.script_value.emplace(binding->bind_point, static_cast<float>(draw.digit));
			}

			if (const auto* binding = shader_values ? shader.program->find_binding(script_constants, binding_structured) : nullptr)
			{
				result.zero_buffers.erase(binding->bind_point);
				result.weapon_buffer = binding->bind_point;
			}

			result.over_gun = over_gun;
			std::optional<std::uint32_t> gun_mask;
			auto key = shader.bytecode;
			for (const auto& [slot, texture] : textures)
			{
				const auto hash = get_texture_hash(texture);
				result.textures.emplace_back(slot, hash);
				if (is_gun_texture(hash))
				{
					(hash == h1_normal_map ? result.gun_normal : hash == h1_specular_map ? result.gun_gloss : gun_mask) = slot;
				}
				else if (texture.def && texture.def->image && is_srgb(static_cast<DXGI_FORMAT>(texture.def->image->format)))
				{
					result.srgb_textures.insert(slot);
				}
				key += std::format("|{}:{:x}:{}", slot, hash, result.srgb_textures.contains(slot));
			}

			key += draw.decal ? "d" : draw.blend ? "b" : "o";
			key += result.weapon_buffer ? "w" : "";
			key += result.alpha_scales_glow ? "s" : "";
			key += result.adds_glow ? "a" : "";
			key += result.no_fog ? "f" : "";
			key += result.multiplies ? "x" : "";
			key += result.writes_occlusion ? "" : "k";
			key += result.writes_normal ? "" : "v";
			key += result.writes_gloss ? "" : "g";
			key += result.writes_specular ? "" : "r";
			key += result.map_probes ? "p" : "";
			key += result.cloud_shadows ? "C" : "";
			key += result.model_cloud ? std::format("{}{}", cloud_image, result.model_cloud->mean_level) : "";
			key += result.probe_fade ? "F" : "";
			key += result.bends_normal ? "N" : "";
			key += draw.digit ? std::format("n{}", draw.digit) : "";
			key += result.specular_boost ? "p" : "";
			key += result.scene_glow ? "e" : "";
			key += result.over_gun ? "u" : "";
			for (const auto& [address, row] : result.fixed_constants)
			{
				const auto is_default = std::ranges::all_of(row, [&](const float value) { return value == row[0]; });
				if (!is_default && reads_constant(*shader.program, address.first, address.second))
				{
					key += std::format("c{}:{},{},{},{}", address.second, row[0], row[1], row[2], row[3]);
				}
			}
			key += result.wind ? shader_join::get_key(*result.wind) : "";
			result.hash = utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(key.data()), key.size());
			return result;
		}

		std::uint8_t find_sampler_state(const Material* asset, const source_shader& shader, const techset::converted& techset, const std::uint32_t texture_hash)
		{
			for (const auto& [slot, texture] : techset.sampler_textures)
			{
				if (texture != texture_hash)
				{
					continue;
				}

				for (const auto& binding : shader.program->bindings())
				{
					if (binding.input_type != binding_sampler || binding.bind_point != slot)
					{
						continue;
					}

					if (binding.name.ends_with("Clamp"))
					{
						return static_cast<std::uint8_t>(get_sampler_state(0) | target::SAMPLER_CLAMP_U | target::SAMPLER_CLAMP_V);
					}

					const auto hash = hash_name(binding.name);
					for (auto i = 0; i < asset->samplerCount; i++)
					{
						if (asset->samplerTable[i].nameHash == hash)
						{
							return get_sampler_state(asset->samplerTable[i].samplerState);
						}
					}
				}
			}

			return get_sampler_state(0);
		}

		std::string get_default_image(const target::MaterialTextureDef* stock)
		{
			const std::string name = stock && stock->u.image && stock->u.image->name ? stock->u.image->name : "";
			if (name.starts_with('~') || name.starts_with('$'))
			{
				return name;
			}

			switch (stock ? stock->semantic : static_cast<unsigned char>(target::TS_2D))
			{
			case target::TS_NORMAL_MAP:
				return "$identitynormalmap";
			case target::TS_SPECULAR_MAP:
				return "$black";
			default:
				return "$white";
			}
		}

		void add_unjoined_textures(const techset::converted& techset, std::map<std::uint32_t, target::MaterialTextureDef>& textures, utils::memory::allocator& allocator)
		{
			for (const auto* technique : techset.techset->techniques)
			{
				for (auto p = 0; technique && p < technique->hdr.passCount; p++)
				{
					const auto& pass = technique->passArray[p];
					for (auto i = 0; i < pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount; i++)
					{
						const auto& arg = pass.args[i];
						if (arg.type != target::MTL_ARG_MATERIAL_TEXTURE || textures.contains(arg.u.nameHash))
						{
							continue;
						}

						const auto end = techset.stock->textureTable + techset.stock->textureCount;
						const auto stock = std::find_if(techset.stock->textureTable, end, [&](const target::MaterialTextureDef& def) { return def.nameHash == arg.u.nameHash; });
						target::MaterialTextureDef texture{};
						texture.samplerState = get_sampler_state(0);
						if (stock != end)
						{
							texture = *stock;
						}
						texture.nameHash = arg.u.nameHash;
						texture.u.image = allocator.allocate<target::GfxImage>();
						const auto image = over_gun && arg.u.nameHash == h1_occlusion_map ? "$white" : get_default_image(stock == end ? nullptr : stock);
						texture.u.image->name = allocator.duplicate_string(image);
						stage::add_csv_row("image", image, true);
						textures.emplace(arg.u.nameHash, texture);
					}
				}
			}
		}

		void write_textures(const Material* asset, const source_shader& shader, const std::map<std::uint32_t, texture_input>& inputs,
			const techset::converted& techset, target::Material* material, utils::memory::allocator& allocator)
		{
			std::map<std::uint32_t, target::MaterialTextureDef> textures;
			for (const auto& input : inputs | std::views::values)
			{
				target::MaterialTextureDef texture{};
				texture.nameHash = get_texture_hash(input);
				if (is_gun_texture(texture.nameHash))
				{
					continue;
				}

				texture.nameStart = input.name.front();
				texture.nameEnd = input.name.back();
				texture.semantic = target::TS_2D;
				texture.samplerState = find_sampler_state(asset, shader, techset, texture.nameHash);
				texture.u.image = allocator.allocate<target::GfxImage>();
				const auto is_pattern = is_camo_pattern(input);
				const std::string image = is_pattern ? "camo_transparent_col" : get_image(input.def);
				texture.u.image->name = allocator.duplicate_string(image);
				stage::add_csv_row("image", image, is_pattern || image.starts_with('$'));
				textures.emplace(texture.nameHash, texture);
			}

			if (fade)
			{
				target::MaterialTextureDef texture{};
				texture.nameHash = techset::fade_map;
				texture.nameStart = 'f';
				texture.nameEnd = 'p';
				texture.semantic = target::TS_FUNCTION;
				texture.samplerState = get_sampler_state(0);
				texture.u.image = allocator.allocate<target::GfxImage>();
				texture.u.image->name = allocator.duplicate_string(fade->image);
				textures.emplace(texture.nameHash, texture);
			}

			if (techset.takes_cloud)
			{
				target::MaterialTextureDef texture{};
				texture.nameHash = techset::cloud_map;
				texture.nameStart = 'c';
				texture.nameEnd = 'p';
				texture.semantic = target::TS_2D;
				texture.samplerState = get_sampler_state(0);
				texture.u.image = allocator.allocate<target::GfxImage>();
				texture.u.image->name = allocator.duplicate_string(cloud_image);
				textures.emplace(texture.nameHash, texture);
			}

			add_unjoined_textures(techset, textures, allocator);
			material->textureCount = static_cast<unsigned char>(textures.size());
			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(textures.size());
			std::ranges::copy(textures | std::views::values, material->textureTable);
		}

		void write_constants(const std::string_view constants, const techset::converted& techset, target::Material* material, utils::memory::allocator& allocator)
		{
			std::set<std::uint8_t> joined_buffers;
			auto needs_buffer = false;
			for (const auto technique : techset.joined)
			{
				if (material->constantBufferIndex[technique] == 0xFF)
				{
					needs_buffer = true;
					material->constantBufferIndex[technique] = material->constantBufferCount;
				}
				joined_buffers.insert(material->constantBufferIndex[technique]);
			}

			const auto count = material->constantBufferCount + (needs_buffer ? 1 : 0);
			auto* buffers = allocator.allocate_array<target::MaterialConstantBufferDef>(count);
			std::copy_n(material->constantBufferTable, material->constantBufferCount, buffers);
			for (const auto index : joined_buffers)
			{
				auto& buffer = buffers[index];
				const auto size = (techset::stock_constant_rows + techset.constant_rows + (fade ? shader_join::probe_fade_rows : 0)) * sizeof(vec4_t);
				auto* data = allocator.allocate_array<unsigned char>(size);
				if (buffer.psData)
				{
					std::copy_n(buffer.psData, std::min<std::size_t>(buffer.psDataSize, techset::stock_constant_rows * sizeof(vec4_t)), data);
				}

				std::ranges::copy(constants.substr(0, techset.constant_rows * sizeof(vec4_t)), data + techset::stock_constant_rows * sizeof(vec4_t));
				if (fade)
				{
					std::memcpy(data + (techset::stock_constant_rows + techset.constant_rows) * sizeof(vec4_t), fade->planes.data(), sizeof(fade->planes));
				}

				buffer.psData = data;
				buffer.psDataSize = static_cast<unsigned int>(size);
			}

			material->constantBufferTable = buffers;
			material->constantBufferCount = static_cast<unsigned char>(count);
		}

		std::uint32_t get_polygon_offset(const Material* asset, const GfxStateMap* state)
		{
			if (std::string_view(asset->name).starts_with("vd/"))
			{
				return target::GFXS1_POLYGON_OFFSET_2; // its triangles lie on the surface below
			}

			const auto offset = state ? static_cast<std::uint32_t>(state->primitive.polygonOffset) : 0u;
			return std::min(offset << target::GFXS1_POLYGON_OFFSET_SHIFT, static_cast<std::uint32_t>(target::GFXS1_POLYGON_OFFSET_2));
		}

		void write_primitive_state(const Material* asset, const draw& draw, target::Material* material, utils::memory::allocator& allocator)
		{
			const auto* state = asset->techniqueSet->techniques[draw.technique]->stateMap;
			const auto offset = get_polygon_offset(asset, state);
			const auto two_sided = state && state->primitive.cullMode == 0;
			if (!offset && !two_sided)
			{
				return;
			}

			auto* states = allocator.allocate_array<target::GfxStateBits>(material->stateBitsCount);
			std::copy_n(material->stateBitsTable, material->stateBitsCount, states);
			for (auto i = 0; i < material->stateBitsCount; i++)
			{
				if (two_sided)
				{
					auto& bits = states[i].loadBits[target::GFXS_RAWBITS_CULL_INDEX];
					bits = (bits & ~target::GFXS0_CULL_MASK) | target::GFXS0_CULL_NONE;
					states[i].rasterizerState = static_cast<unsigned char>((states[i].rasterizerState & ~target::RASTERIZER_STATE_CULL_MASK) | target::RASTERIZER_STATE_CULL_NONE);
				}
				if (offset && (states[i].loadBits[1] & target::GFXS1_POLYGON_OFFSET_MASK) != target::GFXS1_POLYGON_OFFSET_SHADOWMAP)
				{
					states[i].loadBits[1] = (states[i].loadBits[1] & ~target::GFXS1_POLYGON_OFFSET_MASK) | offset;
					states[i].rasterizerState = static_cast<unsigned char>((states[i].rasterizerState & ~target::RASTERIZER_STATE_POLYGON_OFFSET_MASK) | (offset >> 2));
				}
			}

			material->stateBitsTable = states;
			if (two_sided)
			{
				material->stateFlags &= ~target::STATE_FLAG_CULL_MASK;
			}
		}

		void write_scaling_blend(const target::Material& material, const techset::converted& techset, const std::string& name)
		{
			constexpr std::uint32_t scale = (target::GFXS_BLEND_ZERO << target::GFXS3_SRCBLEND_RGB_SHIFT) | (target::GFXS_BLEND_SRCCOLOR << target::GFXS3_DSTBLEND_RGB_SHIFT)
				| (target::GFXS_BLENDOP_ADD << target::GFXS3_BLENDOP_RGB_SHIFT);
			std::vector<stage::material::load_bits> states;
			for (const auto& entry : std::span(material.stateBitsTable, material.stateBitsCount))
			{
				auto& state = states.emplace_back(std::to_array(entry.loadBits));
				auto& blend = state[target::GFXS_RAWBITS_BLEND_INDEX];
				blend = (blend & ~target::GFXS3_BLEND_RGB_MASK) | scale;
			}

			stage::material::dump_statebits_map(techset.name, name, states);
		}

		bool convert(const Material* asset, const std::string& name, const source_shader& shader, std::string constants, const draw& draw, const bool model)
		{
			const auto textures = get_textures(asset, shader, draw.forward);
			const auto* techset = techset::get(make_surface(asset, shader, textures, draw, model));
			if (!techset)
			{
				throw std::runtime_error("no H1 light shader takes the surface");
			}

			if (fade && !techset->takes_fade)
			{
				return false;
			}

			if (constants.empty() && shader.program->find_cbuffer("$Globals"))
			{
				throw std::runtime_error("the material has no constant buffer");
			}

			if (shader_values)
			{
				const auto rows = techset->constant_rows - (techset->extra_row ? 1 : 0);
				constants.resize(rows * sizeof(vec4_t));
				std::memcpy(constants.data() + constants.size() - sizeof(weapon_values), shader_values->data(), sizeof(weapon_values));
			}

			report_still_layer(asset, shader, constants);
			if (techset->extra_row)
			{
				const auto offset = get_falloff(shader);
				const auto falloff = offset ? read_falloff(constants, *offset) : std::array<float, 2>{};
				const auto relative_glow = scene_glow ? 1.0f : map::bo3_light_scale * bake::get_rel_hdr_exposure(asset);
				const vec4_t row{writes_exposed_glow(shader) ? relative_glow * exposed_glow : map::bo3_light_scale, relative_glow, falloff[0], falloff[1]};
				constants.resize(techset->constant_rows * sizeof(row));
				std::memcpy(constants.data() + constants.size() - sizeof(row), &row, sizeof(row));
			}

			utils::memory::allocator allocator;
			auto* material = allocator.allocate<target::Material>();
			*material = *techset->stock;
			material->info.name = allocator.duplicate_string(name);
			material->info.surfaceTypeBits = static_cast<target::SurfaceTypeBits>(0);
			material->techniqueSet = techset->techset;
			if (!over_gun && (draw.decal || draw.layered))
			{
				material->info.sortKey = decal_order::get_sort_key(asset, fade ? fade_source : name);
			}
			write_textures(asset, shader, textures, *techset, material, allocator);
			write_constants(constants, *techset, material, allocator);
			write_primitive_state(asset, draw, material, allocator);

			techset::dump_material(material, *techset);
			if (draw.bends_normal)
			{
				write_scaling_blend(*material, *techset, name);
			}
			stage::add_csv_row("techset", techset->name);
			stage::add_csv_row("material", name);
			converted_materials++;
			darkening_decals += draw.multiplies ? 1 : 0;
			bending_decals += draw.bends_normal ? 1 : 0;
			return true;
		}

		std::optional<surface_shader::surface> find_surface(const Material* asset)
		{
			const auto surface = surface_shader::find(asset);
			if (surface)
			{
				return surface;
			}

			const auto normal_decal = surface_shader::find_normal_decal(asset);
			return normal_decal ? normal_decal : surface_shader::find_scatter_decal(asset);
		}

		void write_invisible(const std::string& name, const bool model)
		{
			target::MaterialTechniqueSet techset{};
			techset.name = "t7_invisible";
			target::techset::dump(&techset);

			target::Material material{};
			material.info.name = name.data();
			material.info.sortKey = target::MTL_SORTKEY_UNKNOWN38; // a key holds materials with a lit technique or without (1.15 0x693E70)
			material.cameraRegion = model ? target::CAMERA_REGION_NOT_LISTED : target::CAMERA_REGION_NONE;
			material.techniqueSet = &techset;
			std::ranges::fill(material.stateBitsEntry, static_cast<unsigned char>(0xFF));
			std::ranges::fill(material.constantBufferIndex, static_cast<unsigned char>(0xFF));
			target::material::dump(&material);
			stage::material::dump_statebits_map(techset.name, name, {stage::material::default_state()});
			stage::add_csv_row("techset", techset.name);
			stage::add_csv_row("material", name);
		}

		void write_not_drawn(const Material* asset, const std::string& name, const bool model)
		{
			const std::string stock_name = "wc_shadowcaster";
			auto& zones = techset::get_zones();
			const auto casts_shadow = !model && (asset->info.gameFlags & MATERIAL_GAMEFLAG_CASTS_SHADOW);
			const auto* stock_techset = casts_shadow ? zones.find_techset(stock_name) : nullptr;
			const auto* stock = stock_techset ? zones.find_material(stock_name) : nullptr;
			if (!stock)
			{
				write_invisible(name, model);
				return;
			}

			auto material = *stock;
			material.info.name = name.data();
			zones.dump_shaders(stock_techset);
			auto techset = *stock_techset;
			target::techset::dump(&techset);
			zones.dump_material(&material, stock_name);
			stage::add_csv_row("techset", stock_name);
			stage::add_csv_row("material", name);
		}

		bool shows_live_picture(const Material* asset)
		{
			const std::string_view techset = asset->techniqueSet && asset->techniqueSet->name ? asset->techniqueSet->name : "";
			const auto name = techset.substr(techset.find('/') + 1);
			return name.starts_with("ui_3d") || name.starts_with("extracam") || name.contains("_emissive_mp4");
		}

		bool convert(const Material* asset, const std::string& name, const bool model, const int digit, const shader_join::vertex_wind* sway)
		{
			if (asset->cameraRegion == CAMERA_REGION_NOT_DRAWN)
			{
				write_not_drawn(asset, name, model);
				return true;
			}

			if (shows_live_picture(asset))
			{
				ZONETOOL_WARNING("Material \"%s\" shows a menu, a camera or a video of BO3, H1 has no such surface", asset->name);
				write_invisible(name, model);
				return true;
			}

			if (surface_shader::writes_only_stencil(asset))
			{
				write_invisible(name, model);
				return true;
			}

			if (const auto surface = find_surface(asset))
			{
				auto shader = get_shader(surface->shader);
				auto constants = get_constants(asset, *surface);
				add_uv_motion(asset, surface->technique, asset->techniqueSet->techniques[surface->technique]->drawMethods[0].vertexShader, shader, constants);
				return convert(asset, name, shader, std::move(constants), {surface->technique, surface->targets, surface->decal, false, false, surface->decal, surface->multiplies, (surface->targets & 3) == 2, digit, sway}, model);
			}

			if (const auto lit = surface_shader::find_forward(asset))
			{
				auto shader = get_forward_shader(asset, lit->shader, asset->techniqueSet->techniques[lit->technique]);
				if (lit->additive && !shader.only_emission)
				{
					return false;
				}

				std::string constants(get_own_constants(asset, lit->technique));
				const auto* vertex = asset->techniqueSet->techniques[lit->technique]->drawMethods[1].vertexShader;
				add_uv_motion(asset, lit->technique, vertex, shader, constants);
				add_water_constants(asset, lit->technique, vertex, shader, constants);
				return convert(asset, name, shader, std::move(constants), {lit->technique, 7, false, lit->blend || shader.reads_depth, true, lit->decal, false, false, digit, sway}, model);
			}

			return false;
		}
	}

	void use_scene_glow()
	{
		scene_glow = true;
	}

	bool is_decal(const Material* asset)
	{
		if (asset->cameraRegion == CAMERA_REGION_NOT_DRAWN)
		{
			return false;
		}

		const auto surface = find_surface(asset);
		const auto forward = surface ? std::nullopt : surface_shader::find_forward(asset);
		return (surface && surface->decal) || (forward && forward->decal);
	}

	bool has_cutouts(const Material* asset)
	{
		const auto surface = find_surface(asset);
		const auto forward = surface ? std::nullopt : surface_shader::find_forward(asset);
		return (surface && get_shader(surface->shader).alpha_test) || (forward && get_shader(forward->shader).alpha_test);
	}

	bool dump(const Material* asset, const std::string& name, const bool model, const int digit, const shader_join::vertex_wind* sway)
	{
		const auto [entry, is_new] = dumped_materials.emplace(name, false);
		if (!is_new)
		{
			return entry->second;
		}

		const std::string techset = asset->techniqueSet && asset->techniqueSet->name ? asset->techniqueSet->name : "no techset";
		try
		{
			if (convert(asset, name, model, digit, sway))
			{
				entry->second = true;
				return true;
			}

			ZONETOOL_WARNING("Material \"%s\" (%s) has no surface or lit shader, it is not converted", asset->name, techset.data());
			other_shaders[techset.substr(0, techset.find('#'))]++;
			if (asset->techniqueSet && asset->techniqueSet->renderFlags & TECHSET_FLAG_DECAL)
			{
				ZONETOOL_WARNING("Material \"%s\" is a decal without color, H1 has no such decal", asset->name);
				write_invisible(name, model);
				entry->second = true;
				return true;
			}
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Material \"%s\" (%s): %s", asset->name, techset.data(), e.what());
			failures[e.what()]++;
			remove_incomplete_shaders();
			if (asset->techniqueSet && asset->techniqueSet->renderFlags & TECHSET_FLAG_DECAL)
			{
				write_invisible(name, model);
				entry->second = true;
				return true;
			}
		}

		return false;
	}

	void finish()
	{
		ZONETOOL_INFO("Materials: %u with their BO3 shader, %u techsets, %u decals that darken the color below, %u that bend its normal", converted_materials, techset::count(), darkening_decals, bending_decals);
		wind::finish();
		for (const auto& [reason, count] : failures)
		{
			ZONETOOL_WARNING("not converted x%u: %s", count, reason.data());
		}

		for (const auto& [techset, count] : other_shaders)
		{
			ZONETOOL_WARNING("no surface shader x%u: %s", count, techset.data());
		}

	}

	void clear()
	{
		dumped_materials.clear();
		clear_effects();
		techset::clear();
		wind::clear();
		shaders.clear();
		images.clear();
		reversed_images.clear();
		failures.clear();
		scene_glow = false;
		other_shaders.clear();
		converted_materials = 0;
		darkening_decals = 0;
		bending_decals = 0;
		has_map_probes = false;
		has_cloud_shadows = false;
		model_cloud.reset();
		cloud_image.clear();
		weather.reset();
	}

	void use_map_probes()
	{
		has_map_probes = true;
	}

	void use_cloud_shadows(const t7::converter::iw7::light_cookies::sun_clouds& clouds, const std::string& map_name)
	{
		has_cloud_shadows = true;
		model_cloud.emplace(clouds.get_rows(), clouds.get_intensity(), clouds.get_mean_level(), false);
		const auto* cookie = clouds.get_still_image();
		if (!cookie)
		{
			return;
		}

		DirectX::ScratchImage picture;
		if (FAILED(picture.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, cookie->width, cookie->height, 1, 1, DirectX::CP_FLAGS_NONE)))
		{
			return;
		}

		const auto* image = picture.GetImage(0, 0, 0);
		for (auto y = 0u; y < cookie->height; y++)
		{
			for (auto x = 0u; x < cookie->width; x++)
			{
				const auto level = t7::converter::iw7::light_cookies::luminance_at(*cookie, (x + 0.5) / cookie->width, (y + 0.5) / cookie->height);
				auto* pixel = image->pixels + y * image->rowPitch + x * 4;
				std::fill_n(pixel, 3, static_cast<std::uint8_t>(std::clamp(level, 0.0, 1.0) * 255.0 + 0.5));
				pixel[3] = 0xFF;
			}
		}

		const auto name = std::format("sun_clouds_{}", map_name);
		if (stage::gfximage::write(name, picture, target::TS_2D))
		{
			cloud_image = name;
			model_cloud->has_image = true;
			stage::add_csv_row("image", name);
		}
		else
		{
			ZONETOOL_WARNING("sun clouds: image \"%s\" is not written, models get the mean level %g", name.data(), model_cloud->mean_level);
		}
	}

	void use_weather(const map_source& source)
	{
		const auto* world = source.gfx_world;
		std::vector<const GfxWeatherGrimeVolume*> volumes;
		for (const auto& volume : std::span(world->weatherGrimeVolumes, world->weatherGrimeVolumeCount))
		{
			if (volume.enabled)
			{
				volumes.push_back(&volume);
			}
		}

		if (volumes.empty())
		{
			return;
		}

		const auto places = mapents::find_spawns(source);
		const auto count_places = [&](const GfxWeatherGrimeVolume* volume) // BO3 takes the one around the camera (0x141CEAA90)
		{
			const std::span planes(world->weatherGrimeVolumePlanes + volume->planeStart, static_cast<std::size_t>(volume->planeCount));
			return std::ranges::count_if(places, [&](const std::array<float, 3>& place)
			{
				return std::ranges::all_of(planes, [&](const auto& plane) { return plane[0] * place[0] + plane[1] * place[1] + plane[2] * place[2] + plane[3] <= 0.0f; });
			});
		};
		const auto& volume = **std::ranges::max_element(volumes, {}, count_places);
		if (volumes.size() > 1)
		{
			ZONETOOL_INFO("GfxWorld \"%s\": the materials get the weather of the volume with %zu of %zu spawn points", world->name, static_cast<std::size_t>(count_places(&volume)), places.size());
		}

		const auto get_direction = [](const float pitch, const float yaw)
		{
			const auto up = DirectX::XMConvertToRadians(pitch);
			const auto around = DirectX::XMConvertToRadians(yaw);
			return std::array{std::cos(around) * std::cos(up), std::sin(around) * std::cos(up), std::sin(up)};
		};
		const auto first = get_direction(volume.weatherPitch, volume.weatherYaw);
		const auto second = get_direction(volume.weatherPitch2, volume.weatherYaw2);
		const auto wind = DirectX::XMConvertToRadians(volume.windDirection);
		weather.emplace();
		weather->rows = // 0x141CF0060
		{{
			{volume.rain, volume.windSpeed, std::sin(wind), std::cos(wind)},
			{volume.weatherTiling, first[0], first[1], first[2]},
			{second[0], second[1], second[2], 0.0f},
			{volume.weatherTint[0], volume.weatherTint[1], volume.weatherTint[2], 0.0f},
			{volume.weatherTint2[0], volume.weatherTint2[1], volume.weatherTint2[2], 0.0f},
		}};

		const auto add_texture = [&](const std::size_t index, const std::string_view name, GfxImage* image, const char* default_image) // 0x141CB7100
		{
			weather->textures[index].nameHash = hash_name(name);
			weather->textures[index].image = image ? image : iw7::find_asset<GfxImage>(ASSET_TYPE_IMAGE, default_image);
		};
		add_texture(0, "gWeatherGlossMap", volume.weatherGlossMap, "$white");
		add_texture(1, "gWeatherColorMap", volume.weatherColorMap, "$gray");
		add_texture(2, "gWeatherNormalMap", volume.weatherNormalMap, "$identitynormalmap");
		add_texture(3, "gWeatherGlossMap2", volume.weatherGlossMap2, "$white");
		add_texture(4, "gWeatherColorMap2", volume.weatherColorMap2, "$gray");
		add_texture(5, "gWeatherNormalMap2", volume.weatherNormalMap2, "$identitynormalmap");
	}

	const MaterialTextureDef* find_texture(const Material* asset, const std::string& name)
	{
		const auto find = [&](const std::uint32_t hash)
		{
			const auto end = asset->textureTable + asset->textureCount;
			const auto texture = std::find_if(asset->textureTable, end, [&](const MaterialTextureDef& def) { return def.nameHash == hash; });
			return texture == end ? nullptr : texture;
		};

		if (const auto* texture = find(hash_name(name)))
		{
			return texture;
		}

		if (weather && name.starts_with("gWeather"))
		{
			const auto texture = std::ranges::find(weather->textures, hash_name(name), &MaterialTextureDef::nameHash);
			return texture != weather->textures.end() && texture->image ? &*texture : nullptr;
		}

		return name.ends_with("Sampler") ? find(hash_name(name.substr(0, name.size() - 7))) : nullptr;
	}

	std::string use_image(const MaterialTextureDef* def)
	{
		return get_image(def);
	}

	std::string use_image(const GfxImage* image)
	{
		return convert_image(image).value_or("");
	}

	std::string use_reversed_image(const MaterialTextureDef* def, const std::uint32_t columns, const std::uint32_t rows)
	{
		if (!def || !def->image || !def->image->name || def->image->name[0] == ',')
		{
			return get_image(def);
		}

		const auto [entry, inserted] = reversed_images.try_emplace({def->image, columns, rows});
		if (inserted)
		{
			entry->second = convert_image(def->image, atlas_size{columns, rows});
		}

		return entry->second ? *entry->second : get_image(def);
	}

	bool is_srgb_image(const MaterialTextureDef* def)
	{
		return def && def->image && is_srgb(static_cast<DXGI_FORMAT>(def->image->format));
	}

	std::uint8_t find_sampler_state(const Material* asset, const std::string& sampler)
	{
		for (auto i = 0; i < asset->samplerCount; i++)
		{
			if (asset->samplerTable[i].nameHash == hash_name(sampler))
			{
				return get_sampler_state(asset->samplerTable[i].samplerState);
			}
		}

		return get_sampler_state(0);
	}

	std::uint32_t count_digits(const Material* asset)
	{
		const auto surface = find_surface(asset);
		const auto forward = surface ? std::nullopt : surface_shader::find_forward(asset);
		if (!surface && !forward)
		{
			return 0;
		}

		const auto& program = get_shader(surface ? surface->shader : forward->shader).program;
		const auto* globals = program ? program->find_cbuffer("$Globals") : nullptr;
		if (!globals || !program->find_binding(script_constants, binding_structured))
		{
			return 0;
		}

		const auto count = std::ranges::find(globals->variables, "numDigits", &shader_eval::cbuffer_variable::name);
		const auto constants = surface ? get_constants(asset, *surface) : std::string(get_own_constants(asset, forward->technique));
		std::uint32_t digits = 0;
		if (count != globals->variables.end() && count->offset + sizeof(digits) <= constants.size())
		{
			std::memcpy(&digits, constants.data() + count->offset, sizeof(digits));
		}

		return digits;
	}

	std::string use(const Material* asset, const std::string& name, const bool model, const int digit, const shader_join::vertex_wind* sway)
	{
		dump(asset, name, model, digit, sway);
		return name;
	}

	bool use_faded(const Material* asset, const std::string& from, const std::string& name, const probe_fade& between)
	{
		if (!asset || asset->cameraRegion == CAMERA_REGION_NOT_DRAWN || shows_live_picture(asset) || surface_shader::writes_only_stencil(asset))
		{
			return false;
		}

		if (const auto entry = dumped_materials.find(from); entry == dumped_materials.end() || !entry->second)
		{
			return false;
		}

		fade = &between;
		fade_source = from;
		const auto _ = gsl::finally([] { fade = nullptr; });
		return convert(asset, name, false, 0, nullptr);
	}

	void set_dumped(const std::string& name)
	{
		dumped_materials.emplace(name, true);
	}

	void use_invisible(const std::string& name)
	{
		write_invisible(name, true);
		set_dumped(name);
	}

	bool use_camo_pattern(const Material* asset, const std::string& name, const weapon_values& values)
	{
		takes_camo_pattern = true;
		const auto _ = gsl::finally([] { takes_camo_pattern = false; });
		return use_weapon(asset, name, values);
	}

	bool use_weapon(const Material* asset, const std::string& name, const weapon_values& values)
	{
		shader_values = values;
		const auto _ = gsl::finally([] { shader_values.reset(); });
		return dump(asset, name, true);
	}

	bool use_over_gun(const Material* asset, const std::string& name, const weapon_values& values)
	{
		over_gun = true;
		const auto _ = gsl::finally([] { over_gun = false; });
		return use_weapon(asset, name, values);
	}
}
