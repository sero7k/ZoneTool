#include <std_include.hpp>
#include "vertex_wind.hpp"

#include <shader-tool/shader.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::shader_object;
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t scene_buffer = 1;
		constexpr std::uint32_t code_buffer = 2;
		constexpr std::uint32_t work_registers = 8;
		constexpr auto reach_steps = 4096.0f;
		constexpr auto reach_scale = 4.0f; // steps in one unit
		constexpr auto phase_scale = 0.007f; // of the model origin
		constexpr auto turn = 6.283185f;

		struct wind_input
		{
			const char* name;
			std::uint32_t index;
			std::uint32_t mask;
		};

		constexpr wind_input position_input{"SV_POSITION", 0, 15};
		constexpr wind_input color_input{"COLOR", 0, 7};
		constexpr wind_input uv_input{"TEXCOORD", 0, 3};
		constexpr wind_input normal_input{"NORMAL", 0, 7};
		constexpr wind_input tangent_input{"TEXCOORD", 2, 7};

		std::vector<wind_input> get_inputs(const vertex_wind& wind)
		{
			if (wind.motion == wind_motion::flag)
			{
				return {position_input, color_input, uv_input, normal_input};
			}

			return {position_input, color_input};
		}

		using signature = shader_object::signature;
		using signature_element = shader_object::signature_element;

		signature_element* find_element(signature& elements, const wind_input& input)
		{
			const auto found = std::ranges::find_if(elements, [&](const signature_element& element)
			{
				return element.name == input.name && element.semantic_index == input.index && (element.mask & input.mask) == input.mask;
			});
			return found == elements.end() ? nullptr : &*found;
		}

		std::uint32_t& slot_of(operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		operand_t literal(const float value)
		{
			return detail::create_literal_operand(value, value, value, value);
		}

		operand_t negate(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_NEG), 0, 0});
			return operand;
		}

		operand_t magnitude(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_ABS), 0, 0});
			return operand;
		}

		bool is_constant(const operand_t& operand, const std::uint32_t buffer)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && operand.indices[0].value.uint32 == buffer;
		}

		bool is_negated(const operand_t& operand)
		{
			return std::ranges::any_of(operand.extensions, [](const detail::operand_extended_t& extension) { return extension.modifier == D3D10_SB_OPERAND_MODIFIER_NEG; });
		}

		struct placed_position
		{
			std::uint32_t instruction; // the first one that projects it
			std::uint32_t temp;
			std::uint32_t eye_row;
			std::array<operand_t, 3> rows; // of the world matrix, xyz
			std::array<operand_t, 3> origin;
		};

		placed_position find_position(const std::vector<instruction_t>& code)
		{
			placed_position result{};
			auto found = 0u;
			for (auto i = 0u; i < code.size(); i++)
			{
				const auto& operands = code[i].operands;
				if (code[i].opcode.type == D3D10_SB_OPCODE_ADD && found < 3)
				{
					for (auto side = 1u; side < 3; side++)
					{
						const auto& eye = operands.at(side);
						if (!is_constant(eye, code_buffer) || !is_negated(eye) || eye.components.names[0] != found)
						{
							continue;
						}

						result.eye_row = eye.indices[1].value.uint32;
						result.origin[found] = operands.at(3 - side);
						result.rows[found] = operands.at(3 - side);
						result.rows[found].components = detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, "xyzx", {0u}).components;
						found++;
						break;
					}
				}
				else if (code[i].opcode.type == D3D10_SB_OPCODE_DP4 && is_constant(operands.at(2), scene_buffer) && operands[1].type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					if (found != 3)
					{
						break;
					}

					result.instruction = i;
					result.temp = operands[1].indices[0].value.uint32;
					return result;
				}
			}

			throw std::runtime_error("the vertex shader has no world position");
		}

		class wind_code
		{
		public:
			wind_code(const vertex_wind& wind, const placed_position& position, const std::uint32_t first_temp, const std::uint32_t time_row)
				: wind_(wind), position_(position), first_(first_temp), time_row_(time_row)
			{
			}

			void set_inputs(signature& elements)
			{
				this->position_slot_ = find_element(elements, position_input)->register_;
				this->color_slot_ = find_element(elements, color_input)->register_;
				if (this->wind_.motion == wind_motion::flag)
				{
					this->uv_slot_ = find_element(elements, uv_input)->register_;
					this->normal_slot_ = find_element(elements, normal_input)->register_;
					if (const auto* tangent = find_element(elements, tangent_input))
					{
						this->tangent_slot_ = tangent->register_;
					}
				}
			}

			std::vector<instruction_t> build()
			{
				if (this->wind_.motion == wind_motion::flag)
				{
					this->wave();
				}
				else
				{
					this->bend();
				}

				return std::move(this->list_);
			}

			std::optional<std::uint32_t> bent_normal() const // 0 to 1 like the vertex
			{
				return this->tangent_slot_ ? std::optional(this->first_ + normal) : std::nullopt;
			}

		private:
			enum work : std::uint32_t
			{
				time,
				wave_sin,
				wave_cos,
				gust,
				reach,
				offset,
				normal,
				side,
			};

			const vertex_wind& wind_;
			const placed_position& position_;
			std::uint32_t first_;
			std::uint32_t time_row_;
			std::uint32_t position_slot_ = 0;
			std::uint32_t color_slot_ = 0;
			std::uint32_t uv_slot_ = 0;
			std::uint32_t normal_slot_ = 0;
			std::optional<std::uint32_t> tangent_slot_;
			std::vector<instruction_t> list_;

			void emit(const std::uint32_t opcode, std::vector<operand_t> operands)
			{
				auto instruction = detail::create_instruction(opcode);
				instruction.opcode.controls |= D3D11_SB_INSTRUCTION_PRECISE_VALUES_MASK >> 11;
				instruction.operands = std::move(operands);
				this->list_.push_back(std::move(instruction));
			}

			void op(const std::uint32_t opcode, const work to, const std::uint32_t mask, std::vector<operand_t> sources)
			{
				sources.insert(sources.begin(), detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {this->first_ + to}));
				this->emit(opcode, std::move(sources));
			}

			operand_t reg(const work index, const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {this->first_ + index});
			}

			operand_t input(const std::uint32_t slot, const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, components, {slot});
			}

			operand_t placed(const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {this->position_.temp});
			}

			operand_t code_constant(const std::uint32_t row, const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components, {code_buffer, row});
			}

			void add_offset()
			{
				this->emit(D3D10_SB_OPCODE_ADD, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 7u, {this->position_.temp}), this->placed("xyzx"), this->reg(offset, "xyzx")});
			}

			void read_reach() // length of xz and of yz in the model
			{
				if (this->wind_.world)
				{
					this->op(D3D10_SB_OPCODE_ADD, reach, 1, {magnitude(this->input(this->position_slot_, "wwww")), literal(-1.0f)});
					this->op(D3D10_SB_OPCODE_MUL, reach, 2, {this->reg(reach, "xxxx"), literal(1.0f / reach_steps)});
					this->op(D3D10_SB_OPCODE_ROUND_NI, reach, 2, {this->reg(reach, "yyyy")});
					this->op(D3D10_SB_OPCODE_MAD, reach, 1, {this->reg(reach, "yyyy"), literal(-reach_steps), this->reg(reach, "xxxx")});
					this->op(D3D10_SB_OPCODE_MUL, reach, 3, {this->reg(reach, "xyxy"), literal(1.0f / reach_scale)});
					this->op(D3D10_SB_OPCODE_MIN, reach, 4, {this->reg(reach, "xxxx"), this->reg(reach, "yyyy")});
				}
				else
				{
					this->op(D3D10_SB_OPCODE_MUL, reach, 7, {this->input(this->position_slot_, "xyzx"), this->input(this->position_slot_, "xyzx")});
					this->op(D3D10_SB_OPCODE_ADD, reach, 3, {this->reg(reach, "xyxy"), this->reg(reach, "zzzz")});
					this->op(D3D10_SB_OPCODE_SQRT, reach, 3, {this->reg(reach, "xyxy")});
					this->op(D3D10_SB_OPCODE_MUL, reach, 3, {this->reg(reach, "xyxy"), this->input(this->color_slot_, "xxxx")});
					this->op(D3D10_SB_OPCODE_MOV, reach, 4, {this->input(this->position_slot_, "zzzz")});
				}
			}

			void add_phase(const std::uint32_t axis, const float speed)
			{
				const auto mask = 1u << axis;
				const auto component = std::string(4, "xy"[axis]);
				if (this->wind_.world)
				{
					this->op(D3D10_SB_OPCODE_MUL, gust, mask, {this->input(this->color_slot_, axis ? "zzzz" : "xxxx"), literal(turn * 255.0f / 256.0f)});
				}
				else
				{
					this->op(D3D10_SB_OPCODE_MUL, gust, mask, {this->position_.origin[axis], literal(phase_scale)});
				}

				this->op(D3D10_SB_OPCODE_MAD, gust, mask, {this->reg(time, component), literal(speed), this->reg(gust, component)});
			}

			void bend()
			{
				const auto [sine, cosine] = this->wind_.direction;
				this->op(D3D10_SB_OPCODE_MUL, time, 1, {this->code_constant(this->time_row_, "wwww"), literal(this->wind_.speed)});
				this->op(D3D10_SB_OPCODE_ADD, time, 2, {this->reg(time, "xxxx"), literal(0.5f)});
				this->op(D3D10_SB_OPCODE_ADD, time, 4, {this->placed("xxxx"), this->code_constant(this->position_.eye_row, "xxxx")});

				this->op(D3D10_SB_OPCODE_MAD, wave_sin, 3, {this->reg(time, "xyxy"), detail::create_literal_operand(0.9f, 0.7f, 0.0f, 0.0f), this->reg(time, "zzzz")});
				this->op(D3D10_SB_OPCODE_MUL, wave_sin, 3, {this->reg(wave_sin, "xyxy"), literal(0.7f)});
				this->op(D3D10_SB_OPCODE_SINCOS, wave_sin, 3, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 3u, {this->first_ + wave_cos}), this->reg(wave_sin, "xyxy")});
				this->op(D3D10_SB_OPCODE_MOV, wave_sin, 2, {this->reg(wave_cos, "yyyy")});

				this->add_phase(0, 0.063f);
				this->add_phase(1, 0.049f);
				this->op(D3D10_SB_OPCODE_SINCOS, gust, 3, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 3u, {this->first_ + wave_cos}), this->reg(gust, "xyxy")});
				this->op(D3D10_SB_OPCODE_ADD, gust, 1, {this->reg(gust, "xxxx"), this->reg(wave_cos, "yyyy")});
				this->op(D3D10_SB_OPCODE_MAD, gust, 1, {this->reg(gust, "xxxx"), literal(0.25f), literal(0.5f)});

				this->read_reach();
				this->op(D3D10_SB_OPCODE_MUL, reach, 3, {this->reg(reach, "xyxy"), this->reg(gust, "xxxx")});
				this->op(D3D10_SB_OPCODE_MUL, wave_sin, 4, {this->reg(wave_sin, "xxxx"), this->reg(wave_sin, "yyyy")});
				this->op(D3D10_SB_OPCODE_MUL, wave_sin, 4, {this->reg(wave_sin, "zzzz"), this->reg(reach, "zzzz")});
				this->op(D3D10_SB_OPCODE_MUL, wave_sin, 7, {this->reg(wave_sin, "xyzx"), this->input(this->color_slot_, "yyyy")});

				const auto speed = this->wind_.speed;
				const auto [sway, flutter] = this->wind_.color_scale;
				this->op(D3D10_SB_OPCODE_MUL, offset, 7, {this->reg(wave_sin, "xyzx"),
					detail::create_literal_operand(0.11f * speed * sine * flutter, 0.13f * speed * cosine * flutter, 0.0009f * flutter, 0.0f)});
				this->op(D3D10_SB_OPCODE_MAD, offset, 3, {this->reg(reach, "xyxy"),
					detail::create_literal_operand(0.01f * speed * sine * sway, 0.01f * speed * cosine * sway, 0.0f, 0.0f), this->reg(offset, "xyxy")});
				this->add_offset();
			}

			void wave()
			{
				constexpr std::array uv_scale{3.6319f, 8.37758f, 20.2683f};
				constexpr std::array time_scale{5.65487f, 9.42478f, 7.53982f};
				const auto row = [&](const std::uint32_t axis)
				{
					return detail::create_literal_operand(this->wind_.waves[0][axis] * uv_scale[0], this->wind_.waves[1][axis] * uv_scale[1], this->wind_.waves[2][axis] * uv_scale[2], 0.0f);
				};

				this->op(D3D10_SB_OPCODE_MAD, time, 1, {this->code_constant(this->time_row_, "wwww"), literal(this->wind_.flag[0]), literal(this->wind_.flag[0] * this->wind_.flag[1])});
				this->op(D3D10_SB_OPCODE_ADD, reach, 3, {literal(1.0f), negate(this->input(this->uv_slot_, "xyxy"))});
				this->op(D3D10_SB_OPCODE_MUL, wave_sin, 7, {this->reg(reach, "xxxx"), row(0)});
				this->op(D3D10_SB_OPCODE_MAD, wave_sin, 7, {this->reg(reach, "yyyy"), row(1), this->reg(wave_sin, "xyzx")});
				this->op(D3D10_SB_OPCODE_MAD, wave_sin, 7, {this->reg(time, "xxxx"), detail::create_literal_operand(time_scale[0], time_scale[1], time_scale[2], 0.0f), this->reg(wave_sin, "xyzx")});
				this->op(D3D10_SB_OPCODE_SINCOS, wave_sin, 7, {detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 7u, {this->first_ + wave_cos}), this->reg(wave_sin, "xyzx")});

				this->op(D3D10_SB_OPCODE_DP3, reach, 1, {this->reg(wave_sin, "xyzx"), detail::create_literal_operand(7.5f, 3.0f, 1.7f, 0.0f)});
				this->op(D3D10_SB_OPCODE_MUL, reach, 1, {this->reg(reach, "xxxx"), this->input(this->color_slot_, "yyyy")});
				if (this->wind_.world)
				{
					this->op(D3D10_SB_OPCODE_MUL, reach, 1, {this->reg(reach, "xxxx"), magnitude(this->input(this->position_slot_, "wwww"))});
				}

				this->op(D3D10_SB_OPCODE_MAD, normal, 7, {this->input(this->normal_slot_, "xyzx"), literal(2.0f), literal(-1.0f)});
				for (auto axis = 0u; axis < 3; axis++)
				{
					this->op(D3D10_SB_OPCODE_DP3, offset, 1u << axis, {this->reg(normal, "xyzx"), this->position_.rows[axis]});
				}

				this->op(D3D10_SB_OPCODE_MUL, offset, 7, {this->reg(offset, "xyzx"), this->reg(reach, "xxxx")});
				this->add_offset();
				if (this->tangent_slot_)
				{
					this->bend_normal();
				}
			}

			void bend_normal()
			{
				const auto slope = [&](const std::uint32_t axis)
				{
					constexpr std::array scale{27.2392f * 0.025f, 25.1327f * 0.025f, 34.4562f * 0.025f};
					return detail::create_literal_operand(this->wind_.waves[0][axis] * scale[0], this->wind_.waves[1][axis] * scale[1], this->wind_.waves[2][axis] * scale[2], 0.0f);
				};

				this->op(D3D10_SB_OPCODE_DP3, reach, 1, {this->reg(wave_cos, "xyzx"), slope(0)});
				this->op(D3D10_SB_OPCODE_DP3, reach, 2, {this->reg(wave_cos, "xyzx"), slope(1)});
				this->op(D3D10_SB_OPCODE_MUL, reach, 3, {this->reg(reach, "xyxy"), this->input(this->color_slot_, "yyyy")});
				this->op(D3D10_SB_OPCODE_LT, reach, 4, {this->input(this->position_slot_, "wwww"), literal(0.0f)});
				this->op(D3D10_SB_OPCODE_MOVC, reach, 2, {this->reg(reach, "zzzz"), negate(this->reg(reach, "yyyy")), this->reg(reach, "yyyy")});

				this->op(D3D10_SB_OPCODE_MAD, wave_sin, 7, {this->input(*this->tangent_slot_, "xyzx"), literal(2.0f), literal(-1.0f)});
				this->op(D3D10_SB_OPCODE_MUL, side, 7, {this->reg(normal, "zxyz"), this->reg(wave_sin, "yzxy")});
				this->op(D3D10_SB_OPCODE_MAD, side, 7, {this->reg(normal, "yzxy"), this->reg(wave_sin, "zxyz"), negate(this->reg(side, "xyzx"))});
				this->op(D3D10_SB_OPCODE_MAD, normal, 7, {this->reg(wave_sin, "xyzx"), this->reg(reach, "xxxx"), this->reg(normal, "xyzx")});
				this->op(D3D10_SB_OPCODE_MAD, normal, 7, {this->reg(side, "xyzx"), this->reg(reach, "yyyy"), this->reg(normal, "xyzx")});
				this->op(D3D10_SB_OPCODE_DP3, side, 1, {this->reg(normal, "xyzx"), this->reg(normal, "xyzx")});
				this->op(D3D10_SB_OPCODE_RSQ, side, 1, {this->reg(side, "xxxx")});
				this->op(D3D10_SB_OPCODE_MUL, normal, 7, {this->reg(normal, "xyzx"), this->reg(side, "xxxx")});
				this->op(D3D10_SB_OPCODE_MAD, normal, 7, {this->reg(normal, "xyzx"), literal(0.5f), literal(0.5f)});
			}
		};

		void use_signature(shader_object& shader, signature& own, signature declared)
		{
			std::unordered_map<std::uint32_t, std::uint32_t> slots;
			for (const auto& element : own)
			{
				auto found = std::ranges::find_if(declared, [&](const signature_element& other)
				{
					return other.name == element.name && other.semantic_index == element.semantic_index;
				});
				if (found == declared.end() && element.name.starts_with("SV_")) // not in the vertex data
				{
					const auto last = std::ranges::max(declared, {}, &signature_element::register_).register_;
					declared.push_back(element);
					found = std::prev(declared.end());
					found->register_ = last + 1;
				}
				if (found == declared.end())
				{
					throw std::runtime_error(std::format("the vertex declaration has no {}{}", element.name, element.semantic_index));
				}

				slots[element.register_] = found->register_;
			}

			const std::function<void(operand_t&)> move = [&](operand_t& operand)
			{
				for (auto& index : operand.indices)
				{
					if (index.extra_operand)
					{
						move(*index.extra_operand);
					}
				}

				if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT)
				{
					slot_of(operand) = slots.at(slot_of(operand));
				}
			};

			for (auto& instruction : shader.get_instructions())
			{
				std::ranges::for_each(instruction.operands, move);
			}

			own = std::move(declared);
		}

		void declare_input(std::vector<instruction_t>& code, const std::uint32_t slot, const std::uint32_t mask)
		{
			for (auto& instruction : code)
			{
				if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT && slot_of(instruction.operands.at(0)) == slot)
				{
					instruction.operands[0].components.mask |= static_cast<std::uint8_t>(mask);
					return;
				}
			}

			auto declaration = detail::create_instruction(D3D10_SB_OPCODE_DCL_INPUT);
			declaration.operands = {detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, mask, {slot})};
			const auto place = std::ranges::find_if(code, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DCL_OUTPUT_SIV || instruction.opcode.type == D3D10_SB_OPCODE_DCL_OUTPUT;
			});
			code.insert(place, declaration);
		}
	}

	wind_vertex pack_model_space(const float (&position)[3], const float (&origin)[3], const std::uint8_t (&color)[4], const float binormal_sign)
	{
		const auto get_phase = [&](const float value)
		{
			const auto turns = value * phase_scale / turn;
			return static_cast<std::uint8_t>(static_cast<std::uint32_t>(std::lround((turns - std::floor(turns)) * 256.0f)) & 0xFF);
		};

		const auto get_reach = [&](const float value)
		{
			return std::min(std::round(std::hypot(value, position[2]) * static_cast<float>(color[0]) / 255.0f * reach_scale), reach_steps - 1.0f);
		};

		wind_vertex result{};
		result.color = {get_phase(origin[0]), color[1], get_phase(origin[1])};
		result.binormal_sign = std::copysign(1.0f + get_reach(position[0]) + get_reach(position[1]) * reach_steps, binormal_sign);
		return result;
	}

	bool has_wind_inputs(const std::string& program, const vertex_wind& wind)
	{
		auto elements = shader_object::parse(program).get_signature(alys::shader::chunk_isgn);
		return std::ranges::all_of(get_inputs(wind), [&](const wind_input& input) { return find_element(elements, input) != nullptr; });
	}

	std::string add_vertex_wind(const std::string& program, const std::string& inputs, const vertex_wind& wind, const std::uint32_t time_row)
	{
		auto shader = shader_object::parse(program);
		auto& elements = shader.get_signatures()[alys::shader::chunk_isgn];
		if (inputs != program)
		{
			use_signature(shader, elements, shader_object::parse(inputs).get_signature(alys::shader::chunk_isgn));
		}

		auto& code = shader.get_instructions();
		auto needed = get_inputs(wind);
		if (wind.motion == wind_motion::flag && find_element(elements, tangent_input))
		{
			needed.push_back(tangent_input);
		}

		for (const auto& input : needed)
		{
			auto* element = find_element(elements, input);
			if (!element)
			{
				throw std::runtime_error(std::format("the vertex has no {}{}", input.name, input.index));
			}

			element->rw_mask |= input.mask;
			declare_input(code, element->register_, input.mask);
		}

		for (auto& instruction : code)
		{
			if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER && slot_of(instruction.operands.at(0)) == code_buffer)
			{
				auto& rows = instruction.operands[0].indices[1].value.uint32;
				rows = std::max(rows, time_row + 1);
			}
		}

		const auto temps = std::ranges::find(code, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
		if (temps == code.end())
		{
			throw std::runtime_error("the vertex shader has no temps");
		}

		const auto first_temp = temps->operands[0].custom.u.value;
		temps->operands[0].custom.u.value += work_registers;

		const auto position = find_position(code);
		wind_code writer(wind, position, first_temp, time_row);
		writer.set_inputs(elements);
		const auto added = writer.build();
		if (const auto bent = writer.bent_normal())
		{
			const auto slot = find_element(elements, normal_input)->register_;
			for (auto i = position.instruction; i < code.size(); i++)
			{
				for (auto& operand : code[i].operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT && slot_of(operand) == slot)
					{
						operand.type = D3D10_SB_OPERAND_TYPE_TEMP;
						slot_of(operand) = *bent;
					}
				}
			}
		}

		code.insert(code.begin() + position.instruction, added.begin(), added.end());
		return shader.serialize();
	}

	std::string get_key(const vertex_wind& wind)
	{
		auto key = std::format("{}{}", wind.motion == wind_motion::flag ? "flag" : "foliage", wind.world ? "w" : "");
		const auto add = [&](const auto& values)
		{
			for (const auto value : values)
			{
				key += std::format(",{}", value);
			}
		};

		add(wind.color_scale);
		add(std::array{wind.speed});
		add(wind.direction);
		add(wind.flag);
		std::ranges::for_each(wind.waves, add);
		return key;
	}
}
