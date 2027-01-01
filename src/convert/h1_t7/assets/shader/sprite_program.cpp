#include <std_include.hpp>
#include "sprite_program.hpp"

#include <formats/shaders/dxbc_analysis.hpp>

namespace zonetool::h1::converter::t7::shader
{
	namespace
	{
		using alys::shader::assembler;
		using alys::shader::shader_object;
		using dxbc::instruction_list;
		using dxbc::instruction_t;
		using dxbc::operand_t;

		constexpr auto constant_buffer = 0u;
		constexpr auto exposure = dxbc::constant_row{1, 85};
		constexpr auto picture = 2u; // temps of the stock shaders
		constexpr auto result = 0u;

		auto get_constant(const std::uint32_t row)
		{
			return dxbc::constant_operand({constant_buffer, row});
		}

		std::size_t find_picture_end(const instruction_list& code) // both frames of the picture are blended
		{
			const auto end = std::ranges::find(code, D3D10_SB_OPCODE_ENDIF, [](const instruction_t& instruction) { return static_cast<D3D10_SB_OPCODE_TYPE>(instruction.opcode.type); });
			if (end == code.end() || !dxbc::writes_temp(*(end - 1), picture, 0xF))
			{
				throw std::runtime_error("the stock sprite blends no frames");
			}

			return static_cast<std::size_t>(end - code.begin()) + 1;
		}

		std::size_t find_exposure(const instruction_list& code, const std::size_t begin)
		{
			for (auto i = begin; i < code.size(); i++)
			{
				if (code[i].opcode.type == D3D10_SB_OPCODE_MUL && dxbc::writes_temp(code[i], result, 7) && dxbc::reads_temp(code[i], result, 7)
					&& dxbc::is_constant(code[i].operands[2], exposure) && dxbc::get_read_mask(code[i], code[i].operands[2]))
				{
					return i;
				}
			}

			throw std::runtime_error("the stock sprite has no exposure");
		}

		auto select_component(const operand_t& written) // the component that an instruction writes
		{
			constexpr std::array names{"xxxx", "yyyy", "zzzz", "wwww"};
			return asm_::r(written.indices[0].value.uint32).select(names.at(std::countr_zero(static_cast<std::uint32_t>(written.components.mask))));
		}

		operand_t find_facing(const instruction_list& code, const std::size_t end) // cosine between view and sprite
		{
			const operand_t* facing = nullptr;
			for (auto i = 0u; i < end; i++)
			{
				if (code[i].opcode.type == D3D10_SB_OPCODE_IF || code[i].opcode.type == D3D10_SB_OPCODE_SAMPLE_D)
				{
					break;
				}

				if (code[i].opcode.type == D3D10_SB_OPCODE_DP3)
				{
					facing = &code[i].operands[0];
				}
			}

			if (!facing)
			{
				throw std::runtime_error("the stock sprite has no view angle");
			}

			return *facing;
		}

		instruction_t find_depth_read(const instruction_list& code)
		{
			const auto read = std::ranges::find(code, D3D10_SB_OPCODE_LD, [](const instruction_t& instruction) { return static_cast<D3D10_SB_OPCODE_TYPE>(instruction.opcode.type); });
			if (read == code.end())
			{
				throw std::runtime_error("the stock sprite reads no depth");
			}

			return *read;
		}

		void write_distance(assembler& a, const std::uint32_t value, const std::uint32_t scratch) // x, in units
		{
			const auto depth = asm_::r(value), work = asm_::r(scratch);
			a.ge(work.x(), depth.select("xxxx"), asm_::l(0.984375f));
			a.mad(work.y(), depth.select("xxxx"), asm_::l(64.0f), asm_::l(-63.0f));
			a.mul(work.z(), depth.select("xxxx"), asm_::l(64.0f / 63.0f));
			a.movc(depth.x(), work.select("xxxx"), work.select("yyyy"), work.select("zzzz"));
			a.max(depth.x(), depth.select("xxxx"), asm_::l(1.0e-6f));
			a.div(depth.x(), asm_::l(1.0f), depth.select("xxxx"));
		}

