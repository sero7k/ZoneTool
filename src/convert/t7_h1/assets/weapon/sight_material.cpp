#include <std_include.hpp>
#include "sight_material.hpp"
#include "../techset.hpp"

#include <iw7_h1/assets/material/state_bits.hpp>

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::sight_material
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stage = zonetool::iw7::converter::h1;
		namespace detail = alys::shader::detail;
		using detail::instruction_t;
		using detail::operand_t;

		constexpr auto light_techset = "mc_l_sm_lmpb_r0c0n0sd0om0_nfwpf";
		constexpr auto color_map = 0xA0AB1041u;
		constexpr auto stencil_bit = 0x80u;
		constexpr auto body_heat = 0.29f; // mean of BO3's cloth heat maps

		enum : std::uint32_t
		{
			code_buffer = 2,
			image_slot = 4,
			scene_slot = 5,
		};

		utils::memory::allocator memory;

		bool is_picture(const kind type)
		{
			return type == kind::picture || type == kind::added_picture || type == kind::solid_picture;
		}

		operand_t temp(const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {0u});
		}

		operand_t temp(const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {0u});
		}

		operand_t input(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, components, {index});
		}

		operand_t output(const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, mask, {0u});
		}

		operand_t literal(const float x, const float y, const float z, const float w)
		{
			return detail::create_literal_operand(x, y, z, w);
		}

		operand_t literal(const float value)
		{
			return literal(value, value, value, value);
		}

		operand_t sampler(const std::uint32_t slot)
		{
			auto result = detail::create_operand(D3D10_SB_OPERAND_TYPE_SAMPLER, 0u, {slot});
			result.components.type = D3D10_SB_OPERAND_0_COMPONENT;
			return result;
		}

		instruction_t make(const std::uint32_t opcode, std::vector<operand_t> operands)
		{
			auto instruction = detail::create_instruction(opcode);
			instruction.operands = std::move(operands);
			return instruction;
		}

		std::optional<std::uint32_t> try_find_input(alys::shader::shader_object& shader, const std::string_view name, const std::uint32_t index)
		{
			for (const auto& element : shader.get_signatures()['NGSI'])
			{
				if (!_stricmp(element.name.data(), name.data()) && element.semantic_index == index)
				{
					return element.register_;
				}
			}

			return {};
		}

		std::uint32_t find_input(alys::shader::shader_object& shader, const std::string_view name, const std::uint32_t index)
		{
			if (const auto found = try_find_input(shader, name, index))
			{
				return *found;
			}

			throw std::runtime_error(std::format("the light shader has no input {}{}", name, index));
		}

		std::vector<instruction_t> make_coordinate(alys::shader::shader_object& shader)
		{
			if (const auto coordinate = try_find_input(shader, "TEXCOORD", 0))
			{
				return {make(D3D10_SB_OPCODE_MOV, {temp(3), input(*coordinate, "xyxx")})};
			}

			return // models pack the coordinate
			{
				make(D3D10_SB_OPCODE_MOV, {temp(1), input(find_input(shader, "TEXCOORD", 1), "wwww")}),
				make(D3D10_SB_OPCODE_MOV, {temp(2), input(find_input(shader, "TEXCOORD", 5), "wwww")}),
			};
		}

		std::vector<instruction_t> make_heat(const kind type, const std::uint32_t position, const std::uint32_t normal, const operand_t& scene_light)
		{
			if (type == kind::body) // heat map * (1 + 0.25 * dot(normal, 1)), bf78f82330
			{
				return
				{
					make(D3D10_SB_OPCODE_DP3, {temp(8), input(normal, "xyzx"), input(normal, "xyzx")}),
					make(D3D10_SB_OPCODE_RSQ, {temp(8), temp("wwww")}),
					make(D3D10_SB_OPCODE_MUL, {temp(7), input(normal, "xyzx"), temp("wwww")}),
					make(D3D10_SB_OPCODE_DP3, {temp(1), temp("xyzx"), literal(1.0f)}),
					make(D3D10_SB_OPCODE_MAD, {temp(1), temp("xxxx"), literal(0.25f * body_heat), literal(body_heat)}),
				};
			}

			auto light = make(D3D10_SB_OPCODE_DIV, {temp(1), temp("xxxx"), scene_light});
			return // dae415ae34
			{
				make(D3D10_SB_OPCODE_FTOI, {temp(3), input(position, "xyxx")}),
				make(D3D10_SB_OPCODE_MOV, {temp(12), literal(0.0f)}),
				make(D3D10_SB_OPCODE_LD, {temp(7), temp("xyzw"), detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {scene_slot})}),
				make(D3D10_SB_OPCODE_DP3, {temp(1), temp("xyzx"), literal(0.299f, 0.587f, 0.114f, 0.0f)}),
				std::move(light),
			};
		}

		bool is_kept(const instruction_t& instruction)
		{
			const auto opcode = instruction.opcode.type;
			return opcode == D3D10_SB_OPCODE_DCL_GLOBAL_FLAGS || opcode == D3D10_SB_OPCODE_DCL_TEMPS || opcode == D3D10_SB_OPCODE_DCL_OUTPUT
				|| opcode == D3D10_SB_OPCODE_DCL_INPUT_PS || opcode == D3D10_SB_OPCODE_DCL_INPUT_PS_SIV;
		}

		std::string make_pixel_shader(const std::string& stock, const kind type, const std::uint32_t light_row)
		{
			auto shader = alys::shader::shader_object::parse(stock);
			auto& list = shader.get_instructions();
			const auto scene_light = detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xxxx", {code_buffer, light_row});

			std::vector<instruction_t> result;
			for (auto instruction : list)
			{
				const auto opcode = instruction.opcode.type;
				const auto is_slot = [&](const std::uint32_t slot) { return instruction.operands[0].indices[0].value.uint32 == slot; };
				if (opcode == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER && is_slot(code_buffer))
				{
					instruction.operands[0].indices[1].value.uint32 = light_row + 1;
					result.push_back(instruction);
				}
				else if ((opcode == D3D10_SB_OPCODE_DCL_SAMPLER || opcode == D3D10_SB_OPCODE_DCL_RESOURCE) && is_slot(image_slot))
				{
					result.push_back(instruction);
					if (opcode == D3D10_SB_OPCODE_DCL_RESOURCE && type == kind::screen)
					{
						result.push_back(instruction);
						result.back().operands[0].indices[0].value.uint32 = scene_slot;
					}
				}
				else if (is_kept(instruction))
				{
					result.push_back(instruction);
				}
			}

			auto coordinate = make_coordinate(shader);
			if (!is_picture(type))
			{
				coordinate = make_heat(type, find_input(shader, "SV_Position", 0), find_input(shader, "TEXCOORD", 1), scene_light);
				coordinate.push_back(make(D3D10_SB_OPCODE_MOV, {temp(2), literal(0.5f)}));
			}
			result.insert(result.end(), coordinate.begin(), coordinate.end());
			result.push_back(make(D3D10_SB_OPCODE_SAMPLE, {temp(15), temp("xyxx"), detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {image_slot}),
				sampler(image_slot)}));
			if (is_picture(type))
			{
				result.push_back(make(D3D10_SB_OPCODE_LOG, {temp(7), temp("xyzx")}));
				result.push_back(make(D3D10_SB_OPCODE_MUL, {temp(7), temp("xyzx"), literal(2.2f)}));
				result.push_back(make(D3D10_SB_OPCODE_EXP, {temp(7), temp("xyzx")}));
			}
			result.push_back(make(D3D10_SB_OPCODE_MUL, {output(7), temp("xyzx"), scene_light}));
			result.push_back(make(D3D10_SB_OPCODE_MOV, {output(8), is_picture(type) ? temp("wwww") : literal(1.0f)}));
			result.push_back(detail::create_instruction(D3D10_SB_OPCODE_RET));
			list = std::move(result);
			return shader.serialize();
		}

		target::MaterialShaderArgument make_arg(const std::uint8_t type, const std::uint32_t dest)
		{
			target::MaterialShaderArgument arg{};
			arg.type = type;
			arg.shader = target::MTL_SHADER_STAGE_PIXEL;
			arg.dest = static_cast<std::uint16_t>(dest);
			return arg;
		}

		std::uint32_t write_args(target::MaterialPass& pass, const kind type)
		{
			const auto is_vertex = [](const target::MaterialShaderArgument& arg) { return !(arg.shader & target::MTL_SHADER_STAGE_PIXEL); };
			auto* const objects = pass.args + pass.perPrimArgCount;
			auto* const stock_stable = objects + pass.perObjArgCount;
			std::vector args(pass.args, objects);
			std::copy_if(objects, stock_stable, std::back_inserter(args), is_vertex);
			pass.perObjArgCount = static_cast<std::uint8_t>(args.size() - pass.perPrimArgCount);
			auto object_rows = 0u;
			for (const auto& arg : std::span(args).subspan(pass.perPrimArgCount))
			{
				object_rows = std::max<std::uint32_t>(object_rows, arg.dest + arg.u.codeConst.rowCount);
			}
			pass.perObjArgSize = static_cast<std::uint16_t>(object_rows * sizeof(vec4_t));

			std::vector<target::MaterialShaderArgument> stable;
			std::copy_if(stock_stable, stock_stable + pass.stableArgCount, std::back_inserter(stable), is_vertex);

			const auto light_row = (pass.stableArgSize + sizeof(vec4_t) - 1) / sizeof(vec4_t);
			auto light = make_arg(target::MTL_ARG_CODE_CONST, static_cast<std::uint32_t>(light_row));
			light.u.codeConst.index = target::CONST_SRC_CODE_HDR_STAGE_PARMS;
			light.u.codeConst.rowCount = 1;
			stable.push_back(light);
			if (type == kind::screen)
			{
				auto scene = make_arg(target::MTL_ARG_CODE_TEXTURE, scene_slot);
				scene.u.codeSampler = target::TEXTURE_SRC_CODE_RESOLVED_POST_SUN;
				stable.push_back(scene);
			}
			for (const auto texture : {target::MTL_ARG_MATERIAL_TEXTURE, target::MTL_ARG_MATERIAL_SAMPLER})
			{
				stable.push_back(make_arg(static_cast<std::uint8_t>(texture), image_slot));
				stable.back().u.nameHash = color_map;
			}
			std::ranges::stable_sort(stable, {}, &target::MaterialShaderArgument::type);

			args.insert(args.end(), stable.begin(), stable.end());
			pass.args = memory.allocate_array<target::MaterialShaderArgument>(args.size());
			std::ranges::copy(args, pass.args);
			pass.stableArgCount = static_cast<std::uint8_t>(stable.size());
			pass.stableArgSize = static_cast<std::uint16_t>((light_row + 1) * sizeof(vec4_t));
			return static_cast<std::uint32_t>(light_row);
		}

		bool has_technique(const std::int32_t index)
		{
			return index >= target::TECHNIQUE_UNLIT && index <= target::TECHNIQUE_EMISSIVE_SHADOW_DFOG;
		}

		target::MaterialTechniqueSet* convert_techset(const std::string& name, const kind type)
		{
			auto& zones = techset::get_zones();
			const auto* stock = zones.find_techset(light_techset);
			const auto* light = stock ? stock->techniques[target::TECHNIQUE_LIT_SUN_DYNAMIC_BRANCHING] : nullptr;
			if (!light || light->hdr.passCount != 1)
			{
				throw std::runtime_error(std::format("H1 techset \"{}\" is missing", light_techset));
			}

			auto* technique = memory.allocate<target::MaterialTechnique>();
			*technique = *light;
			technique->hdr.name = memory.duplicate_string(name);
			technique->hdr.flags = type == kind::screen ? target::MTL_TECHFLAG_NEEDS_RESOLVED_POST_SUN : 0;
			auto& pass = technique->passArray[0];
			const auto pixel = zones.find_shader(target::ASSET_TYPE_PIXELSHADER, pass.pixelShader->name);
			if (pixel.empty())
			{
				throw std::runtime_error(std::format("shader \"{}\" is in no techsets zone", pass.pixelShader->name));
			}

			auto bytecode = make_pixel_shader(pixel, type, write_args(pass, type));
			pass.pixelShader = memory.allocate<target::MaterialPixelShader>();
			pass.pixelShader->name = memory.duplicate_string(name + ".hlsl");
			pass.customSamplerFlags = 0;
			pass.customBufferFlags &= ~target::CUSTOM_BUFFER_MATERIAL;
			auto shader = *pass.pixelShader;
			shader.prog.loadDef.program = reinterpret_cast<unsigned char*>(bytecode.data());
			shader.prog.loadDef.programSize = static_cast<std::uint32_t>(bytecode.size());
			target::pixel_shader::dump(&shader);

			auto* result = memory.allocate<target::MaterialTechniqueSet>();
			*result = *stock;
			result->name = memory.duplicate_string(name);
			for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
			{
				result->techniques[i] = has_technique(i) ? technique : nullptr;
			}

			zones.dump_shaders(stock);
			target::techset::dump(result);
			return result;
		}

		std::uint32_t make_blend(const kind type)
		{
			const auto from = type == kind::solid_picture ? target::GFXS_BLEND_ONE : target::GFXS_BLEND_SRCALPHA;
			const auto to = type == kind::solid_picture ? target::GFXS_BLEND_ZERO : type == kind::added_picture ? target::GFXS_BLEND_ONE : target::GFXS_BLEND_INVSRCALPHA;
			return (static_cast<std::uint32_t>(from) << target::GFXS3_SRCBLEND_RGB_SHIFT) | (static_cast<std::uint32_t>(to) << target::GFXS3_DSTBLEND_RGB_SHIFT)
				| (static_cast<std::uint32_t>(target::GFXS_BLENDOP_ADD) << target::GFXS3_BLENDOP_RGB_SHIFT);
		}

		stage::material::load_bits make_state(const kind type)
		{
			auto state = stage::material::default_state();
			if (is_picture(type))
			{
				state[target::GFXS_RAWBITS_BLEND_INDEX] = (state[target::GFXS_RAWBITS_BLEND_INDEX] & ~target::GFXS3_BLEND_RGB_MASK) | make_blend(type);
			}
			else
			{
				const auto pass = type == kind::screen ? target::GFXS_STENCILOP_REPLACE : target::GFXS_STENCILOP_KEEP;
				const auto test = type == kind::screen ? target::GFXS_STENCILFUNC_ALWAYS : target::GFXS_STENCILFUNC_EQUAL;
				state[target::GFXS_RAWBITS_DEPTH_STENCIL_INDEX] = target::GFXS1_DEPTHTEST_LESSEQUAL | target::GFXS1_STENCIL_FRONT_ENABLE | target::GFXS1_STENCIL_BACK_ENABLE
					| (static_cast<std::uint32_t>(pass) << target::GFXS1_STENCIL_FRONT_PASS_SHIFT) | (static_cast<std::uint32_t>(test) << target::GFXS1_STENCIL_FRONT_FUNC_SHIFT)
					| (static_cast<std::uint32_t>(pass) << target::GFXS1_STENCIL_BACK_PASS_SHIFT) | (static_cast<std::uint32_t>(test) << target::GFXS1_STENCIL_BACK_FUNC_SHIFT);
				state[2] = stencil_bit | (stencil_bit << target::GFXS2_STENCIL_WRITEMASK_SHIFT) | (stencil_bit << target::GFXS2_STENCIL_REF_SHIFT);
			}
			state[target::GFXS_RAWBITS_BLEND_INDEX] |= target::GFXS3_BLEND_COLORWRITE_R | target::GFXS3_BLEND_COLORWRITE_G | target::GFXS3_BLEND_COLORWRITE_B;
			return state;
		}
	}

	void dump(const std::string& name, const std::string& techset_name, const kind type, const std::string& image)
	{
		const auto* stock = techset::get_zones().find_material(light_techset);
		if (!stock)
		{
			throw std::runtime_error(std::format("H1 techset \"{}\" has no material", light_techset));
		}

		utils::memory::allocator allocator;
		auto* material = allocator.allocate<target::Material>();
		material->info.name = allocator.duplicate_string(name);
		material->info.sortKey = type == kind::screen ? target::MTL_SORTKEY_UNKNOWN48 : target::MTL_SORTKEY_UNKNOWN55; // copies the scene (0x1400EAA30)
		material->info.textureAtlasColumnCount = 1;
		material->info.textureAtlasRowCount = 1;
		material->stateFlags = target::STATE_FLAG_CULL_BACK | target::STATE_FLAG_USES_DEPTH_BUFFER | (is_picture(type) ? 0 : target::STATE_FLAG_USES_STENCIL_BUFFER);
		material->cameraRegion = target::CAMERA_REGION_EMISSIVE;
		material->materialType = stock->materialType;
		material->techniqueSet = convert_techset(techset_name, type);
		std::ranges::fill(material->constantBufferIndex, static_cast<unsigned char>(0xFF));
		for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
		{
			material->stateBitsEntry[i] = has_technique(i) ? 0 : 0xFF;
		}

		material->textureCount = 1;
		material->textureTable = allocator.allocate<target::MaterialTextureDef>();
		material->textureTable->nameHash = color_map;
		material->textureTable->nameStart = 'c';
		material->textureTable->nameEnd = 'p';
		material->textureTable->semantic = target::TS_2D;
		material->textureTable->samplerState = target::SAMPLER_FILTER_LINEAR | target::SAMPLER_CLAMP_U | target::SAMPLER_CLAMP_V;
		material->textureTable->u.image = allocator.allocate<target::GfxImage>();
		material->textureTable->u.image->name = allocator.duplicate_string(image);

		target::material::dump(material);
		stage::material::dump_statebits_map(techset_name, name, {make_state(type)});
		add_csv_row("image", image);
		add_csv_row("techset", techset_name);
		add_csv_row("material", name);
	}

	void finish()
	{
		memory.clear();
	}
}
