#include <std_include.hpp>
#include "surface_light.hpp"

#include <bit>
#include <numbers>
#include <set>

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
		constexpr auto probe_light_level = 7.0f;
		constexpr auto probe_box_level = 2.0f;
		constexpr auto probe_box_steps = 3u;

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
				const auto has_reflection = this->cube_direction_ && this->registers_.map_probes;
				if (this->reflection_count_ != (has_reflection ? 1u : 0u))
				{
					return {};
				}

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
			std::uint32_t reflection_count_ = 0;
			std::optional<value> cube_color_;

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
				this->diffuse_count_++;
				if (!this->registers_.wraps_diffuse)
				{
					this->out_.push_back(std::move(instruction));
					return;
				}

				const auto scratch = this->registers_.scratch;
				const auto facing = instruction.operands[cosine];
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), negated(facing), source(this->registers_.surface, "yyyy"), literal(1.0f)});
				this->op(D3D10_SB_OPCODE_MUL, {dest(scratch, 1), source(scratch, "xxxx"), source(scratch, "xxxx")});
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), source(scratch, "xxxx"), literal(-wrap), literal(wrap)});
				this->op(D3D10_SB_OPCODE_ADD, {dest(scratch, 1), source(scratch, "xxxx"), negated(facing)});
				this->op(D3D10_SB_OPCODE_MAD, {dest(scratch, 1), source(this->registers_.brdf, "xxxx"), source(scratch, "xxxx"), facing});
				instruction.operands[cosine] = source(scratch, "xxxx");
				this->out_.push_back(std::move(instruction));
			}

			void write_ambient_luminance(const instruction_t& instruction)
			{
				if (!this->registers_.map_probes)
				{
					return;
				}

				const auto& color = instruction.operands[0];
				std::string components;
				for (auto i = 0u; i < 4; i++)
				{
					components += (color.components.mask & ~get_alpha_mask(instruction) & (1u << i)) ? std::string(1, "xyzw"[i]) : "";
				}

				this->op(D3D10_SB_OPCODE_DP3, {dest(this->registers_.probe, 8), source(slot_of(color), components + components.back()), this->luminance()});
			}

			void scale_color(const instruction_t& instruction, const operand_t& factor)
			{
				const auto& color = instruction.operands[0];
				const auto reg = slot_of(color);
				this->op(D3D10_SB_OPCODE_MUL, {dest(reg, color.components.mask & ~get_alpha_mask(instruction)), source(reg, "xyzw"), factor});
			}

			operand_t luminance() const
			{
				return detail::create_literal_operand(0.2126f, 0.7152f, 0.0722f, 0.0f);
			}

			void read_cube(const instruction_t& sample, const std::uint32_t to, const std::uint32_t direction, const float level)
			{
				auto read = sample;
				read.operands[0] = dest(to, 15);
				read.operands[1] = source(direction, "xyzx");
				read.operands[2] = detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {slot_of(sample.operands[2])});
				read.operands[4] = literal(level);
				this->out_.push_back(std::move(read));
			}

			operand_t read_offset(const instruction_t& sample) // of the pixel from the probe
			{
				const auto ray = this->registers_.ray, offset = this->registers_.offset, work = this->registers_.work;
				for (auto axis = 0u; axis < 3; axis++)
				{
					this->op(D3D10_SB_OPCODE_MOV, {dest(ray, 7), detail::create_literal_operand(axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f, 0.0f)});
					this->read_cube(sample, work, ray, probe_light_level);
					this->op(D3D10_SB_OPCODE_MOV, {dest(offset, 1u << axis), source(work, "wwww")});
				}

				const auto view = detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, "xyzx", {this->registers_.view});
				this->op(D3D10_SB_OPCODE_ADD, {dest(offset, 7), this->registers_.eye, negated(source(offset, "xyzx"))});
				this->op(D3D10_SB_OPCODE_ADD, {dest(offset, 7), source(offset, "xyzx"), view});
				return source(offset, "xyzx");
			}

			void write_box_reach(const instruction_t& sample, const operand_t& point) // of a point from the probe, 1 at the box (546f6b1eda)
			{
				const auto ray = this->registers_.ray, work = this->registers_.work;
				this->op(D3D10_SB_OPCODE_MOV, {dest(ray, 7), point});
				this->read_cube(sample, work, ray, probe_box_level);
				this->op(D3D10_SB_OPCODE_DP3, {dest(work, 1), source(ray, "xyzx"), source(ray, "xyzx")});
				this->op(D3D10_SB_OPCODE_SQRT, {dest(work, 1), source(work, "xxxx")});
				this->op(D3D10_SB_OPCODE_MUL, {dest(work, 1), source(work, "xxxx"), source(work, "wwww")});
			}

			void bend_reflection(const instruction_t& sample) // the reach grows along the ray at most as fast as far away
			{
				const auto ray = this->registers_.ray, offset = this->registers_.offset, work = this->registers_.work;
				const auto from_probe = this->read_offset(sample);
				const auto& reflected = sample.operands[1];
				this->write_box_reach(sample, reflected);
				this->op(D3D10_SB_OPCODE_MAX, {dest(offset, 8), source(work, "xxxx"), literal(1e-6f)});
				this->write_box_reach(sample, negated(from_probe));
				this->op(D3D10_SB_OPCODE_ADD, {dest(work, 1), source(work, "xxxx"), literal(1.0f)});
				this->op(D3D10_SB_OPCODE_DIV, {dest(ray, 8), source(work, "xxxx"), source(offset, "wwww")});
				for (auto step = 0u; step < probe_box_steps; step++)
				{
					this->op(D3D10_SB_OPCODE_MAD, {dest(ray, 7), source(ray, "wwww"), reflected, from_probe});
					this->write_box_reach(sample, source(ray, "xyzx"));
					this->op(D3D10_SB_OPCODE_ADD, {dest(work, 1), literal(1.0f), negated(source(work, "xxxx"))});
					this->op(D3D10_SB_OPCODE_DIV, {dest(work, 1), source(work, "xxxx"), source(offset, "wwww")});
					this->op(D3D10_SB_OPCODE_ADD, {dest(ray, 8), source(ray, "wwww"), source(work, "xxxx")});
					this->op(D3D10_SB_OPCODE_MAX, {dest(ray, 8), source(ray, "wwww"), literal(1.0f)});
				}

				this->op(D3D10_SB_OPCODE_MAD, {dest(ray, 7), source(ray, "wwww"), reflected, from_probe});
				this->op(D3D10_SB_OPCODE_DP3, {dest(work, 1), source(ray, "xyzx"), source(ray, "xyzx")});
				this->op(D3D10_SB_OPCODE_RSQ, {dest(work, 1), source(work, "xxxx")});
				this->op(D3D10_SB_OPCODE_MUL, {dest(ray, 15), source(ray, "xyzw"), source(work, "xxxx")});
				this->write_box_level(sample.operands[4]);
			}

			void write_box_level(const operand_t& level) // a near wall is sharper, the cubes are made for a pixel at the probe
			{
				const auto ray = this->registers_.ray;
				this->op(D3D10_SB_OPCODE_ADD, {dest(ray, 8), source(ray, "wwww"), source(ray, "wwww")});
				this->op(D3D10_SB_OPCODE_SQRT, {dest(ray, 8), source(ray, "wwww")});
				this->op(D3D10_SB_OPCODE_MAD, {dest(ray, 8), source(ray, "wwww"), literal(1.2f), literal(-1.2f * std::numbers::sqrt2_v<float>)});
				this->op(D3D10_SB_OPCODE_ADD, {dest(ray, 8), source(ray, "wwww"), level});
				this->op(D3D10_SB_OPCODE_MAX, {dest(ray, 8), source(ray, "wwww"), literal(0.0f)});
				this->op(D3D10_SB_OPCODE_MIN, {dest(ray, 8), source(ray, "wwww"), literal(6.0f)});
			}

			void read_probe_light(const instruction_t& sample) // squared axes, like the light volumes of BO3
			{
				const auto probe = this->registers_.probe, work = this->registers_.work, ray = this->registers_.ray;
				this->op(D3D10_SB_OPCODE_MOV, {dest(probe, 7), literal(0.0f)});
				for (auto axis = 0u; axis < 3; axis++)
				{
					const auto component = source(ray, std::string(4, "xyz"[axis]));
					this->op(D3D10_SB_OPCODE_MOV, {dest(work, 7), literal(0.0f)});
					this->op(D3D10_SB_OPCODE_ADD, {dest(work, 1u << axis), component, literal(1e-7f)});
					this->read_cube(sample, work, work, probe_light_level);
					this->op(D3D10_SB_OPCODE_MUL, {dest(work, 8), component, component});
					this->op(D3D10_SB_OPCODE_MAD, {dest(probe, 7), source(work, "xyzx"), source(work, "wwww"), source(probe, "xyzx")});
				}
			}

			void write_reflection(const instruction_t& instruction, const operand_t& cube) // 546f6b1eda: color * limit / (limit + luminance)
			{
				const auto probe = this->registers_.probe, limit = this->registers_.limit, work = this->registers_.work;
				const auto& to = instruction.operands[0];
				auto cube_components = std::string();
				for (auto i = 0u; i < 4; i++)
				{
					if (to.components.mask & (1u << i))
					{
						cube_components += "xyzw"[cube.components.names[i]];
					}
				}

				this->op(D3D10_SB_OPCODE_MUL, {dest(work, 7), source(slot_of(cube), cube_components + cube_components.back()), source(probe, "xyzx")});
				this->op(D3D10_SB_OPCODE_DP3, {dest(work, 8), source(work, "xyzx"), this->luminance()});
				this->op(D3D10_SB_OPCODE_DP3, {dest(limit, 4), source(probe, "xyzx"), this->luminance()});
				this->op(D3D10_SB_OPCODE_MUL, {dest(limit, 4), source(limit, "zzzz"), source(limit, "yyyy")});
				this->op(D3D10_SB_OPCODE_MAX, {dest(limit, 4), source(limit, "zzzz"), literal(1e-6f)});
				this->op(D3D10_SB_OPCODE_DIV, {dest(limit, 4), source(work, "wwww"), source(limit, "zzzz")});
				this->op(D3D10_SB_OPCODE_ADD, {dest(limit, 4), negated(source(limit, "zzzz")), literal(1.0f)});
				this->op(D3D10_SB_OPCODE_MAX, {dest(limit, 4), source(limit, "zzzz"), literal(0.0f)});
				this->op(D3D10_SB_OPCODE_MUL, {dest(limit, 8), source(limit, "xxxx"), source(probe, "wwww")});
				this->op(D3D10_SB_OPCODE_MAD, {dest(limit, 4), source(limit, "wwww"), source(limit, "zzzz"), source(work, "wwww")});
				this->op(D3D10_SB_OPCODE_MAX, {dest(limit, 4), source(limit, "zzzz"), literal(1e-6f)});
				this->op(D3D10_SB_OPCODE_DIV, {dest(limit, 4), source(limit, "wwww"), source(limit, "zzzz")});
				this->op(D3D10_SB_OPCODE_MUL, {dest(limit, 4), source(limit, "zzzz"), source(this->registers_.brdf, "wwww")});

				std::string placed;
				for (auto i = 0u, next = 0u; i < 4; i++)
				{
					placed += "xyz"[(to.components.mask & (1u << i)) && next < 3 ? next++ : 0];
				}

				this->op(D3D10_SB_OPCODE_MUL, {to, source(work, placed), source(limit, "zzzz")});
				this->reflection_count_++;
			}

			std::optional<operand_t> find_cube_factor(const instruction_t& instruction) const
			{
				if (!this->cube_color_ || instruction.opcode.type != D3D10_SB_OPCODE_MUL || std::popcount(instruction.operands[0].components.mask) != 3)
				{
					return {};
				}

				for (auto i = 1u; i <= 2; i++)
				{
					const auto& operand = instruction.operands[i];
					if (is_temp(operand) && slot_of(operand) == this->cube_color_->first.first && this->last_write(operand) == this->cube_color_->second)
					{
						return operand;
					}
				}

				return {};
			}

			std::size_t last_write(const operand_t& operand) const
			{
				const auto first = operand.components.names[std::countr_zero(static_cast<unsigned int>(this->light_[this->at_].operands[0].components.mask))];
				const auto found = this->writes_.find({slot_of(operand), first});
				return found == this->writes_.end() ? 0 : found->second;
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

				if (this->registers_.map_probes)
				{
					if (const auto cube = this->find_cube_factor(instruction))
					{
						if (!this->ambient_count_ && !this->read_early_ambient())
						{
							return;
						}

						this->write_reflection(instruction, *cube);
						this->remember(instruction);
						this->cube_color_.reset();
						return;
					}

					if (this->samples(instruction, D3D10_SB_RESOURCE_DIMENSION_TEXTURECUBE))
					{
						this->bend_reflection(instruction);
						this->read_probe_light(instruction);
						auto sample = instruction;
						sample.operands[1] = source(this->registers_.ray, "xyzx");
						sample.operands[4] = source(this->registers_.ray, "wwww");
						this->out_.push_back(std::move(sample));
						this->remember(instruction);
						this->cube_color_ = value{{slot_of(instruction.operands[0]), 0}, this->at_};
						return;
					}
				}

				const auto is_ambient = this->is_ambient_volume(instruction) || this->is_ambient_lightmap(instruction);
				this->out_.push_back(instruction);
				if (is_ambient)
				{
					this->write_ambient_luminance(instruction);
					this->scale_color(instruction, source(this->registers_.surface, "xxxx"));
					this->ambient_count_++;
				}
				else if (this->samples(instruction, D3D10_SB_RESOURCE_DIMENSION_TEXTURECUBE))
				{
					this->scale_color(instruction, source(this->registers_.brdf, "wwww"));
				}

				this->remember(instruction);
			}

			bool read_early_ambient() // for lpo_sm_nofog_lmpb_l0n_r0c0n0s0om0, its reflection comes first
			{
				for (auto i = this->at_ + 1; i < this->light_.size(); i++)
				{
					if (this->samples(this->light_[i], D3D10_SB_RESOURCE_DIMENSION_TEXTURE3D))
					{
						return this->copy_ambient(i);
					}
				}

				return false;
			}

			bool copy_ambient(const std::size_t sample)
			{
				std::set<std::size_t> steps;
				if (!this->find_steps(sample, steps))
				{
					return false;
				}

				const auto to = slot_of(this->light_[sample].operands[0]);
				std::uint32_t written = 0;
				std::vector<instruction_t> copies;
				for (const auto step : steps)
				{
					auto copy = this->light_[step];
					const auto reads = get_read_components(copy);
					for (auto i = 1u; i < copy.operands.size(); i++)
					{
						auto& operand = copy.operands[i];
						if (!is_temp(operand))
						{
							continue;
						}

						const auto used = slot_of(operand) == to ? get_used_mask(operand, reads) & written : 0u;
						if (used && used != get_used_mask(operand, reads))
						{
							return false;
						}

						if (used)
						{
							operand.indices[0].value.uint32 = this->registers_.work;
						}
						else if (this->value_of(operand) == this->cube_direction_)
						{
							return false;
						}
					}

					if (slot_of(copy.operands[0]) != to)
					{
						return false;
					}

					written |= copy.operands[0].components.mask;
					copy.operands[0].indices[0].value.uint32 = this->registers_.work;
					copies.push_back(std::move(copy));
				}

				this->out_.insert(this->out_.end(), copies.begin(), copies.end());
				this->write_ambient_luminance(copies.back());
				return true;
			}

			bool find_steps(const std::size_t last, std::set<std::size_t>& steps) const
			{
				if (!steps.insert(last).second)
				{
					return true;
				}

				const auto reads = get_read_components(this->light_[last]);
				if (!reads)
				{
					return false;
				}

				for (auto i = 1u; i < this->light_[last].operands.size(); i++)
				{
					const auto& operand = this->light_[last].operands[i];
					const auto used = is_temp(operand) ? get_used_mask(operand, reads) : 0u;
					for (auto name = 0u; name < 4; name++)
					{
						for (auto step = last; (used & (1u << name)) && step-- > this->at_;)
						{
							const auto& target = this->light_[step].operands;
							if (!target.empty() && is_temp(target[0]) && slot_of(target[0]) == slot_of(operand) && (target[0].components.mask & (1u << name)))
							{
								if (step == this->at_ || !this->find_steps(step, steps))
								{
									return false;
								}

								break;
							}
						}
					}
				}

				return true;
			}

			static std::uint32_t get_read_components(const instruction_t& instruction) // 0 when not known
			{
				switch (instruction.opcode.type)
				{
				case D3D10_SB_OPCODE_ADD:
				case D3D10_SB_OPCODE_DIV:
				case D3D10_SB_OPCODE_MAD:
				case D3D10_SB_OPCODE_MAX:
				case D3D10_SB_OPCODE_MOV:
				case D3D10_SB_OPCODE_MUL:
					return instruction.operands[0].components.mask;
				case D3D10_SB_OPCODE_DP3:
				case D3D10_SB_OPCODE_SAMPLE:
				case D3D10_SB_OPCODE_SAMPLE_L:
					return 7;
				default:
					return 0;
				}
			}

			static std::uint32_t get_used_mask(const operand_t& operand, const std::uint32_t reads)
			{
				if (operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE)
				{
					return 1u << component_of(operand);
				}

				auto mask = 0u;
				for (auto i = 0u; i < 4; i++)
				{
					mask |= (reads & (1u << i)) ? 1u << operand.components.names[i] : 0u;
				}

				return mask;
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
