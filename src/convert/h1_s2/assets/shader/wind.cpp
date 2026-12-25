#include <std_include.hpp>

#include "../../include.hpp"
#include "dxbc.hpp"
#include "layout.hpp"
#include "wind.hpp"

namespace zonetool::h1::converter::s2::shader
{
	wind_inputs add_wind_inputs(alys::shader::shader_object::signature& inputs)
	{
		const auto add = [&](const char* name, const std::uint32_t semantic_index)
		{
			signature_element element{};
			element.name = name;
			element.semantic_index = semantic_index;
			element.system_value_type = alys::shader::NONE;
			element.component_type = alys::shader::format_float;
			element.register_ = std::ranges::max(inputs, {}, &signature_element::register_).register_ + 1;
			element.mask = 0xF;
			element.rw_mask = 0x7;
			inputs.emplace_back(element);
			return element.register_;
		};

		wind_inputs result{};
		result.color = add("COLOR", 1);
		return result;
	}

	std::unordered_map<std::uint32_t, std::uint32_t> order_wind_inputs(alys::shader::shader_object::signature& inputs)
	{
		std::vector<signature_element*> order;
		std::vector<signature_element*> system_values;
		signature_element* color = nullptr;
		for (auto& element : inputs)
		{
			if (element.system_value_type != alys::shader::NONE)
			{
				system_values.emplace_back(&element);
			}
			else if (element.name == "COLOR" && element.semantic_index == 1)
			{
				color = &element;
			}
			else
			{
				order.emplace_back(&element);
			}
		}

		const auto by_register = [](const signature_element* element) { return element->register_; };
		std::ranges::sort(order, {}, by_register);
		std::ranges::sort(system_values, {}, by_register);

		const auto find = [&](const char* name, const std::uint32_t index)
		{
			return std::ranges::find_if(order, [&](const signature_element* element)
			{
				return element->name == name && element->semantic_index == index;
			});
		};

		if (color)
		{
			const auto color0 = find("COLOR", 0);
			order.insert(color0 != order.end() ? color0 + 1 : order.begin() + (order.empty() ? 0 : 1), color);
		}

		order.insert(order.end(), system_values.begin(), system_values.end());

		std::unordered_map<std::uint32_t, std::uint32_t> registers;
		for (auto i = 0u; i < order.size(); i++)
		{
			if (!registers.emplace(order[i]->register_, i).second)
			{
				throw std::runtime_error("vertex shader inputs share a register");
			}
		}

		for (auto& element : inputs)
		{
			element.register_ = registers.at(element.register_);
		}

		std::ranges::sort(inputs, {}, &signature_element::register_);
		return registers;
	}

	void remap_input_registers(alys::shader::detail::operand_t& operand, const std::unordered_map<std::uint32_t, std::uint32_t>& registers)
	{
		for (auto& index : operand.indices)
		{
			if (index.extra_operand)
			{
				remap_input_registers(*index.extra_operand, registers);
			}
		}

		if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT)
		{
			operand.indices[0].value.uint32 = registers.at(operand.indices[0].value.uint32);
		}
	}

	bool reads_reactive_motion(const alys::shader::detail::instruction_t& instruction)
	{
		return std::ranges::any_of(instruction.operands, [](const alys::shader::detail::operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == h1_reactive_motion_buffer;
		});
	}

	void emit_foliage_wind(alys::shader::assembler& a, const alys::shader::detail::operand_t& dest, const wind_inputs& inputs,
		const foliage_wind& wind, const std::array<alys::shader::detail::operand_t, 2>& origin, const std::uint32_t temp)
	{
		const auto scales = temp;
		const auto phase = temp + 1;
		const auto angle = temp + 2;
		const auto offset = temp + 3;

		a.push_controls(D3D11_SB_INSTRUCTION_PRECISE_VALUES_MASK >> 11);
		a.mul(asm_::r(scales).xyz(), asm_::v(inputs.color).select("xyzx"), asm_::v(inputs.color).select("xyzx"));
		a.mul(asm_::r(scales).xyz(), asm_::r(scales).select("xyzx"), asm_::l(8.0f, 8.0f, 8.0f, 0.0f));
		a.mul(asm_::r(phase).x(), asm_::v(inputs.color).w(), asm_::l(4.0f));
		a.add(asm_::r(phase).x(), asm_::r(phase).x(), asm_::l(-2.0f));
		a.add(asm_::r(phase).x(), asm_::r(phase).x(), origin[0]);
		a.add(asm_::r(phase).x(), asm_::r(phase).x(), origin[1]);
		a.mul(asm_::r(phase).x(), asm_::r(phase).x(), asm_::r(scales).y());
		a.add(asm_::r(phase).x(), asm_::r(phase).x().neg(), asm_::l(2.0f));
		a.mul(asm_::r(phase).y(), asm_::cb(s2_stable_constant_buffer, wind.time_row).w(), asm_::r(scales).z());
		a.add(asm_::r(phase).y(), asm_::r(phase).y(), asm_::l(0.5f));
		a.mul(asm_::r(angle).xyz(), asm_::r(phase).select("xxxx"), asm_::l(0.576627f, 1.313061f, 3.115890f, 0.0f));
		a.mul(asm_::r(offset).xyz(), asm_::r(phase).select("yyyy"), asm_::l(0.9f, 1.5f, 1.2f, 0.0f));
		a.add(asm_::r(angle).xyz(), asm_::r(angle).select("xyzx"), asm_::r(offset).select("xyzx"));
		a.frc(asm_::r(angle).xyz(), asm_::r(angle).select("xyzx"));
		a.mul(asm_::r(angle).xyz(), asm_::r(angle).select("xyzx"), asm_::l(6.283185f, 6.283185f, 6.283185f, 0.0f));
		a.sincos(asm_::r(offset).xyz(), asm_::r(phase).xyz(), asm_::r(angle).select("xyzx"));
		a.mul(asm_::r(offset).xyz(), asm_::r(offset).select("xyzx"), asm_::l(4.330127f, 0.981495f, 0.981495f, 0.0f)); // H1 sub_140096610
		a.mul(dest, asm_::r(offset).select("xyzx"), asm_::r(scales).select("xxxx"));
		a.pop_controls();
	}
}
