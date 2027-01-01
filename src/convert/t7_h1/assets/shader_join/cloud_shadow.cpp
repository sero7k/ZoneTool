#include <std_include.hpp>
#include "cloud_shadow.hpp"

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t primary_lightmap = 2; // 0x1405C10B0
		constexpr std::uint32_t probe_sampler = 0;

		std::uint32_t slot_of(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		bool is_lightmap_sample(const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE && slot_of(instruction.operands[2]) == primary_lightmap
				&& instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP && std::popcount(instruction.operands[0].components.mask) == 1
				&& instruction.operands[1].type == D3D10_SB_OPERAND_TYPE_INPUT;
		}

		bool reads(const operand_t& operand, const operand_t& target)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP && slot_of(operand) == slot_of(target)
				&& operand.components.names[0] == static_cast<std::uint32_t>(std::countr_zero(static_cast<unsigned int>(target.components.mask)));
		}

		bool writes(const instruction_t& instruction, const operand_t& target)
		{
			return !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP
				&& slot_of(instruction.operands[0]) == slot_of(target) && (instruction.operands[0].components.mask & target.components.mask);
		}

		std::size_t find_live(const instruction_t& difference) // the operand that is not negated
		{
			return difference.operands[1].extensions.empty() ? 1 : 2;
		}

		std::optional<std::size_t> find_blend(const std::vector<instruction_t>& light, const std::size_t sample) // baked + (live - baked) * share
		{
			const auto& baked = light[sample].operands[0];
			for (auto i = sample + 1; i + 1 < light.size() && !writes(light[i], baked); i++)
			{
				const auto& difference = light[i];
				const auto& blend = light[i + 1];
				if (difference.opcode.type != D3D10_SB_OPCODE_ADD)
				{
					continue;
				}

				const auto live = find_live(difference);
				const auto& other = difference.operands[3 - live];
				if (reads(other, baked) && !other.extensions.empty() && difference.operands[live].type == D3D10_SB_OPERAND_TYPE_TEMP && blend.opcode.type == D3D10_SB_OPCODE_MAD
					&& reads(blend.operands[2], difference.operands[0]) && reads(blend.operands[3], baked))
				{
					return i;
				}
			}

			return {};
		}
	}

	bool shade_live_sun(std::vector<instruction_t>& light, const std::uint32_t work)
	{
		const auto sample = std::ranges::find_if(light, is_lightmap_sample);
		if (sample == light.end())
		{
			return false;
		}

		const auto first = static_cast<std::size_t>(sample - light.begin());
		const auto blend = find_blend(light, first);
		if (!blend)
		{
			return false;
		}

		auto cloud = light[first];
		cloud.operands[0] = detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 1u, {work});
		cloud.operands[2] = detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "yyyy", {primary_lightmap});

		auto& live = light[*blend].operands[find_live(light[*blend])];
		auto shade = detail::create_instruction(D3D10_SB_OPCODE_MUL);
		shade.operands = {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 2u, {work}), live,
			detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, "xxxx", {work})};
		live = detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, "yyyy", {work});
		light.insert(light.begin() + static_cast<std::ptrdiff_t>(*blend), std::move(shade));
		light.insert(light.begin() + static_cast<std::ptrdiff_t>(first) + 1, std::move(cloud));
		return true;
	}

	std::optional<std::size_t> find_model_sun(const std::vector<instruction_t>& light)
	{
		for (auto i = light.size(); i-- > 0;)
		{
			const auto& sample = light[i];
			if (sample.opcode.type != D3D10_SB_OPCODE_SAMPLE || slot_of(sample.operands[3]) != probe_sampler
				|| sample.operands[0].type != D3D10_SB_OPERAND_TYPE_TEMP || sample.operands[0].components.mask != 0xF)
			{
				continue;
			}

			const auto& names = sample.operands[2].components.names;
			const auto weight = std::ranges::find(names, 3u); // the baked sun
			if (weight == std::ranges::end(names))
			{
				continue;
			}

			auto baked = sample;
			baked.operands[0].components.mask = 1u << (weight - std::ranges::begin(names));
			auto code = light;
			code[i] = std::move(baked);
			if (const auto blend = find_blend(code, i))
			{
				return blend;
			}
		}

		return {};
	}

	void shade_model_sun(std::vector<instruction_t>& light, const std::size_t blend, const sun_cloud& cloud, const cloud_registers& registers)
	{
		const auto work = registers.work;
		const auto write = [&](const std::uint32_t mask) { return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {work}); };
		const auto read = [&](const char* components) { return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {work}); };
		const auto literal = [](const float x, const float y, const float z, const float w) { return detail::create_literal_operand(x, y, z, w); };
		std::vector<instruction_t> code;
		const auto op = [&](const std::uint32_t opcode, std::vector<operand_t> operands)
		{
			auto& instruction = code.emplace_back(detail::create_instruction(opcode));
			instruction.operands = std::move(operands);
		};

		const auto index = find_live(light[blend]);
		const auto live = light[blend].operands[index];
		if (cloud.has_image)
		{
			const auto& u = cloud.rows[0];
			const auto& v = cloud.rows[1];
			op(D3D10_SB_OPCODE_ADD, {write(7), detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, "xyzx", {registers.view}), registers.eye});
			op(D3D10_SB_OPCODE_DP3, {write(8), read("xyzx"), literal(u[0], u[1], u[2], 0.0f)});
			op(D3D10_SB_OPCODE_DP3, {write(2), read("xyzx"), literal(v[0], v[1], v[2], 0.0f)});
			op(D3D10_SB_OPCODE_ADD, {write(3), read("wyww"), literal(u[3], v[3], 0.0f, 0.0f)});
			op(D3D10_SB_OPCODE_FRC, {write(3), read("xyxx")});
			auto sampler = detail::create_operand(D3D10_SB_OPERAND_TYPE_SAMPLER, 0u, {probe_sampler});
			for (const auto& instruction : light)
			{
				if (instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE && slot_of(instruction.operands[3]) == probe_sampler)
				{
					sampler = instruction.operands[3];
					break;
				}
			}

			op(D3D10_SB_OPCODE_SAMPLE_L, {write(1), read("xyxx"), detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xxxx", {registers.texture}), sampler, detail::create_literal_operand(0.0f)});
			op(D3D10_SB_OPCODE_MAD, {write(1), read("xxxx"), literal(cloud.intensity, cloud.intensity, cloud.intensity, cloud.intensity),
				literal(1.0f - cloud.intensity, 1.0f - cloud.intensity, 1.0f - cloud.intensity, 1.0f - cloud.intensity)});
			op(D3D10_SB_OPCODE_MUL, {write(1), live, read("xxxx")});
		}
		else
		{
			op(D3D10_SB_OPCODE_MUL, {write(1), live, literal(cloud.mean_level, cloud.mean_level, cloud.mean_level, cloud.mean_level)});
		}

		light[blend].operands[index] = read("xxxx");
		light.insert(light.begin() + static_cast<std::ptrdiff_t>(blend), code.begin(), code.end());
	}
}
