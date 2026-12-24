#include <std_include.hpp>
#include "water_surface.hpp"

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::shader_object;
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t rdef_chunk = 'FEDR';

		struct input_slots
		{
			std::uint32_t position;
			std::uint32_t uv;
			std::uint32_t uv_shift;
			std::uint32_t eye;
			std::set<std::uint32_t> made; // registers with coordinates of the vertex shader
		};

		operand_t make_temp(const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {index});
		}

		operand_t read_temp(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {index});
		}

		operand_t read_constant(const std::uint32_t buffer, const std::uint32_t row, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components, {buffer, row});
		}

		operand_t literal(const float value)
		{
			return detail::create_literal_operand(value, value, value, value);
		}

		instruction_t make(const std::uint32_t opcode, std::vector<operand_t> operands)
		{
			auto instruction = detail::create_instruction(opcode);
			instruction.operands = std::move(operands);
			return instruction;
		}

		bool is_flow_begin(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_IF || opcode == D3D10_SB_OPCODE_LOOP || opcode == D3D10_SB_OPCODE_SWITCH;
		}

		bool is_flow_end(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_ENDIF || opcode == D3D10_SB_OPCODE_ENDLOOP || opcode == D3D10_SB_OPCODE_ENDSWITCH;
		}

		std::uint32_t get_index(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		bool is_made(const std::string_view name, const std::uint32_t index) // shore and foam coordinates, wave crest
		{
			return name == "TEXCOORD" && index >= 6 && index <= 9;
		}

		input_slots find_inputs(shader_object& shader)
		{
			const auto find = [&](const std::string_view name, const std::uint32_t index)
			{
				for (const auto& element : shader.get_signature(alys::shader::chunk_isgn))
				{
					if (element.name == name && element.semantic_index == index)
					{
						return element;
					}
				}

				throw std::runtime_error(std::format("the water shader has no input {}{}", name, index));
			};

			const auto uv = find("TEXCOORD", 0);
			input_slots result{find("SV_POSITION", 0).register_, uv.register_, static_cast<std::uint32_t>(std::countr_zero(uv.mask)), find("OFFPOSITION", 0).register_};
			for (const auto& element : shader.get_signature(alys::shader::chunk_isgn))
			{
				if (is_made(element.name, element.semantic_index))
				{
					result.made.insert(element.register_);
				}
			}
			return result;
		}

		std::size_t find_light(const std::vector<instruction_t>& instructions, const std::uint32_t position) // the light loops start with the screen tile
		{
			auto depth = 0;
			for (auto i = 0u; i < instructions.size(); i++)
			{
				const auto& instruction = instructions[i];
				depth += is_flow_begin(instruction.opcode.type) ? 1 : is_flow_end(instruction.opcode.type) ? -1 : 0;
				if (depth == 0 && instruction.opcode.type == D3D10_SB_OPCODE_FTOU && instruction.operands.at(1).type == D3D10_SB_OPERAND_TYPE_INPUT
					&& get_index(instruction.operands[1]) == position)
				{
					return i;
				}
			}

			throw std::runtime_error("the water shader has no light loop");
		}

		std::size_t find_sample(const std::vector<instruction_t>& instructions, const std::uint32_t slot)
		{
			const auto sample = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE && get_index(instruction.operands.at(2)) == slot;
			});
			if (sample == instructions.end())
			{
				throw std::runtime_error(std::format("the water shader does not sample t{}", slot));
			}

			return static_cast<std::size_t>(sample - instructions.begin());
		}

		std::uint32_t find_normal(const std::vector<instruction_t>& instructions, const std::size_t before)
		{
			for (auto i = before; i > 0; i--)
			{
				const auto& instruction = instructions[i - 1];
				if (instruction.opcode.type == D3D10_SB_OPCODE_MUL && instructions[i - 2].opcode.type == D3D10_SB_OPCODE_RSQ && instruction.operands[0].components.mask == 7)
				{
					return get_index(instruction.operands[0]);
				}
			}

			throw std::runtime_error("the water shader has no normal");
		}

		std::uint32_t find_water_color(const std::vector<instruction_t>& instructions, const std::size_t from, const std::size_t to, const std::uint32_t foam)
		{
			for (auto i = to; i > from; i--)
			{
				const auto& instruction = instructions[i - 1];
				if (instruction.opcode.type == D3D10_SB_OPCODE_MAD && instruction.operands[0].components.mask == 7 && get_index(instruction.operands[0]) != foam)
				{
					return get_index(instruction.operands[0]);
				}
			}

			throw std::runtime_error("the water shader has no water color");
		}

		void replace_inputs(std::vector<instruction_t>& instructions, const input_slots& inputs, const std::uint32_t first_temp)
		{
			for (auto& instruction : instructions)
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT && instruction.opcode.type < D3D10_SB_OPCODE_DCL_RESOURCE && inputs.made.contains(get_index(operand)))
					{
						operand.type = D3D10_SB_OPERAND_TYPE_TEMP;
						operand.indices[0].value.uint32 = first_temp + static_cast<std::uint32_t>(std::distance(inputs.made.begin(), inputs.made.find(get_index(operand))));
					}
				}
			}
		}

		std::vector<instruction_t> make_coordinates(shader_object& shader, const water_layout& layout, const input_slots& inputs, const std::uint32_t first_temp) // vertex shaders 1ac9179326 and dc18010608
		{
			const auto uv = first_temp + static_cast<std::uint32_t>(inputs.made.size()), scroll = uv + 1;
			std::string components = "xyxy";
			for (auto& component : components)
			{
				component = "xyzw"[(component == 'x' ? 0 : 1) + inputs.uv_shift];
			}

			std::vector<instruction_t> result;
			if (layout.world_uv)
			{
				result.push_back(make(D3D10_SB_OPCODE_ADD, {make_temp(uv, 15), detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, "xyxy", {inputs.eye}),
					read_constant(layout.scene_buffer, layout.eye_row, "xyxy")}));
			}
			else
			{
				result.push_back(make(D3D10_SB_OPCODE_MOV, {make_temp(uv, 15), detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, components, {inputs.uv})}));
			}

			for (auto& element : shader.get_signatures()[alys::shader::chunk_isgn])
			{
				const auto found = inputs.made.find(element.register_);
				if (found == inputs.made.end())
				{
					continue;
				}

				const auto to = make_temp(first_temp + static_cast<std::uint32_t>(std::distance(inputs.made.begin(), found)), element.mask);
				if (!is_made(element.name, element.semantic_index))
				{
					result.push_back(make(D3D10_SB_OPCODE_MOV, {to, detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, "xyzw", {element.register_})}));
					continue;
				}

				element.rw_mask = 0;
				if (element.semantic_index == 6)
				{
					result.push_back(make(D3D10_SB_OPCODE_MAD, {to, read_temp(uv, "xyxy"), read_constant(0, layout.shore_uv_row, "xyxy"), read_constant(0, layout.shore_uv_row, "zwzw")}));
				}
				else if (element.semantic_index == 9)
				{
					result.push_back(make(D3D10_SB_OPCODE_MOV, {to, literal(0.0f)}));
				}
				else
				{
					const auto row = element.semantic_index - 7;
					result.push_back(make(D3D10_SB_OPCODE_MUL, {make_temp(scroll, 15), read_constant(0, layout.foam_scroll_row + row, "xyzw"),
						read_constant(layout.scene_buffer, layout.game_time_row, "wwww")}));
					result.push_back(make(D3D10_SB_OPCODE_MAD, {to, read_temp(uv, "xyzw"), read_constant(0, layout.foam_scale_row + row, "xyzw"), read_temp(scroll, "xyzw")}));
				}
			}

			return result;
		}

		operand_t make_target(const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, mask, {index});
		}
	}

	std::string make_water_surface(const std::string& program, const water_layout& layout)
	{
		auto shader = shader_object::parse(program);
		const auto rdef = shader.get_unknown_chunks()[rdef_chunk];
		auto& instructions = shader.get_instructions();
		const auto inputs = find_inputs(shader);
		instructions.erase(instructions.begin() + find_light(instructions, inputs.position), instructions.end());

		const auto control_sample = find_sample(instructions, layout.control_map);
		const auto color_sample = find_sample(instructions, layout.color_map);
		const auto control = get_index(instructions[control_sample].operands[0]);
		const auto foam = get_index(instructions[color_sample].operands[0]);
		const auto normal = find_normal(instructions, control_sample);
		const auto foam_block = std::ranges::find(instructions.begin() + color_sample, instructions.end(), D3D10_SB_OPCODE_IF, [](const instruction_t& instruction) { return instruction.opcode.type; });
		const auto color = find_water_color(instructions, color_sample, foam_block - instructions.begin(), foam);
		if (foam_block == instructions.end() || instructions.back().opcode.type != D3D10_SB_OPCODE_ENDIF)
		{
			throw std::runtime_error("the water shader has no foam");
		}

		const auto gloss_target = instructions[instructions.size() - 2].operands.at(0);
		const auto gloss = std::string(4, "xyzw"[std::countr_zero(static_cast<std::uint32_t>(gloss_target.components.mask))]);

		const auto temps = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
		const auto first_temp = temps->operands[0].custom.u.value;
		temps->operands[0].custom.u.value += static_cast<std::uint32_t>(inputs.made.size()) + 2;
		replace_inputs(instructions, inputs, first_temp);
		const auto coordinates = make_coordinates(shader, layout, inputs, first_temp);
		const auto begin = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; }) + 1;
		instructions.insert(begin, coordinates.begin(), coordinates.end());

		instructions.push_back(make(D3D10_SB_OPCODE_ADD, {make_temp(first_temp, 7), read_temp(foam, "xyzx"), read_temp(color, "xyzx")}));
		instructions.back().operands[2].extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_NEG), 0, 0});
		instructions.push_back(make(D3D10_SB_OPCODE_MAD, {make_target(0, 7), read_temp(control, "yyyy"), read_temp(first_temp, "xyzx"), read_temp(color, "xyzx")}));
		instructions.push_back(make(D3D10_SB_OPCODE_MOV, {make_target(0, 8), literal(1.0f)}));
		instructions.push_back(make(D3D10_SB_OPCODE_MOV, {make_target(1, 7), read_temp(normal, "xyzx")}));
		instructions.push_back(make(D3D10_SB_OPCODE_MOV, {make_target(1, 8), read_temp(get_index(gloss_target), gloss)}));
		instructions.push_back(make(D3D10_SB_OPCODE_MOV, {make_target(2, 7), read_constant(0, layout.fresnel_row, "zzzz")}));
		instructions.push_back(make(D3D10_SB_OPCODE_MAD, {make_target(2, 8), read_temp(control, "yyyy"), read_constant(0, layout.reflection_row, "yyyy"), read_constant(0, layout.reflection_row, "yyyy")})); // dims only the reflection
		instructions.back().operands[1].extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_NEG), 0, 0});
		instructions.push_back(make(D3D10_SB_OPCODE_RET, {}));

		const auto output = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_OUTPUT, [](const instruction_t& instruction) { return instruction.opcode.type; });
		instructions.insert(output, {make(D3D10_SB_OPCODE_DCL_OUTPUT, {make_target(1, 15)}), make(D3D10_SB_OPCODE_DCL_OUTPUT, {make_target(2, 15)})});
		shader.get_unknown_chunks()[rdef_chunk] = rdef;
		return shader.serialize();
	}
}
