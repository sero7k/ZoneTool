#include <std_include.hpp>
#include "effect_shader.hpp"

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::effect_shader
{
	namespace
	{
		using alys::shader::shader_object;
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t code_buffer = 2;
		constexpr std::uint32_t material_buffer = 3;
		constexpr std::uint32_t mask_x = 1;
		constexpr std::uint32_t mask_y = 2;
		constexpr std::uint32_t mask_xy = 3;
		constexpr std::uint32_t mask_xyz = 7;
		constexpr std::uint32_t mask_w = 8;
		constexpr std::uint32_t mask_all = 15;

		operand_t dest(const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {index});
		}

		operand_t output(const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, mask, {0u});
		}

		operand_t reg(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {index});
		}

		operand_t vertex(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, components, {index});
		}

		operand_t constant(const std::uint32_t buffer, const std::uint32_t row, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components, {buffer, row});
		}

		operand_t look(const std::string& components)
		{
			return constant(material_buffer, row_look, components);
		}

		operand_t levels(const std::string& components)
		{
			return constant(material_buffer, row_levels, components);
		}

		operand_t literal(const float x, const float y, const float z, const float w)
		{
			return detail::create_literal_operand(x, y, z, w);
		}

		operand_t literal(const float value)
		{
			return literal(value, value, value, value);
		}

		operand_t negate(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_NEG), 0, 0});
			return operand;
		}

		instruction_t make(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
		{
			auto instruction = detail::create_instruction(opcode);
			instruction.opcode.controls |= saturate ? 1u << (13 - 11) : 0u;
			instruction.operands = std::move(operands);
			return instruction;
		}

		bool is_declaration(const instruction_t& instruction)
		{
			const auto opcode = instruction.opcode.type;
			return (opcode >= D3D10_SB_OPCODE_DCL_RESOURCE && opcode <= D3D10_SB_OPCODE_DCL_GLOBAL_FLAGS)
				|| (opcode >= D3D11_SB_OPCODE_DCL_STREAM && opcode <= D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED);
		}

		std::uint32_t& slot_of(operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		class writer
		{
		public:
			explicit writer(const std::string& stock)
				: shader_(shader_object::parse(stock)), list_(this->shader_.get_instructions())
			{
				const auto temps = std::ranges::find(this->list_, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
				if (temps == this->list_.end())
				{
					throw std::runtime_error("the stock effect shader has no registers");
				}

				this->first_temp_ = temps->operands[0].custom.u.value;
				temps->operands[0].custom.u.value += work_registers;
			}

			std::uint32_t temp(const std::uint32_t index) const
			{
				return this->first_temp_ + index;
			}

			std::uint32_t find_opcode(const std::uint32_t opcode) const
			{
				const auto found = std::ranges::find(this->list_, opcode, [](const instruction_t& instruction) { return instruction.opcode.type; });
				if (found == this->list_.end())
				{
					throw std::runtime_error(std::format("the stock effect shader has no opcode {}", opcode));
				}

				return static_cast<std::uint32_t>(found - this->list_.begin());
			}

			std::uint32_t find_sample(const std::uint32_t slot)
			{
				for (auto i = 0u; i < this->list_.size(); i++)
				{
					auto& instruction = this->list_[i];
					if (instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE && slot_of(instruction.operands.at(2)) == slot)
					{
						return i;
					}
				}

				throw std::runtime_error(std::format("the stock effect shader does not sample t{}", slot));
			}

			instruction_t& at(const std::uint32_t index)
			{
				return this->list_.at(index);
			}

			void cut(const std::uint32_t index)
			{
				this->list_.erase(this->list_.begin() + index, this->list_.end());
			}

			void insert(const std::uint32_t index, const std::vector<instruction_t>& code)
			{
				this->list_.insert(this->list_.begin() + index, code.begin(), code.end());
			}

			std::optional<std::uint32_t> find_input(const std::string_view name, const std::uint32_t index, const std::uint32_t mask)
			{
				for (auto& element : this->shader_.get_signatures()[alys::shader::chunk_isgn])
				{
					if (element.name == name && element.semantic_index == index && (element.mask & mask) == mask)
					{
						element.rw_mask |= mask;
						this->read_input(element.register_, mask);
						return element.register_;
					}
				}

				return {};
			}

			std::uint32_t need_input(const std::string_view name, const std::uint32_t index, const std::uint32_t mask)
			{
				const auto found = this->find_input(name, index, mask);
				if (!found)
				{
					throw std::runtime_error(std::format("the stock effect shader has no input {}{}", name, index));
				}

				return *found;
			}

			void use_rows(const std::uint32_t buffer, const std::uint32_t rows)
			{
				for (auto& instruction : this->list_)
				{
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER && slot_of(instruction.operands[0]) == buffer)
					{
						auto& count = instruction.operands[0].indices[1].value.uint32;
						count = std::max(count, rows);
						return;
					}
				}

				this->insert(this->find_opcode(D3D10_SB_OPCODE_DCL_TEMPS), {make(D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER, {constant(buffer, rows, "xyzw")})});
			}

			void copy_texture(const std::uint32_t from, const std::uint32_t to)
			{
				for (const auto& instruction : this->list_)
				{
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_RESOURCE && instruction.operands[0].indices[0].value.uint32 == from)
					{
						auto copy = instruction;
						slot_of(copy.operands[0]) = to;
						this->insert(this->find_opcode(D3D10_SB_OPCODE_DCL_TEMPS), {copy});
						return;
					}
				}

				throw std::runtime_error(std::format("the stock effect shader does not declare t{}", from));
			}

			void op(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
			{
				this->list_.push_back(make(opcode, std::move(operands), saturate));
			}

			void mov(const operand_t& to, const operand_t& value, const bool saturate = false)
			{
				this->op(D3D10_SB_OPCODE_MOV, {to, value}, saturate);
			}

			void mul(const operand_t& to, const operand_t& a, const operand_t& b, const bool saturate = false)
			{
				this->op(D3D10_SB_OPCODE_MUL, {to, a, b}, saturate);
			}

			void add(const operand_t& to, const operand_t& a, const operand_t& b, const bool saturate = false)
			{
				this->op(D3D10_SB_OPCODE_ADD, {to, a, b}, saturate);
			}

			void mad(const operand_t& to, const operand_t& a, const operand_t& b, const operand_t& c, const bool saturate = false)
			{
				this->op(D3D10_SB_OPCODE_MAD, {to, a, b, c}, saturate);
			}

			void sample(const instruction_t& stock, const std::uint32_t to, const operand_t& coordinate, const std::uint32_t slot)
			{
				auto instruction = stock;
				instruction.operands[0] = dest(to, mask_all);
				instruction.operands[1] = coordinate;
				const auto extensions = instruction.operands[2].extensions;
				instruction.operands[2] = detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {slot});
				instruction.operands[2].extensions = extensions;
				this->list_.push_back(instruction);
			}

			std::string finish()
			{
				this->op(D3D10_SB_OPCODE_RET, {});
				return this->serialize();
			}

			std::string serialize()
			{
				return this->shader_.serialize();
			}

			std::vector<instruction_t> take(const std::uint32_t from)
			{
				std::vector<instruction_t> result(this->list_.begin() + from, this->list_.end());
				this->cut(from);
				return result;
			}

			std::uint32_t size() const
			{
				return static_cast<std::uint32_t>(this->list_.size());
			}

		private:
			static constexpr std::uint32_t work_registers = 6;

			shader_object shader_;
			std::vector<instruction_t>& list_;
			std::uint32_t first_temp_;

			void read_input(const std::uint32_t slot, const std::uint32_t mask)
			{
				for (auto& instruction : this->list_)
				{
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS && slot_of(instruction.operands[0]) == slot)
					{
						instruction.operands[0].components.mask |= mask;
						return;
					}
				}

				auto declaration = make(D3D10_SB_OPCODE_DCL_INPUT_PS, {detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, mask, {slot})});
				declaration.opcode.controls = D3D10_SB_INTERPOLATION_LINEAR;
				this->insert(this->find_opcode(D3D10_SB_OPCODE_DCL_TEMPS), {declaration});
			}
		};

		void linearize(writer& code, const std::uint32_t value, const std::uint32_t mask, const std::uint32_t low, const std::uint32_t high)
		{
			code.mul(dest(low, mask), reg(value, "xyzw"), literal(1.0f / 12.92f));
			code.mad(dest(high, mask), reg(value, "xyzw"), literal(1.0f / 1.055f), literal(0.055f / 1.055f));
			code.op(D3D10_SB_OPCODE_LOG, {dest(high, mask), reg(high, "xyzw")});
			code.mul(dest(high, mask), reg(high, "xyzw"), literal(2.4f));
			code.op(D3D10_SB_OPCODE_EXP, {dest(high, mask), reg(high, "xyzw")});
			code.op(D3D10_SB_OPCODE_GE, {dest(value, mask), literal(0.04045f), reg(value, "xyzw")});
			code.op(D3D10_SB_OPCODE_MOVC, {dest(value, mask), reg(value, "xyzw"), reg(low, "xyzw"), reg(high, "xyzw")});
		}

		struct frame_blend
		{
			std::uint32_t input;
			std::uint32_t coordinate; // register of the next frame
		};

		void sample_frames(writer& code, const instruction_t& stock, const std::uint32_t slot, const bool srgb, const std::uint32_t uv,
			const std::optional<frame_blend>& blend, const std::uint32_t to, const std::uint32_t next)
		{
			const auto low = code.temp(4), high = code.temp(5);
			code.sample(stock, to, vertex(uv, "xyxx"), slot);
			if (srgb)
			{
				linearize(code, to, mask_xyz, low, high);
			}

			if (!blend)
			{
				return;
			}

			code.sample(stock, next, reg(blend->coordinate, "yzyy"), slot);
			if (srgb)
			{
				linearize(code, next, mask_xyz, low, high);
			}

			code.add(dest(next, mask_all), reg(next, "xyzw"), negate(reg(to, "xyzw")));
			code.mad(dest(to, mask_all), vertex(blend->input, "zzzz"), reg(next, "xyzw"), reg(to, "xyzw"));
		}
	}

	std::string make_sprite(const std::string& stock, const sprite_options& options)
	{
		writer code(stock);
		const auto color = code.temp(0), other = code.temp(1), work = code.temp(2), mask = code.temp(3), low = code.temp(4), high = code.temp(5);
		const auto uv = code.need_input("TEXCOORD", 0, mask_xy);
		const auto tint = options.color_row ? 0u : code.need_input("COLOR", 0, mask_all);
		const auto fog = code.find_input("TEXCOORD", 11, mask_xyz);
		const auto fog_light = code.find_input("TEXCOORD", 12, mask_xyz);
		const auto fog_amount = fog && !fog_light ? std::optional(code.need_input("TEXCOORD", 0, mask_w)) : std::nullopt;
		auto next_frame = code.find_input("TEXCOORD", 5, mask_xyz);
		if (!next_frame)
		{
			next_frame = code.find_input("TEXCOORD", 3, mask_xyz);
		}

		code.use_rows(material_buffer, row_count);
		if (options.mask_slot)
		{
			code.copy_texture(options.color_slot, *options.mask_slot);
		}

		const auto first = code.find_sample(options.color_slot);
		const auto stock_sample = code.at(first);
		const auto feather = code.at(first - 1);
		code.cut(first);

		const auto tint_value = [&](const std::string& components)
		{
			return options.color_row ? constant(code_buffer, *options.color_row, components) : vertex(tint, components);
		};

		if (is_declaration(feather))
		{
			code.mov(dest(work, mask_x), literal(1.0f)); // the unlit technique does not read the scene depth
		}
		else
		{
			const auto& result = feather.operands[0];
			if (feather.opcode.type != D3D10_SB_OPCODE_MIN || result.components.mask != mask_x)
			{
				throw std::runtime_error("the stock effect shader has no depth feather before its color");
			}
			code.mov(dest(work, mask_x), reg(result.indices[0].value.uint32, "xxxx"));
		}

		std::optional<frame_blend> blend;
		if (next_frame)
		{
			blend = frame_blend{*next_frame, work};
			code.add(dest(work, mask_y | 4), vertex(uv, "xxyx"), vertex(*next_frame, "xxyx"));
		}

		sample_frames(code, stock_sample, options.color_slot, options.srgb_color, uv, blend, color, other);
		if (options.mask_slot)
		{
			sample_frames(code, stock_sample, *options.mask_slot, options.srgb_mask, uv, blend, mask, other);
		}

		code.op(D3D10_SB_OPCODE_DP3, {dest(other, mask_x), reg(color, "xyzx"), literal(0.2126f, 0.7152f, 0.0722f, 0.0f)});
		code.add(dest(other, mask_xyz), reg(other, "xxxx"), negate(reg(color, "xyzx")));
		code.mad(dest(color, mask_xyz), look("xxxx"), reg(other, "xyzx"), reg(color, "xyzx"));
		if (options.levels || options.dissolve)
		{
			code.op(D3D10_SB_OPCODE_MAX, {dest(other, mask_w), reg(color, "wwww"), literal(0.0001f)});
		}

		if (options.levels)
		{
			code.op(D3D10_SB_OPCODE_DIV, {dest(color, mask_xyz), reg(color, "xyzx"), reg(other, "wwww")}, true);
			code.add(dest(color, mask_xyz), reg(color, "xyzx"), negate(levels("xxxx")), true);
			code.mul(dest(color, mask_xyz), reg(color, "xyzx"), levels("yyyy"));
			code.op(D3D10_SB_OPCODE_MIN, {dest(color, mask_xyz), reg(color, "xyzx"), literal(1.0f)});
			code.mad(dest(color, mask_xyz), reg(color, "xyzx"), levels("zzzz"), levels("wwww"));
			linearize(code, color, mask_xyz, low, high);
			code.mul(dest(color, mask_xyz), reg(color, "xyzx"), reg(color, "wwww"));
		}

		code.mov(dest(work, mask_w), tint_value("wwww"));
		if (options.dissolve)
		{
			code.op(D3D10_SB_OPCODE_DIV, {dest(color, mask_xyz), reg(color, "xyzx"), reg(other, "wwww")});
			code.add(dest(color, mask_w), reg(color, "wwww"), reg(work, "wwww"));
			code.mad(dest(color, mask_w), reg(color, "wwww"), look("wwww"), negate(look("wwww")), true);
			code.mul(dest(color, mask_xyz), reg(color, "xyzx"), reg(color, "wwww"));
			code.mov(dest(work, mask_w), reg(color, "wwww"));
		}
		else
		{
			code.mul(dest(color, mask_all), reg(color, "xyzw"), reg(work, "wwww"));
		}

		code.mul(dest(color, mask_all), reg(color, "xyzw"), reg(work, "xxxx"));
		if (options.mask_slot)
		{
			code.mul(dest(work, mask_w), reg(work, "wwww"), reg(work, "xxxx"));
			code.mul(dest(work, mask_w), reg(work, "wwww"), reg(mask, "xxxx"));
			code.mad(dest(work, mask_w), reg(work, "wwww"), look("yyyy"), literal(1.0f));
			code.mul(dest(work, mask_w), reg(work, "wwww"), look("zzzz"));
			code.mul(dest(color, mask_xyz), reg(color, "xyzx"), reg(work, "wwww"));
		}

		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), tint_value("xyzx"));
		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), constant(code_buffer, options.hdr_row, "xxxx"));
		if (options.additive)
		{
			code.mov(dest(color, mask_w), literal(0.0f));
		}

		if (fog_light)
		{
			code.mul(dest(other, mask_xyz), reg(color, "wwww"), vertex(*fog_light, "xyzx"));
			code.mad(dest(color, mask_xyz), reg(color, "xyzx"), vertex(*fog, "xyzx"), reg(other, "xyzx"));
		}
		else if (fog)
		{
			code.mov(dest(work, mask_x), vertex(*fog_amount, "wwww"), true);
			code.mul(dest(other, mask_xyz), reg(color, "wwww"), vertex(*fog, "xyzx"));
			code.add(dest(color, mask_xyz), reg(color, "xyzx"), negate(reg(other, "xyzx")));
			code.mad(dest(color, mask_xyz), reg(work, "xxxx"), reg(color, "xyzx"), reg(other, "xyzx"));
		}

		code.mov(output(mask_all), reg(color, "xyzw"));
		return code.finish();
	}

	std::string make_flare(const std::string& stock, const sprite_options& options)
	{
		constexpr auto shown_power = 1.85f / 2.2f; // map::flare_fade after the sRGB target of BO3's flare shader

		writer code(stock);
		const auto color = code.temp(0);
		const auto uv = code.need_input("TEXCOORD", 0, mask_xy);
		const auto tint = code.need_input("COLOR", 0, mask_all);
		const auto first = code.find_sample(options.color_slot);
		const auto stock_sample = code.at(first);
		code.cut(first);
		sample_frames(code, stock_sample, options.color_slot, options.srgb_color, uv, {}, color, code.temp(1));
		code.op(D3D10_SB_OPCODE_LOG, {dest(color, mask_xyz), reg(color, "xyzx")});
		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), literal(shown_power));
		code.op(D3D10_SB_OPCODE_EXP, {dest(color, mask_xyz), reg(color, "xyzx")});
		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), vertex(tint, "xyzx"));
		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), vertex(tint, "wwww"));
		code.mul(dest(color, mask_xyz), reg(color, "xyzx"), constant(code_buffer, options.hdr_row, "xxxx"));
		code.mov(dest(color, mask_w), literal(0.0f));
		code.mov(output(mask_all), reg(color, "xyzw"));
		return code.finish();
	}

	std::string make_distortion(const std::string& stock, const distortion_options& options)
	{
		writer code(stock);
		const auto offset = code.temp(0), along_x = code.temp(1), along_y = code.temp(2), side = code.temp(3), low = code.temp(4), high = code.temp(5);
		const auto tint = code.need_input("COLOR", 0, mask_all);
		const auto uv = code.need_input("TEXCOORD", 0, mask_xy);
		const auto axis_u = code.need_input("TEXCOORD", 1, mask_xy);
		const auto axis_v = code.need_input("TEXCOORD", 2, mask_xy);
		const auto screen = code.need_input("TEXCOORD", 7, mask_all);
		code.use_rows(material_buffer, row_count);
		code.use_rows(code_buffer, options.target_size_row + 1);

		const auto scene = code.at(code.find_sample(options.scene_slot));
		const auto alpha = code.at(code.find_opcode(D3D10_SB_OPCODE_DISCARD) - 1).operands.at(2); // ge r, 0, alpha
		code.cut(code.find_opcode(D3D10_SB_OPCODE_DISCARD) + 1);
		const auto first = code.find_sample(options.offset_slot);
		const auto texel = code.at(first).operands[0].indices[0].value.uint32;
		if (options.srgb_offset)
		{
			const auto rest = code.take(first + 1);
			linearize(code, texel, mask_xy, low, high);
			code.insert(code.size(), rest);
		}

		// The signs of the H1 axes come from the screen direction of the texture coordinates.
		code.op(D3D11_SB_OPCODE_DERIV_RTX_COARSE, {dest(along_x, mask_xy), vertex(uv, "xyxx")});
		code.op(D3D11_SB_OPCODE_DERIV_RTY_COARSE, {dest(along_y, mask_xy), vertex(uv, "xyxx")});
		code.mul(dest(side, mask_xy), reg(along_x, "xyxx"), vertex(axis_u, "xxxx"));
		code.mad(dest(side, mask_x), negate(vertex(axis_u, "yyyy")), reg(along_y, "xxxx"), reg(side, "xxxx"));
		code.mul(dest(side, mask_y), negate(reg(along_x, "yyyy")), vertex(axis_v, "xxxx"));
		code.mad(dest(side, mask_y), vertex(axis_v, "yyyy"), reg(along_y, "yyyy"), reg(side, "yyyy"));
		code.op(D3D10_SB_OPCODE_LT, {dest(side, mask_xy), reg(side, "xyxx"), literal(0.0f)});
		code.op(D3D10_SB_OPCODE_MOVC, {dest(side, mask_xy), reg(side, "xyxx"), literal(-1.0f), literal(1.0f)});

		// BO3: pixels = (texel * 2 - 1) * distortionScale * color * projected axis, v against the texture
		code.mad(dest(offset, mask_xy), reg(texel, "xyxx"), literal(2.0f), literal(-1.0f));
		code.mul(dest(offset, mask_xy), reg(offset, "xyxx"), look("xyxx"));
		code.mul(dest(offset, mask_xy), reg(offset, "xyxx"), reg(side, "xyxx"));
		code.mul(dest(along_x, mask_xy), vertex(axis_u, "xyxx"), literal(1.0f, -1.0f, 0.0f, 0.0f));
		code.mul(dest(along_y, mask_xy), vertex(axis_v, "xyxx"), literal(1.0f, -1.0f, 0.0f, 0.0f));
		code.mul(dest(along_x, mask_xy), reg(along_x, "xyxx"), reg(offset, "xxxx"));
		code.mad(dest(offset, mask_xy), reg(along_y, "xyxx"), reg(offset, "yyyy"), reg(along_x, "xyxx"));
		code.mul(dest(offset, mask_xy), reg(offset, "xyxx"), constant(code_buffer, options.target_size_row, "zwzz"));
		code.op(D3D10_SB_OPCODE_DIV, {dest(along_x, mask_xy), vertex(screen, "xyxx"), vertex(screen, "wwww")});
		code.add(dest(offset, mask_xy), reg(offset, "xyxx"), reg(along_x, "xyxx"));
		code.op(D3D10_SB_OPCODE_MAX, {dest(offset, mask_xy), reg(offset, "xyxx"), constant(code_buffer, options.limits_row, "xyxx")});
		code.op(D3D10_SB_OPCODE_MIN, {dest(offset, mask_xy), reg(offset, "xyxx"), constant(code_buffer, options.limits_row, "zwzz")});

		code.sample(scene, along_x, reg(offset, "xyxx"), options.scene_slot);
		code.mul(output(mask_xyz), reg(along_x, "xyzx"), vertex(tint, "xyzx"));
		code.mov(output(mask_w), alpha);
		return code.finish();
	}

	std::string make_distortion_vertex(const std::string& stock)
	{
		writer code(stock);
		auto& sign = code.at(code.find_opcode(D3D10_SB_OPCODE_ITOF)); // the engine stores the atlas frame there (0x1402DA8C0)
		sign = make(D3D10_SB_OPCODE_MOV, {sign.operands.at(0), literal(1.0f)});
		return code.serialize();
	}
}