		void write_opacity(assembler& a, const sprite_look& look, const std::uint32_t scratch, const operand_t& facing_value)
		{
			const auto texel = asm_::r(picture), work = asm_::r(scratch), depth = asm_::r(scratch + 1);
			const auto color = asm_::v(1);
			const auto shape = get_constant(1);
			const auto facing = select_component(facing_value);
			a.mul(work.x(), facing, facing);
			a.mad_sat(work.x(), work.select("xxxx"), shape.select("xxxx"), shape.select("yyyy"));
			if (look.squares_alpha)
			{
				a.mul(texel.w(), texel.select("wwww"), texel.select("wwww"));
			}

			if (look.dissolves)
			{
				a.min(work.y(), color.select("wwww"), asm_::l(0.999f));
				a.add(work.z(), texel.select("wwww"), work.select("yyyy"));
				a.add(work.z(), work.select("zzzz"), asm_::l(-1.0f));
				a.max(work.y(), work.select("yyyy"), asm_::l(0.001f));
				a.div(work.z(), work.select("zzzz"), work.select("yyyy"));
				a.mul_sat(work.z(), work.select("zzzz"), asm_::l(1.0f));
				a.mul(work.z(), work.select("zzzz"), shape.select("zzzz"));
				a.mad(work.w(), work.select("zzzz"), color.select("wwww"), work.select("zzzz").neg());
				a.mad(texel.w(), shape.select("wwww"), work.select("wwww"), work.select("zzzz"));
			}

			a.mul(texel.w(), texel.select("wwww"), color.select("wwww"));
			a.mul(texel.w(), texel.select("wwww"), work.select("xxxx"));
			a.ftoi(depth.xy(), asm_::v(0).xyxx());
			a.mov(depth.zw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
		}

		void write_feather(assembler& a, const std::uint32_t scratch, const operand_t& depth_value) // near the ground the sprite fades
		{
			const auto texel = asm_::r(picture), depth = asm_::r(scratch + 1), scene = asm_::r(scratch + 2);
			const auto distance = get_constant(0);
			a.mov(scene.x(), select_component(depth_value));
			write_distance(a, scratch + 2, scratch + 1);
			a.mov(depth.w(), scene.select("xxxx"));
			a.mov(scene.x(), asm_::v(0).select("zzzz"));
			write_distance(a, scratch + 2, scratch + 1);
			a.add(depth.w(), depth.select("wwww"), scene.select("xxxx").neg());
			a.mad_sat(depth.w(), depth.select("wwww"), distance.select("zzzz"), distance.select("wwww"));
			a.mul(texel.w(), texel.select("wwww"), depth.select("wwww"));
			a.max(texel.w(), texel.select("wwww"), asm_::l(0.0f));
		}

		void write_color(assembler& a, const sprite_look& look, const std::uint32_t scratch, const bool has_light_texture)
		{
			const auto texel = asm_::r(picture), angle = asm_::r(scratch), light = asm_::r(scratch + 3), work = asm_::r(scratch + 1), color = asm_::r(result);
			const auto scales = get_constant(0);
			a.mul(light.xyz(), has_light_texture ? light.xyzx() : asm_::v(1).xyzx(), scales.select("xxxx"));
			a.mul(work.xyz(), asm_::v(2).xyzx(), asm_::v(5).select("wwww"));
			a.mad(light.xyz(), work.xyzx(), scales.select("yyyy"), light.xyzx());
			a.mad(work.xyz(), angle.select("xxxx"), get_constant(2).xyzx(), get_constant(3).xyzx());
			a.mul(light.xyz(), light.xyzx(), work.xyzx());
			if (!look.is_linear)
			{
				a.log(texel.xyz(), texel.xyzx());
				a.mul(texel.xyz(), texel.xyzx(), asm_::l(2.2f, 2.2f, 2.2f, 0.0f));
				a.exp(texel.xyz(), texel.xyzx());
			}

			a.mul(light.xyz(), light.xyzx(), texel.xyzx());
			a.mul(color.xyz(), light.xyzx(), texel.select("wwww"));
			if (look.has_fog)
			{
				if (look.is_additive)
				{
					a.mul(color.xyz(), color.xyzx(), asm_::v(3).select("wwww"));
					a.mul(color.xyz(), color.xyzx(), asm_::v(10).xyzx());
				}
				else
				{
					a.mul(work.xyz(), texel.select("wwww"), asm_::v(3).xyzx());
					a.add(color.xyz(), color.xyzx(), work.xyzx().neg());
					a.mad(color.xyz(), asm_::v(3).select("wwww"), color.xyzx(), work.xyzx());
					a.mul(work.xyz(), texel.select("wwww"), asm_::v(11).xyzx());
					a.mad(color.xyz(), color.xyzx(), asm_::v(10).xyzx(), work.xyzx());
				}
			}

			if (look.is_additive) // the state of BO3 is one, one less alpha
			{
				a.mov(texel.w(), asm_::l(0.0f));
			}
		}
	}

	std::string make_sprite_program(const std::string& stock_program, const sprite_look& look)
	{
		auto pixel = shader_object::parse(stock_program);
		auto& code = pixel.get_instructions();
		const auto begin = find_picture_end(code);
		const auto end = find_exposure(code, begin);
		const auto facing = find_facing(code, begin);
		const auto has_light_texture = std::ranges::any_of(code, [](const instruction_t& instruction) { return instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE; });
		const auto scratch = dxbc::add_temps(code, 4);
		auto depth_read = find_depth_read(code);
		depth_read.operands[0].indices[0].value.uint32 = scratch + 2;
		depth_read.operands[1].indices[0].value.uint32 = scratch + 1;
		auto sprite = dxbc::assemble([&](assembler& a)
		{
			if (has_light_texture)
			{
				a.mov(asm_::r(scratch + 3).xyz(), asm_::r(1).xyzx()); // light x color of the vertex
			}

			write_opacity(a, look, scratch, facing);
		});
		sprite.push_back(depth_read);
		std::ranges::move(dxbc::assemble([&](assembler& a)
		{
			write_feather(a, scratch, depth_read.operands[0]);
			write_color(a, look, scratch, has_light_texture);
		}), std::back_inserter(sprite));
		dxbc::replace_range(code, begin, end, sprite);
		dxbc::remove_dead_code(code);
		dxbc::remove_unused_declarations(code);
		dxbc::compact_temps(code);
		return pixel.serialize();
	}
}
