#include <std_include.hpp>
#include "surface_light.hpp"

#include <bit>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t light_buffer = 1;
		constexpr std::uint32_t scene_buffer = 2;
		constexpr std::uint32_t saturate_bit = 1u << (13 - 11);
		constexpr std::uint32_t dimension_mask = 0x1F;
		constexpr auto wrap = 0.62f;

		bool is_temp(const operand_t& operand)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_TEMP;
		}

		std::uint32_t slot_of(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		std::uint32_t component_of(const operand_t& operand)
		{
			return operand.components.names[0];
		}

		bool is_scalar(const operand_t& operand)
		{
			return operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE
				|| (operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE
					&& std::ranges::all_of(operand.components.names, [&](const auto name) { return name == operand.components.names[0]; }));
		}

		bool is_buffer(const operand_t& operand, const std::uint32_t slot)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && slot_of(operand) == slot;
		}

		operand_t dest(const std::uint32_t reg, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {reg});
		}

		operand_t source(const std::uint32_t reg, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {reg});
		}

		operand_t negated(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, D3D10_SB_OPERAND_MODIFIER_NEG, 0, 0});
			return operand;
		}

		operand_t literal(const float value)
		{
			return detail::create_literal_operand(value, value, value, value);
		}

		class light_code
		{
		public:
			light_code(const std::vector<instruction_t>& light, const light_registers& registers)
				: light_(light), registers_(registers)
			{
			}

			std::optional<std::vector<instruction_t>> run()
			{
				this->find_cube();
				for (this->at_ = 0; this->at_ < this->light_.size(); this->at_++)
				{
					this->convert(this->light_[this->at_]);
				}

				const auto has_light = this->diffuse_count_ > 0;
				const auto lit = has_light ? this->visibility_count_ > this->diffuse_count_ : this->visibility_count_ == 0;
				if (!lit || this->ambient_count_ != (this->cube_direction_ ? 1u : 0u) || (!has_light && !this->cube_direction_))
				{
					return {};
				}

				return std::move(this->out_);
			}

		private:
			enum class origin
			{
				other,
				facing, // saturated dot product
				reflected_facing,
				sampled,
			};

			using component = std::pair<std::uint32_t, std::uint32_t>;
			using value = std::pair<component, std::size_t>; // first component, its last write

			const std::vector<instruction_t>& light_;
			light_registers registers_;
			std::vector<instruction_t> out_;
			std::size_t at_ = 0;

			std::map<std::uint32_t, std::uint32_t> dimensions_; // texture slot
			std::map<component, std::size_t> writes_;
			std::optional<value> cube_direction_;
			std::map<component, origin> origins_;
			std::map<std::uint32_t, value> volume_directions_;
			std::uint32_t diffuse_count_ = 0;
			std::uint32_t visibility_count_ = 0;
			std::uint32_t ambient_count_ = 0;

			void op(const std::uint32_t opcode, std::vector<operand_t> operands)
			{
				auto instruction = detail::create_instruction(opcode);
				instruction.operands = std::move(operands);
				this->out_.push_back(std::move(instruction));
			}

			bool samples(const instruction_t& instruction, const std::uint32_t dimension) const
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE && instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE_L)
				{
					return false;
				}

				const auto found = this->dimensions_.find(slot_of(instruction.operands[2]));
				return found != this->dimensions_.end() && found->second == dimension;
			}

			void find_cube()
			{
				for (this->at_ = 0; this->at_ < this->light_.size(); this->at_++)
				{
					const auto& instruction = this->light_[this->at_];
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_RESOURCE)
					{
						this->dimensions_[slot_of(instruction.operands[0])] = instruction.opcode.controls & dimension_mask;
					}
					else if (this->samples(instruction, D3D10_SB_RESOURCE_DIMENSION_TEXTURECUBE))
					{
						this->cube_direction_ = this->value_of(instruction.operands[1]);
					}
					this->write(instruction);
				}

				this->writes_.clear();
			}

			value value_of(const operand_t& operand) const
			{
				const component first{slot_of(operand), component_of(operand)};
				const auto found = this->writes_.find(first);
				return {first, found == this->writes_.end() ? 0 : found->second};
			}

			void write(const instruction_t& instruction)
			{
				for (auto i = 0u; i < 4 && !instruction.operands.empty() && is_temp(instruction.operands[0]); i++)
				{
					if (instruction.operands[0].components.mask & (1u << i))
					{
						this->writes_[{slot_of(instruction.operands[0]), i}] = this->at_;
					}
				}
			}

			origin origin_of(const operand_t& operand) const
			{
				if (!is_temp(operand))
				{
					return origin::other;
				}

				const auto found = this->origins_.find({slot_of(operand), component_of(operand)});
				return found == this->origins_.end() ? origin::other : found->second;
			}

			void remember(const instruction_t& instruction)
			{
				if (instruction.operands.empty() || !is_temp(instruction.operands[0]))
				{
					return;
				}

				auto from = origin::other;
				const auto type = instruction.opcode.type;
				if (type == D3D10_SB_OPCODE_DP3 && (instruction.opcode.controls & saturate_bit))
				{
					const auto reflected = std::ranges::any_of(instruction.operands, [this](const operand_t& operand)
					{
						return is_temp(operand) && this->value_of(operand) == this->cube_direction_;
					});
					from = reflected ? origin::reflected_facing : origin::facing;
				}
				else if (type == D3D10_SB_OPCODE_SAMPLE || type == D3D10_SB_OPCODE_SAMPLE_L)
				{
					from = origin::sampled;
				}

				const auto& to = instruction.operands[0];
				for (auto i = 0u; i < 4; i++)
				{
					if (to.components.mask & (1u << i))
					{
						this->origins_[{slot_of(to), i}] = from;
					}
				}

				this->follow_direction(instruction);
				this->write(instruction);
			}

			void follow_direction(const instruction_t& instruction) // of a light volume coordinate
			{
				const auto& to = instruction.operands[0];
				if (instruction.opcode.type == D3D10_SB_OPCODE_MUL && is_temp(instruction.operands[1]) && is_buffer(instruction.operands[2], scene_buffer))
				{
					this->volume_directions_[slot_of(to)] = this->value_of(instruction.operands[1]);
				}
				else if ((instruction.opcode.type == D3D10_SB_OPCODE_DIV || instruction.opcode.type == D3D10_SB_OPCODE_ADD) && is_temp(instruction.operands[1]))
				{
					const auto found = this->volume_directions_.find(slot_of(instruction.operands[1]));
					if (found != this->volume_directions_.end())
					{
						this->volume_directions_[slot_of(to)] = found->second;
					}
				}
			}

			std::optional<operand_t> find_visibility_cosine(const instruction_t& instruction) const // x + sqrt(x * x * (1 - a) + a)
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_ADD)
				{
					return {};
				}

				for (auto back = 1u; back <= 3 && back <= this->at_; back++)
				{
					const auto& root = this->light_[this->at_ - back];
					if (root.opcode.type != D3D10_SB_OPCODE_SQRT)
					{
						continue;
					}

					for (auto i = 1u; i <= 2; i++)
					{
						const auto& term = instruction.operands[i];
						if (is_temp(term) && slot_of(term) == slot_of(root.operands[0]) && (root.operands[0].components.mask & (1u << component_of(term))))
						{
							return instruction.operands[3 - i];
						}
					}
				}

				return {};
			}

			void write_diffuse(instruction_t instruction, const std::uint32_t cosine)
			{
				const auto scratch = this->registers_.scratch;
				const auto facing = instruction.operands[cosine];
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), negated(facing), source(this->registers_.surface, "yyyy"), literal(1.0f)});
				this->op(D3D10_SB_OPCODE_MUL, {dest(scratch, 1), source(scratch, "xxxx"), source(scratch, "xxxx")});
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), source(scratch, "xxxx"), literal(-wrap), literal(wrap)});
				this->op(D3D10_SB_OPCODE_ADD, {dest(scratch, 1), source(scratch, "xxxx"), negated(facing)});
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), source(this->registers_.brdf, "xxxx"), source(scratch, "xxxx"), facing});
				instruction.operands[cosine] = source(scratch, "xxxx");
				this->out_.push_back(std::move(instruction));
				this->diffuse_count_++;
			}

			void scale_color(const instruction_t& instruction, const operand_t& factor)
			{
				const auto& color = instruction.operands[0];
				const auto reg = slot_of(color);
				this->op(D3D10_SB_OPCODE_MUL, {dest(reg, color.components.mask & ~get_alpha_mask(instruction)), source(reg, "xyzw"), factor});
			}

			static std::uint32_t get_alpha_mask(const instruction_t& instruction)
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE && instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE_L)
				{
					return 0;
				}

				auto mask = 0u;
				for (auto i = 0u; i < 4; i++)
				{
					mask |= instruction.operands[2].components.names[i] == D3D10_SB_4_COMPONENT_W ? 1u << i : 0u;
				}

				return mask;
			}

			void convert(const instruction_t& instruction)
			{
				const auto type = instruction.opcode.type;
				if (type == D3D10_SB_OPCODE_MUL)
				{
					for (auto i = 1u; i <= 2; i++)
					{
						if (is_buffer(instruction.operands[3 - i], light_buffer) && is_temp(instruction.operands[i]) && is_scalar(instruction.operands[i])
							&& this->origin_of(instruction.operands[i]) == origin::facing)
						{
							this->write_diffuse(instruction, i);
							this->remember(instruction);
							return;
						}
					}
				}

				if (const auto cosine = this->find_visibility_cosine(instruction))
				{
					this->op(D3D10_SB_OPCODE_MAD, {instruction.operands[0], *cosine, source(this->registers_.brdf, "yyyy"), source(this->registers_.brdf, "zzzz")});
					this->visibility_count_ += std::popcount(instruction.operands[0].components.mask);
					this->remember(instruction);
					return;
				}

				const auto is_ambient = this->is_ambient_volume(instruction) || this->is_ambient_lightmap(instruction);
				this->out_.push_back(instruction);
				if (is_ambient)
				{
					this->scale_color(instruction, source(this->registers_.surface, "xxxx"));
					this->ambient_count_++;
				}
				else if (this->samples(instruction, D3D10_SB_RESOURCE_DIMENSION_TEXTURECUBE))
				{
					this->scale_color(instruction, source(this->registers_.brdf, "wwww"));
				}

				this->remember(instruction);
			}

			bool is_ambient_volume(const instruction_t& instruction) const
			{
				if (!this->cube_direction_ || !this->samples(instruction, D3D10_SB_RESOURCE_DIMENSION_TEXTURE3D))
				{
					return false;
				}

				const auto direction = this->volume_directions_.find(slot_of(instruction.operands[1]));
				return direction != this->volume_directions_.end() && direction->second != *this->cube_direction_;
			}

			bool is_ambient_lightmap(const instruction_t& instruction) const
			{
				return this->cube_direction_ && instruction.opcode.type == D3D10_SB_OPCODE_MAD
					&& this->origin_of(instruction.operands[1]) == origin::sampled && is_scalar(instruction.operands[2])
					&& this->origin_of(instruction.operands[2]) == origin::facing && this->origin_of(instruction.operands[3]) == origin::sampled;
			}
		};
	}

	std::optional<std::vector<instruction_t>> use_bo3_light(const std::vector<instruction_t>& light, const light_registers& registers)
	{
		return light_code(light, registers).run();
	}
}
